#ifndef FILEIO_H
#define FILEIO_H

#include <QByteArray>
#include <QString>
#include <functional>

namespace FileIO {

constexpr qint64 kDefaultChunkSize = 64 * 1024;

// May throw (e.g. CryptoError). Writes the result into `out`.
using ChunkHandler = std::function<void(const QByteArray &in, bool isLast, QByteArray &out)>;

// May throw IoError
QByteArray readAll(const QString &path);
// May throw IoError
void writeAll(const QString &path, const QByteArray &data, bool overwrite = false);
// May throw IoError and whatever handler throws
void processFile(const QString &inPath, const QString &outPath,
                 const ChunkHandler &handler,
                 qint64 chunkSize = kDefaultChunkSize,
                 bool overwrite = false);

} // namespace FileIO

#endif // FILEIO_H