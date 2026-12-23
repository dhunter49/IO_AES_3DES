#include "commands.h"
#include "usageError.h"
#include "keygen.h"
#include "algorithm.h"
#include <QFile>
#include "fileio.h"
#include <QTextStream>
#include "mode.h"
#include "modecipher.h"
#include <QRandomGenerator>
#include "cipherfactory.h"
#include "argumentParsersAndValidators.h"

namespace {

// Define flags
QCommandLineOption optAlgorithm(const QString &desc = "Algorytm: aes | 3des", const QString &def = QString())
{
    return QCommandLineOption(QStringList{"a", "algorithm"}, desc, "alg", def);
}
QCommandLineOption optImpl(const QString &desc = "Implementacja AES: soft | aesni | auto", const QString &def = "auto")
{
    return QCommandLineOption("impl", desc, "impl", def);
}
QCommandLineOption optMode(const QString &desc = "Tryb: ecb | cbc | ctr", const QString &def = "cbc")
{
    return QCommandLineOption(QStringList{"m", "mode"}, desc, "mode", def);
}
QCommandLineOption optKeyFile()   { return QCommandLineOption(QStringList{"k", "key-file"}, "Plik z kluczem", "file"); }
QCommandLineOption optKey()       { return QCommandLineOption("key", "Hex klucza", "hex"); }
QCommandLineOption optKeySize()   { return QCommandLineOption("key-size", "Rozmiar klucza AES: 128 | 192 | 256", "bits", "128"); }
QCommandLineOption optInput()     { return QCommandLineOption(QStringList{"i", "input"}, "Plik wejściowy", "file", "-"); }
QCommandLineOption optOutput()    { return QCommandLineOption(QStringList{"o", "output"}, "Plik wyjściowy", "file", "-"); }
QCommandLineOption optForce()     { return QCommandLineOption(QStringList{"f", "force"}, "Nadpisz plik wyjściowy"); }
QCommandLineOption optRaw()       { return QCommandLineOption("raw", "Bez nagłówka (wymaga --algorithm, --mode, --iv)"); }
QCommandLineOption optIv()        { return QCommandLineOption("iv", "Wektor inicjalizujący w hex", "hex"); }

QCommandLineOption optSizes()     { return QCommandLineOption("sizes", "Rozmiary danych testowych (lista)", "list", "1MB"); }
QCommandLineOption optIterations(){ return QCommandLineOption(QStringList{"n", "iterations"}, "Liczba powtórzeń", "n", "100"); }
QCommandLineOption optWarmup()    { return QCommandLineOption("warmup", "Liczba powtórzeń bez pomiaru", "n", "5"); }
QCommandLineOption optOperation() { return QCommandLineOption("operation", "Operacja: encrypt | decrypt | both", "op", "both"); }
QCommandLineOption optFormat()    { return QCommandLineOption("format", "Format wyjściowy: csv | json", "fmt", "csv"); }

QByteArray parseHexStrict(const QString &hexStr, const QString &fieldName) {
    const QByteArray clean = hexStr.trimmed().toLatin1();
    if (clean.size() % 2 != 0)
        throw UsageError("Nieparzysta liczba znaków hex dla " + fieldName.toStdString());
    const QByteArray decoded = QByteArray::fromHex(clean);
    if (decoded.size() * 2 != clean.size())
        throw UsageError("Niepoprawny format hex dla " + fieldName.toStdString());
    return decoded;
}

QByteArray generateRandomIv(int size) {
    QByteArray iv(size, Qt::Uninitialized);
    QRandomGenerator::system()->fillRange(reinterpret_cast<quint32 *>(iv.data()), size / 4);
    return iv;
}

QByteArray buildFileHeader(Algorithm algorithm, Mode mode, const QByteArray &iv) {
    QByteArray header;
    header.append("ENC1", 4);
    header.append(static_cast<char>(algorithm));
    header.append(static_cast<char>(mode));
    header.append(static_cast<char>(iv.size()));
    header.append(iv);
    return header;
}

struct FileHeader {
    Algorithm algorithm;
    Mode mode;
    QByteArray iv;
    int headerSize = 0;
};

std::optional<FileHeader> tryParseFileHeader(const QByteArray &data) {
    constexpr int kMinHeaderSize = 7;
    if (data.size() < kMinHeaderSize)
        return std::nullopt;

    if (!data.startsWith("ENC1"))
        throw std::runtime_error("Nieprawidłowy format pliku (brak nagłówka ENC1)");

    const uchar ivLength = static_cast<uchar>(data.at(6));
    const int totalHeaderSize = kMinHeaderSize + ivLength;

    if (data.size() < totalHeaderSize)
        return std::nullopt;

    FileHeader header;
    header.algorithm = static_cast<Algorithm>(static_cast<uchar>(data.at(4)));
    header.mode = static_cast<Mode>(static_cast<uchar>(data.at(5)));
    header.iv = data.mid(kMinHeaderSize, ivLength);
    header.headerSize = totalHeaderSize;
    return header;
}

// Command handlers
int handleEncrypt(QCommandLineParser &parser) {
    const CryptoArguments arguments = parseAndValidateCryptoArguments(parser, true);

    if (!arguments.algorithm || !arguments.mode)
        // Should never get here! If user put in wrong argument name this should be handles using UsageError directly in parseAndValidateCryptoArguments
        throw std::runtime_error("Brak algorytmu lub trybu szyfrowania");

    const Algorithm algorithm = *arguments.algorithm;
    const Mode mode = *arguments.mode;

    QByteArray keyBytes;
    if (!arguments.keyHex.isEmpty()) {
        keyBytes = parseHexStrict(arguments.keyHex, "--key");
    } else {
        const QByteArray fileContent = FileIO::readAll(arguments.keyPath);
        keyBytes = parseHexStrict(QString::fromLatin1(fileContent), "--key-file");
    }

    auto blockCipher = makeBlockCipher(algorithm);
    if (!blockCipher)
        // Should happen only when there's no implementation of said algorithm. In end product shouldn't happen.
        throw std::runtime_error("Nie udało się utworzyć szyfru blokowego");

    ModeCipher cipher(std::move(blockCipher));
    if (!cipher.setKey(keyBytes))
        throw UsageError("Nieprawidłowa długość klucza dla wybranego algorytmu");

    QByteArray iv;
    if (arguments.raw) {
        iv = parseHexStrict(arguments.iv, "--iv");
        if (*arguments.mode != Mode::ECB && iv.size() != cipher.blockSize())
            throw UsageError("Nieprawidłowa długość IV");
    } else if (*arguments.mode != Mode::ECB) {
        iv = generateRandomIv(cipher.blockSize());
    }

    if (!cipher.begin(*arguments.mode, true, iv))
        throw std::runtime_error("Nie udało się zainicjalizować trybu szyfrowania");

    bool headerWritten = arguments.raw;

    FileIO::processFile(
        arguments.input,
        arguments.output,
        [&](const QByteArray &in, bool isLast, QByteArray &out) {
            if (!headerWritten) {
                out.append(buildFileHeader(algorithm, mode, iv));
                headerWritten = true;
            }

            if (!in.isEmpty()) {
                out.append(cipher.update(in));
            }

            if (isLast) {
                const auto finalData = cipher.finish();
                if (!finalData)
                    throw std::runtime_error("Błąd finalizacji szyfrowania");
                out.append(*finalData);
            }
        },
        FileIO::kDefaultChunkSize,
        arguments.force
        );

    return 0;
}

int handleDecrypt(QCommandLineParser &parser) {
    const CryptoArguments arguments = parseAndValidateCryptoArguments(parser, false);

    QByteArray keyBytes;
    if (!arguments.keyHex.isEmpty()) {
        keyBytes = parseHexStrict(arguments.keyHex, "--key");
    } else {
        const QByteArray fileContent = FileIO::readAll(arguments.keyPath);
        keyBytes = parseHexStrict(QString::fromLatin1(fileContent), "--key-file");
    }

    if (arguments.raw) {
        if (!arguments.algorithm || !arguments.mode)
            // Should never get here! If user put in wrong argument name this should be handles using UsageError directly in parseAndValidateCryptoArguments
            throw std::runtime_error("Brak algorytmu lub trybu deszyfrowania");

        const Algorithm algorithm = *arguments.algorithm;
        const Mode mode = *arguments.mode;

        auto blockCipher = makeBlockCipher(algorithm);
        if (!blockCipher)
            // Should happen only when there's no implementation of said algorithm. In end product shouldn't happen.
            throw std::runtime_error("Nie udało się utworzyć szyfru blokowego");

        ModeCipher cipher(std::move(blockCipher));
        if (!cipher.setKey(keyBytes))
            throw UsageError("Nieprawidłowa długość klucza dla wybranego algorytmu");

        const QByteArray iv = parseHexStrict(arguments.iv, "--iv");
        if (mode != Mode::ECB && iv.size() != cipher.blockSize())
            throw UsageError("Nieprawidłowa długość IV");

        if (!cipher.begin(mode, false, iv))
            throw std::runtime_error("Nie udało się zainicjalizować trybu deszyfrowania");

        FileIO::processFile(
            arguments.input,
            arguments.output,
            [&](const QByteArray &in, bool isLast, QByteArray &out) {
                if (!in.isEmpty()) {
                    out.append(cipher.update(in));
                }

                if (isLast) {
                    const auto finalData = cipher.finish();
                    if (!finalData)
                        throw std::runtime_error("Błąd finalizacji deszyfrowania (nieprawidłowy klucz lub uszkodzone dane)");
                    out.append(*finalData);
                }
            },
            FileIO::kDefaultChunkSize,
            arguments.force
            );
    } else {
        bool headerParsed = false;
        QByteArray headerBuffer;
        std::unique_ptr<ModeCipher> cipher;

        FileIO::processFile(
            arguments.input,
            arguments.output,
            [&](const QByteArray &in, bool isLast, QByteArray &out) {
                QByteArray dataToProcess = in;

                if (!headerParsed) {
                    headerBuffer.append(in);
                    auto parsedHeader = tryParseFileHeader(headerBuffer);
                    if (!parsedHeader) {
                        if (isLast)
                            throw std::runtime_error("Nieprawidłowy lub niekompletny nagłówek pliku");
                        return;
                    }

                    auto blockCipher = makeBlockCipher(parsedHeader->algorithm);
                    if (!blockCipher)
                        // Should happen only when there's no implementation of said algorithm. In end product shouldn't happen.
                        throw std::runtime_error("Nie udało się utworzyć szyfru blokowego");

                    cipher = std::make_unique<ModeCipher>(std::move(blockCipher));
                    if (!cipher->setKey(keyBytes))
                        throw UsageError("Nieprawidłowa długość klucza dla wybranego algorytmu");

                    if (parsedHeader->mode != Mode::ECB && parsedHeader->iv.size() != cipher->blockSize())
                        throw std::runtime_error("Nieprawidłowa długość IV w nagłówku");

                    if (!cipher->begin(parsedHeader->mode, false, parsedHeader->iv))
                        throw std::runtime_error("Nie udało się zainicjalizować trybu deszyfrowania");

                    dataToProcess = headerBuffer.mid(parsedHeader->headerSize);
                    headerBuffer.clear();
                    headerParsed = true;
                }

                if (!dataToProcess.isEmpty()) {
                    out.append(cipher->update(dataToProcess));
                }

                if (isLast) {
                    const auto finalData = cipher->finish();
                    if (!finalData)
                        throw std::runtime_error("Błąd finalizacji deszyfrowania (nieprawidłowy klucz lub uszkodzone dane)");
                    out.append(*finalData);
                }
            },
            FileIO::kDefaultChunkSize,
            arguments.force
            );
    }

    return 0;
}

int handleKeygen(QCommandLineParser &parser) {
    const KeygenArguments arguments = parseAndValidateKeygenArguments(parser);
    QByteArray key = Keygen::generateKey(arguments.algorithm, arguments.keySize);

    const QByteArray hex = key.toHex() + '\n';

    if (arguments.output.isEmpty() || arguments.output == "-") {
        QFile out;
        if (!out.open(stdout, QIODevice::WriteOnly))
            throw IoError("Nie można otworzyć stdout");
        out.write(hex);
        out.flush();
        return 0;
    }

    FileIO::writeAll(arguments.output, hex, arguments.force);

    QTextStream(stderr) << "Klucz zapisany do " << arguments.output << "\n";
    return 0;
}

int handleBenchmark(QCommandLineParser &parser) {
    const BenchArguments arguments = parseAndValidateBenchmarkArguments(parser);
    Q_UNUSED(arguments);
    return 0;
}

int handleSelftest(QCommandLineParser &parser) {
    Q_UNUSED(parser);
    return 0;
}

} // namespace

