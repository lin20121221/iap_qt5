#pragma once
#include <QObject>
#include <QVector>
#include <QSerialPort>
#include <QThread>
#include <QDateTime>
#include "hexparser.h"

class IAPCore : public QObject
{
    Q_OBJECT
public:
    explicit IAPCore(QObject *parent = nullptr) : QObject(parent) {}

    void setParams(const QString &portName, int baudRate,
                   const QVector<FileBlock> &blocks,
                   const QString &fileExt,
                   quint32 baseAddr)
    {
        m_portName = portName;
        m_baudRate = baudRate;
        m_blocks   = blocks;
        m_fileExt  = fileExt;
        m_baseAddr = baseAddr;
    }

public slots:
    void startDownload()
    {
        emit operationInfo("Downloading.......");
        emit progressChanged(0);

        QSerialPort ser;
        ser.setPortName(m_portName);
        ser.setBaudRate(m_baudRate);
        ser.setDataBits(QSerialPort::Data8);
        ser.setParity(QSerialPort::NoParity);
        ser.setStopBits(QSerialPort::OneStop);
        ser.setFlowControl(QSerialPort::NoFlowControl);

        if (!ser.open(QIODevice::ReadWrite)) {
            emit downloadFinished(false,
                QString("Cannot open port %1: %2").arg(m_portName).arg(ser.errorString()));
            return;
        }

        // 清空可能残留的收发缓冲，避免“旧ACK/旧数据”干扰第一步握手
        ser.clear(QSerialPort::AllDirections);

        auto nowMs = []() -> qint64 {
            return QDateTime::currentMSecsSinceEpoch();
        };

        // 尽量把输入缓冲读干净（某些驱动 clear(Input) 可能不完全生效）
        auto drainInput = [&]() {
            QByteArray dummy;
            // 读两轮，兼顾“刚到达的数据”
            for (int i = 0; i < 2; ++i) {
                if (ser.bytesAvailable() > 0 || ser.waitForReadyRead(10)) {
                    dummy += ser.readAll();
                }
            }
        };

        // 在超时时间内搜索 expected（支持分包/粘包/前面夹杂旧数据）
        auto readUntil = [&](const QByteArray &expected, int timeoutMs, QByteArray *outAll = nullptr) -> bool {
            QByteArray buf;
            const qint64 deadline = nowMs() + timeoutMs;

            while (nowMs() < deadline) {
                if (ser.bytesAvailable() > 0 || ser.waitForReadyRead(50)) {
                    buf += ser.readAll();

                    if (buf.contains(expected)) {
                        if (outAll) *outAll = buf;
                        return true;
                    }

                    // 防止 buf 无限增长：只保留末尾一小段用于匹配
                    const int keep = qMax(64, expected.size() * 4);
                    if (buf.size() > keep)
                        buf = buf.right(keep);
                }
            }

            if (outAll) *outAll = buf;
            return false;
        };

        auto writeAndAck = [&](const QByteArray &data,
                               const QByteArray &expected,
                               const QString &errMsg,
                               int timeoutMs = 2000,
                               int retry = 2) -> bool {
            for (int attempt = 0; attempt <= retry; ++attempt) {
                drainInput();

                ser.write(data);
                if (!ser.waitForBytesWritten(500)) {
                    if (attempt < retry) {
                        emit operationInfo(QString("%1 (write timeout, retry %2/%3)")
                                           .arg(errMsg).arg(attempt + 1).arg(retry + 1));
                        continue;
                    }
                    emit downloadFinished(false, errMsg + " (write timeout)");
                    return false;
                }

                QByteArray raw;
                if (readUntil(expected, timeoutMs, &raw)) {
                    return true;
                }

                if (attempt < retry) {
                    emit operationInfo(QString("%1 (resp timeout, retry %2/%3)")
                                       .arg(errMsg).arg(attempt + 1).arg(retry + 1));
                    drainInput();
                    continue;
                }

                emit downloadFinished(false, errMsg + " (timeout)");
                return false;
            }
            return false;
        };

        // 1. 握手 5A A5 -> CC DD
        emit progressChanged(5);
        if (!writeAndAck(QByteArray("\x5A\xA5", 2), QByteArray("\xCC\xDD", 2),
                         "Handshake failed", 2000, 2)) { ser.close(); return; }
        QThread::msleep(200);

        // 2. 进入下载模式 5A 01 -> CC DD
        emit progressChanged(10);
        if (!writeAndAck(QByteArray("\x5A\x01", 2), QByteArray("\xCC\xDD", 2),
                         "Mode entry failed", 2000, 2)) { ser.close(); return; }

        // 3. 发送数据块
        int total = m_blocks.size();
        for (int i = 0; i < total; ++i) {
            const FileBlock &block = m_blocks[i];
            quint32 targetAddr = (m_fileExt.toUpper() == ".HEX")
                                 ? block.addr
                                 : m_baseAddr + block.addr;

            QByteArray packet;
            packet.reserve(2054);
            packet.append(static_cast<char>(0x31));
            packet.append(static_cast<char>((targetAddr >> 24) & 0xFF));
            packet.append(static_cast<char>((targetAddr >> 16) & 0xFF));
            packet.append(static_cast<char>((targetAddr >>  8) & 0xFF));
            packet.append(static_cast<char>(targetAddr & 0xFF));
            packet.append(block.data);

            quint32 sum = 0;
            for (int k = 1; k < 2053; ++k)
                sum += (quint8)packet[k];
            packet.append(static_cast<char>(sum & 0xFF));

            QString errMsg = QString("Block %1 addr 0x%2 error")
                             .arg(i).arg(targetAddr, 8, 16, QChar('0'));

            // 写 Flash 的 ACK 延迟可能更长，按块适当放宽超时并允许重试
            if (!writeAndAck(packet, QByteArray("\xCC\xDD", 2), errMsg, 4000, 2)) {
                ser.close(); return;
            }
            emit progressChanged(10 + (i + 1) * 80 / total);
        }

        // 4. 结束 5A 02（不强制要求 ACK，避免设备重启导致误判失败）
        emit progressChanged(95);
        ser.write(QByteArray("\x5A\x02", 2));
        ser.waitForBytesWritten(500);
        (void)readUntil(QByteArray("\xCC\xDD", 2), 1500, nullptr);

        emit progressChanged(100);
        QThread::msleep(500);
        ser.close();
        emit downloadFinished(true, "Download succeed!");
    }

signals:
    void progressChanged(int percent);
    void operationInfo(const QString &text);
    void downloadFinished(bool success, const QString &message);

private:
    QString            m_portName;
    int                m_baudRate = 115200;
    QVector<FileBlock> m_blocks;
    QString            m_fileExt;
    quint32            m_baseAddr = 0x08010000;
};
