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

// Flags validation
QString required(const QCommandLineParser &parser, const QString &parameterName) {
    if(!parser.isSet(parameterName))
        throw UsageError("brak wymaganej opcji --" + parameterName.toStdString());
    return parser.value(parameterName);
}

QString choiceValue(const QString &value, const QString &parameterName, const QStringList &allowedValues) {
    const QString normalizedValue = value.toLower();
    if (!allowedValues.contains(normalizedValue))
        throw UsageError("niepoprawna wartość --" + parameterName.toStdString() + ": " + normalizedValue.toStdString() + " (dozwolone wartości: " + allowedValues.join(", ").toStdString() + ")");
    return normalizedValue;
}

QString choice(const QCommandLineParser &parser, const QString &parameterName, const QStringList &allowedValues)
{
    return choiceValue(required(parser, parameterName), parameterName, allowedValues);
}

QString optionalChoice(const QCommandLineParser &parser, const QString &parameterName, const QStringList &allowedValues)
{
    return choiceValue(parser.value(parameterName), parameterName, allowedValues);
}

QStringList choiceList(const QCommandLineParser &parser, const QString &parameterName, const QStringList &allowedValues, bool allowAll = true)
{
    const QStringList items = parser.value(parameterName).toLower().split(',', Qt::SkipEmptyParts);
    if (items.isEmpty())
        throw UsageError("pusta lista dla --" + parameterName.toStdString());
    if (allowAll && items.contains("all")) {
        if (items.size() > 1)
            throw UsageError("'all' nie może być łączone z innymi wartościami w --" + parameterName.toStdString());
        return {"all"};
    }
    QStringList result;
    for (const QString &item : items)
        result.append(choiceValue(item.trimmed(), parameterName, allowedValues));
    return result;
}

int positiveInt(const QCommandLineParser &parser, const QString &parameterName, bool allowZero = false)
{
    bool conversionOk = false;
    const int number = parser.value(parameterName).toInt(&conversionOk);
    if (!conversionOk || (allowZero ? number < 0 : number <= 0))
        throw UsageError("--" + parameterName.toStdString() + " musi być poprawną liczbą całkowitą");
    return number;
}

// Parsed arguments structures
struct CryptoArgs {
    QString algorithmString;
    Algorithm algorithm;
    QString implementation;
    QString mode;
    QString keyPath;
    QString keyHex;
    int keySize = 128;
    QString input;
    QString output;
    bool force = false;
    bool raw = false;
    QString iv;
};

struct KeygenArgs {
    QString algorithmString;
    Algorithm algorithm;
    int keySize = 128;
    QString output;
    bool force = false;
};

struct BenchArgs {
    QStringList algorithms;
    QStringList implementations;
    QStringList modes;
    QStringList sizes;
    int iterations = 100;
    int warmup = 5;
    QString operation;
    QString format;
    QString output;
};

// Arguments parsing helpers
CryptoArgs readCryptoArgs(const QCommandLineParser &parser, bool isEncrypt){
    CryptoArgs args;
    // Parse all argumets, also verify them. File verification later on.
    // Here only UsageErrors may be thrown.
    args.raw = parser.isSet("raw");
    args.force = parser.isSet("force");
    args.output = parser.value("output");
    args.input = parser.value("input");
    args.implementation = optionalChoice(parser, "impl", {"soft", "aesni", "auto"});

    // Strictly one option should be set out of --key and --key-file
    if(parser.isSet("key-file") && parser.isSet("key"))
        throw UsageError("nie można użyć opcji --key oraz --key-file jednocześnie");
    if(!parser.isSet("key-file") && !parser.isSet("key"))
        throw UsageError("zdefiniuj klucz używając --key lub --key-file");

    if (parser.isSet("key-file"))
        args.keyPath = parser.value("key-file");
    else
        args.keyHex = parser.value("key");

    if(isEncrypt || args.raw) {
        // Check if algorithm is set correctly when it's required
        args.algorithmString = choice(parser, "algorithm", {"aes", "3des"});
        const auto algorithm = algorithmFromString(args.algorithmString);
        if(!algorithm)
            // This should never happen, would mean the fuction made to translate string to enums doesn't have all types.
            throw std::runtime_error("After veryfing the algorithm text it was not correctly translated to enum type.");
        args.algorithm = *algorithm;
    } else if (parser.isSet("algorithm"))
        // Decrypting and no --raw
        // Throw error when algorithm shall not be set, but is
        throw UsageError("Opcja --algorithm może być ustawiona tylko razem z --raw");

    // Check if other options are set when --raw is
    if(args.raw){
        args.mode = choice(parser, "mode", {"ecb", "cbc", "ctr"});
        if (args.mode != "ecb") {
            args.iv = required(parser, "iv");
        } else if (parser.isSet("iv")) {
            throw UsageError("opcja --iv nie jest dozwolona w trybie ECB");
        }
    } else {
        // Without --raw, --iv is forbidden and --mode cannot override header on decrypt
        if (parser.isSet("iv"))
            throw UsageError("opcja --iv jest dozwolona tylko z --raw");
        if (!isEncrypt && parser.isSet("mode"))
            throw UsageError("opcja --mode przy deszyfrowaniu jest dozwolona tylko z --raw");
        args.mode = optionalChoice(parser, "mode", {"ecb", "cbc", "ctr"});
    }

    // Check if --key-size is used only when applicable
    if (parser.isSet("key-size")) {
        if (!args.algorithmString.isEmpty() && args.algorithmString != "aes")
            throw UsageError("opcja --key-size dotyczy wyłącznie algorytmu AES");
        if (!isEncrypt && !args.raw)
            throw UsageError("opcja --key-size przy deszyfrowaniu jest dozwolona tylko z --raw");
    }
    args.keySize = optionalChoice(parser, "key-size", {"128", "192", "256"}).toInt();

    return args;
}

