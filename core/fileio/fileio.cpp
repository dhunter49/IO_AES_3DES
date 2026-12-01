#include "fileio.h"
#include "errors.h"
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

namespace {
// Easier formatting of Input/Output errors with 3 arguments (what, where, why).
void throwFromattedIoError(const char *what, const QString &path, const QString &why) {
    throw IoError(QStringLiteral("%1 '%2': %3").arg(what, path, why).toStdString());
}

}

namespace FileIO {

// Either do nothing or throwIoError
// Checks if path is not directory or existing file
void checkOutputPath(const QString &path, bool overwrite){
    const QFileInfo fileInfo(path);
    if(fileInfo.isDir())
        throwFromattedIoError("Nie można zapisać w", path, "to jest katalog");
    if(fileInfo.exists() && overwrite == false)
        throwFromattedIoError("Nie można zapisać w", path, "plik istnieje");
}

// Used only for smaller files (e.g. key files), to avoid writing big files to system memory.
QByteArray readAll (const QString &path) {
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly))
        throwFromattedIoError("Nie można otworzyć pliku", path, file.errorString());
    QByteArray data = file.readAll();
    if(file.error() != QFileDevice::NoError)
        throwFromattedIoError("Błąd odczytu pliku", path, file.errorString());
    return data;
}

void writeAll(const QString &path, const QByteArray &data, bool overwrite = false) {
    checkOutputPath(path, overwrite);

    QSaveFile file(path);
    if(!file.open(QIODevice::WriteOnly))
        throwFromattedIoError("Nie można utworzyć pliku", path, file.errorString());
    if(file.write(data) != data.size())
        throwFromattedIoError("Błąd w zapisywaniu do pliku", path, file.errorString());
    if(!file.commit())
        throwFromattedIoError("Błąd w zapisie pliku", path, file.errorString());
}

// For file streaming - processing chunk by chunk with direct output
void processFile(const QString &inputPath, const QString &outputPath, const ChunkHandler &handler, qint64 chunkSize, bool overwrite = false) {
    // Validation
    if(chunkSize <= 0)
        throw IoError("Rozmiar kawałka musi być liczbą dodatnią");
    if(QFileInfo(inputPath) == QFileInfo(outputPath))
        throw IoError("Plik wejściowy i wyjściowy muszą się różnić od siebie");

    checkOutputPath(outputPath, overwrite);

    QFile sourceFile(inputPath);
    if(!sourceFile.open(QIODevice::ReadOnly))
        throwFromattedIoError("Nie można otworzyć pliku", inputPath, sourceFile.errorString());

    QSaveFile destinationFile(outputPath);
    if(!destinationFile.open(QIODevice::WriteOnly))
        throwFromattedIoError("Nie można utworzyć pliku", outputPath, destinationFile.errorString());


    // Processing chunk by chunk
    bool isLastChunk;
    do {
        const QByteArray chunk = sourceFile.read(chunkSize);
        if(sourceFile.error() != QFileDevice::NoError)
            throwFromattedIoError("Błąd odczytu pliku", inputPath, sourceFile.errorString());

        isLastChunk = sourceFile.atEnd();

        QByteArray processed;
        handler(chunk, isLastChunk, processed);

        if(!processed.isEmpty() && destinationFile.write(processed) != processed.size())
            throwFromattedIoError("Błąd w zapisywaniu do pliku", outputPath, destinationFile.errorString());
    } while (!isLastChunk);

    if(!destinationFile.commit())
        throwFromattedIoError("Błąd w zapisie pliku", outputPath, destinationFile.errorString());
}
}