// Commands specification registry
QList<CommandSpec> &commands()
{
    static QList<CommandSpec> specs = {
        {
            "encrypt",
            "Szyfruje plik lub standardowe wejście",
            {
                optAlgorithm("Algorytm (wymagane): aes | 3des"),
                optImpl(),
                optMode(),
                optKeyFile(),
                optKey(),
                optKeySize(),
                optInput(),
                optOutput(),
                optForce(),
                optRaw(),
                optIv()
            },
            handleEncrypt
        },
        {
            "decrypt",
            "Deszyfruje plik lub standardowe wejście",
            {
                optAlgorithm("Algorytm (wymagane z --raw): aes | 3des"),
                optImpl(),
                optMode("Tryb (tylko z --raw): ecb | cbc | ctr"),
                optKeyFile(),
                optKey(),
                optKeySize(),
                optInput(),
                optOutput(),
                optForce(),
                optRaw(),
                optIv()
            },
            handleDecrypt
        },
        {
            "keygen",
            "Generuje losowy klucz kryptograficzny",
            {
                optAlgorithm("Algorytm (wymagane): aes | 3des"),
                optKeySize(),
                optOutput(),
                optForce()
            },
            handleKeygen
        },
        {
            "bench",
            "Mierzy wydajność algorytmów, implementacji i trybów",
            {
                optAlgorithm("Lista algorytmów lub 'all': aes | 3des | all", "all"),
                optImpl("Lista implementacji lub 'all': soft | aesni | all", "all"),
                optMode("Lista trybów lub 'all': ecb | cbc | ctr | all", "cbc"),
                optSizes(),
                optIterations(),
                optWarmup(),
                optOperation(),
                optFormat(),
                optOutput()
            },
            handleBenchmark
        },
        {
            "selftest",
            "Uruchamia autotesty poprawności implementacji kryptograficznych",
            {},
            handleSelftest
        }
    };
    return specs;
}