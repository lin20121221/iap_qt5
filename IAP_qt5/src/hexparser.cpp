#include "hexparser.h"
#include <QFile>
#include <QTextStream>
#include <QDebug>

void HexParser::buildCrcTable(quint32 table[256])
{
    for (int i = 0; i < 256; ++i) {
        quint32 crc = quint32(i);
        for (int j = 0; j < 8; ++j) {
            if (crc & 1)
                crc = (crc >> 1) ^ 0xEDB88320u;
            else
                crc >>= 1;
        }
        table[i] = crc;
    }
}

quint32 HexParser::calcCrc32(const quint8 *buf, int len, quint32 crc, const quint32 table[256])
{
    for (int i = 0; i < len; ++i) {
        crc = (crc >> 8) ^ table[(crc ^ buf[i]) & 0xFF];
    }
    return crc;
}

bool HexParser::parseHex(const QString &filePath,
                          QVector<FileBlock> &blocks,
                          quint32 &totalBytes,
                          quint32 &crc,
                          quint32 &minAddress,
                          const quint32 crcTable[256],
                          QString &outError)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        outError = QString("Cannot open file: %1").arg(filePath);
        return false;
    }

    blocks.clear();
    totalBytes = 0;
    crc = 0;
    minAddress = 0xFFFFFFFF;

    QTextStream in(&file);
    quint32 seg = 0;
    FileBlock *currentBlock = nullptr;
    int pLen = 0;

    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (!line.startsWith(':'))
            continue;

        QString rt = line.mid(7, 2);

        if (rt == "04") {
            seg = line.mid(9, 4).toUInt(nullptr, 16) << 16;
        } else if (rt == "00") {
            bool ok1, ok2;
            int l   = line.mid(1, 2).toInt(&ok1, 16);
            int off = line.mid(3, 4).toInt(&ok2, 16);
            if (!ok1 || !ok2) continue;

            quint32 addr = seg + quint32(off);
            if (addr < minAddress) minAddress = addr;

            totalBytes += quint32(l);

            // 判断是否需要新块
            bool needNewBlock = (currentBlock == nullptr)
                || ((addr - currentBlock->addr) >= 2048)
                || (pLen >= 2048);

            if (needNewBlock) {
                if (currentBlock != nullptr) {
                    blocks.append(*currentBlock);
                    delete currentBlock;
                }
                currentBlock = new FileBlock();
                currentBlock->addr = addr;
                currentBlock->data.fill(char(0xFF), 2048);
                pLen = 0;
            }

            // 解析数据字节
            QByteArray dataBytes = QByteArray::fromHex(line.mid(9, l * 2).toLatin1());
            for (int bi = 0; bi < dataBytes.size(); ++bi) {
                quint8 b = quint8(dataBytes[bi]);
                if (pLen < 2048) {
                    currentBlock->data[pLen++] = char(b);
                    crc = calcCrc32(&b, 1, crc, crcTable);
                } else {
                    // 当前块已满，新建块
                    blocks.append(*currentBlock);
                    delete currentBlock;
                    currentBlock = new FileBlock();
                    currentBlock->addr = addr;
                    currentBlock->data.fill(char(0xFF), 2048);
                    currentBlock->data[0] = char(b);
                    pLen = 1;
                    crc = calcCrc32(&b, 1, crc, crcTable);
                }
            }
        }
    }

    if (currentBlock != nullptr) {
        blocks.append(*currentBlock);
        delete currentBlock;
    }

    file.close();
    return true;
}

bool HexParser::parseBin(const QString &filePath,
                          QVector<FileBlock> &blocks,
                          quint32 &totalBytes,
                          quint32 &crc,
                          const quint32 crcTable[256],
                          QString &outError)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        outError = QString("Cannot open file: %1").arg(filePath);
        return false;
    }

    blocks.clear();
    crc = 0;

    QByteArray content = file.readAll();
    file.close();

    totalBytes = quint32(content.size());

    for (int i = 0; i < content.size(); i += 2048) {
        FileBlock block;
        block.addr = quint32(i);
        QByteArray chunk = content.mid(i, 2048);

        block.data = chunk;
        if (block.data.size() < 2048)
            block.data.append(QByteArray(2048 - block.data.size(), char(0xFF)));

        crc = calcCrc32(reinterpret_cast<const quint8*>(chunk.constData()),
                         chunk.size(), crc, crcTable);
        blocks.append(block);
    }

    return true;
}
