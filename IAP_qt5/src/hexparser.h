#pragma once
#include <QVector>
#include <QByteArray>
#include <QString>

struct FileBlock {
    quint32 addr;
    QByteArray data; // 固定 2048 字节，不足补 0xFF
};

class HexParser
{
public:
    // CRC32 查表法（与原 Python 完全一致）
    static void buildCrcTable(quint32 table[256]);
    static quint32 calcCrc32(const quint8 *buf, int len, quint32 crc, const quint32 table[256]);

    // 解析 .HEX Intel 格式
    // 返回 true 成功，false 失败，错误信息写入 outError
    static bool parseHex(const QString &filePath,
                         QVector<FileBlock> &blocks,
                         quint32 &totalBytes,
                         quint32 &crc,
                         quint32 &minAddress,
                         const quint32 crcTable[256],
                         QString &outError);

    // 解析 .BIN 文件
    static bool parseBin(const QString &filePath,
                         QVector<FileBlock> &blocks,
                         quint32 &totalBytes,
                         quint32 &crc,
                         const quint32 crcTable[256],
                         QString &outError);
};