KeygenArgs readKeygenArgs(const QCommandLineParser &parser) {
    KeygenArgs args;
    // Algorithm is always required for keygen
    args.algorithmString = choice(parser, "algorithm", {"aes", "3des"});
    const auto algorithm = algorithmFromString(args.algorithmString);
    if(!algorithm)
        throw std::runtime_error("After veryfing the algorithm text it was not correctly translated to enum type.");
    args.algorithm = *algorithm;

    // --key-size applies only to AES
    if (parser.isSet("key-size") && args.algorithmString != "aes")
        throw UsageError("opcja --key-size dotyczy wyłącznie algorytmu AES");
    args.keySize = optionalChoice(parser, "key-size", {"128", "192", "256"}).toInt();

    args.output = parser.value("output");
    args.force = parser.isSet("force");
    return args;
}

BenchArgs readBenchArgs(const QCommandLineParser &parser) {
    BenchArgs args;
    // Parse comma-separated lists (or 'all')
    args.algorithms = choiceList(parser, "algorithm", {"aes", "3des"}, true);
    args.implementations = choiceList(parser, "impl", {"soft", "aesni"}, true);
    args.modes = choiceList(parser, "mode", {"ecb", "cbc", "ctr"}, true);

    args.sizes = parser.value("sizes").split(',', Qt::SkipEmptyParts);
    if (args.sizes.isEmpty())
        throw UsageError("pusta lista dla --sizes");

    // Validate repetition counts and output formatting
    args.iterations = positiveInt(parser, "iterations", false);
    args.warmup = positiveInt(parser, "warmup", true);
    args.operation = optionalChoice(parser, "operation", {"encrypt", "decrypt", "both"});
    args.format = optionalChoice(parser, "format", {"csv", "json"});
    args.output = parser.value("output");
    return args;
}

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

// Command handlers
int handleEncrypt(QCommandLineParser &parser) {
    const CryptoArgs args = readCryptoArgs(parser, true);

    const auto modeOpt = modeFromString(args.mode);
    if (!modeOpt)
        throw UsageError("Nieprawidłowy tryb szyfrowania");

    QByteArray keyBytes;
    if (!args.keyHex.isEmpty()) {
        keyBytes = parseHexStrict(args.keyHex, "--key");
    } else {
        const QByteArray fileContent = FileIO::readAll(args.keyPath);
        keyBytes = parseHexStrict(QString::fromLatin1(fileContent), "--key-file");
    }

    auto blockCipher = makeBlockCipher(args.algorithm);
    if (!blockCipher)
        throw std::runtime_error("Nie udało się utworzyć szyfru blokowego");

    ModeCipher cipher(std::move(blockCipher));
    if (!cipher.setKey(keyBytes))
        throw UsageError("Nieprawidłowa długość klucza dla wybranego algorytmu");

    QByteArray iv;
    if (args.raw) {
        iv = parseHexStrict(args.iv, "--iv");
        if (*modeOpt != Mode::ECB && iv.size() != cipher.blockSize())
            throw UsageError("Nieprawidłowa długość IV");
    } else if (*modeOpt != Mode::ECB) {
        iv = generateRandomIv(cipher.blockSize());
    }

    if (!cipher.begin(*modeOpt, true, iv))
        throw std::runtime_error("Nie udało się zainicjalizować trybu szyfrowania");

    bool headerWritten = args.raw;

    FileIO::processFile(
        args.input,
        args.output,
        [&](const QByteArray &in, bool isLast, QByteArray &out) {
            if (!headerWritten) {
                out.append(buildFileHeader(args.algorithm, *modeOpt, iv));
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
        args.force
        );

    return 0;
}

int handleDecrypt(QCommandLineParser &parser) {
    const CryptoArgs args = readCryptoArgs(parser, false);
    Q_UNUSED(args);
    return 0;
}

int handleKeygen(QCommandLineParser &parser) {
    const KeygenArgs args = readKeygenArgs(parser);
    QByteArray key = Keygen::generateKey(args.algorithm, args.keySize);

    const QByteArray hex = key.toHex() + '\n';

    if (args.output.isEmpty() || args.output == "-") {
        QFile out;
        if (!out.open(stdout, QIODevice::WriteOnly))
            throw IoError("Nie można otworzyć stdout");
        out.write(hex);
        out.flush();
        return 0;
    }

    FileIO::writeAll(args.output, hex, args.force);

    QTextStream(stderr) << "Klucz zapisany do " << args.output << "\n";
    return 0;
}

int handleBench(QCommandLineParser &parser) {
    const BenchArgs args = readBenchArgs(parser);
    Q_UNUSED(args);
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
            handleBench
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