#include "argumentParsersAndValidators.h"
#include "usageError.h"

namespace {
// Arguments validation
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

} // namespace

// Arguments parsing helpers
CryptoArguments parseAndValidateCryptoArguments(const QCommandLineParser &parser, bool isEncrypt){
    CryptoArguments arguments;
    // Parse all argumets, also verify them. File verification later on.
    // Here only UsageErrors may be thrown.
    arguments.raw = parser.isSet("raw");
    arguments.force = parser.isSet("force");
    arguments.output = parser.value("output");
    arguments.input = parser.value("input");
    arguments.implementation = optionalChoice(parser, "impl", {"soft", "aesni", "auto"});

    // Strictly one option should be set out of --key and --key-file
    if(parser.isSet("key-file") && parser.isSet("key"))
        throw UsageError("nie można użyć opcji --key oraz --key-file jednocześnie");
    if(!parser.isSet("key-file") && !parser.isSet("key"))
        throw UsageError("zdefiniuj klucz używając --key lub --key-file");

    if (parser.isSet("key-file"))
        arguments.keyPath = parser.value("key-file");
    else
        arguments.keyHex = parser.value("key");

    if(isEncrypt || arguments.raw) {
        // Check if algorithm is set correctly when it's required
        const QString algorithmString = required(parser, "algorithm").toLower();
        const auto algorithm = algorithmFromString(algorithmString);
        if(!algorithm)
            throw UsageError("niepoprawna wartość --algorithm: " + algorithmString.toStdString());
        arguments.algorithm = *algorithm;
    } else if (parser.isSet("algorithm"))
        // Decrypting and no --raw
        // Throw error when algorithm shall not be set, but is
        throw UsageError("Opcja --algorithm może być ustawiona tylko razem z --raw");

    // Check if other options are set when --raw is
    if(arguments.raw){
        const QString modeString = required(parser, "mode").toLower();
        const auto mode = modeFromString(modeString);
        if(!mode)
            throw UsageError("niepoprawna wartość --mode: " + modeString.toStdString());
        arguments.mode = *mode;

        if (*arguments.mode != Mode::ECB) {
            arguments.iv = required(parser, "iv");
        } else if (parser.isSet("iv")) {
            throw UsageError("opcja --iv nie jest dozwolona w trybie ECB");
        }
    } else {
        // Without --raw, --iv is forbidden and --mode cannot override header on decrypt
        if (parser.isSet("iv"))
            throw UsageError("opcja --iv jest dozwolona tylko z --raw");
        if (!isEncrypt && parser.isSet("mode"))
            throw UsageError("opcja --mode przy deszyfrowaniu jest dozwolona tylko z --raw");
        if (isEncrypt) {
            const QString modeString = parser.value("mode").toLower();
            const auto mode = modeFromString(modeString);
            if(!mode)
                throw UsageError("niepoprawna wartość --mode: " + modeString.toStdString());
            arguments.mode = *mode;
        }
    }

    // Check if --key-size is used only when applicable
    if (parser.isSet("key-size")) {
        if (arguments.algorithm.has_value() && *arguments.algorithm != Algorithm::Aes)
            throw UsageError("opcja --key-size dotyczy wyłącznie algorytmu AES");
        if (!isEncrypt && !arguments.raw)
            throw UsageError("opcja --key-size przy deszyfrowaniu jest dozwolona tylko z --raw");
    }
    arguments.keySize = optionalChoice(parser, "key-size", {"128", "192", "256"}).toInt();

    return arguments;
}

KeygenArguments parseAndValidateKeygenArguments(const QCommandLineParser &parser) {
    KeygenArguments arguments;
    // Algorithm is always required for keygen
    const QString algorithmString = required(parser, "algorithm");
    const auto algorithm = algorithmFromString(algorithmString);
    if(!algorithm)
        throw UsageError("niepoprawna wartość --algorithm: " + algorithmString.toStdString());
    arguments.algorithm = *algorithm;

    // --key-size applies only to AES
    if (parser.isSet("key-size") && arguments.algorithm != Algorithm::Aes)
        throw UsageError("opcja --key-size dotyczy wyłącznie algorytmu AES");
    arguments.keySize = optionalChoice(parser, "key-size", {"128", "192", "256"}).toInt();

    arguments.output = parser.value("output");
    arguments.force = parser.isSet("force");
    return arguments;
}

BenchArguments parseAndValidateBenchmarkArguments(const QCommandLineParser &parser) {
    BenchArguments arguments;
    // Parse comma-separated lists (or 'all')
    arguments.algorithms = choiceList(parser, "algorithm", {"aes", "3des"}, true);
    arguments.implementations = choiceList(parser, "impl", {"soft", "aesni"}, true);
    arguments.modes = choiceList(parser, "mode", {"ecb", "cbc", "ctr"}, true);

    arguments.sizes = parser.value("sizes").split(',', Qt::SkipEmptyParts);
    if (arguments.sizes.isEmpty())
        throw UsageError("pusta lista dla --sizes");

    // Validate repetition counts and output formatting
    arguments.iterations = positiveInt(parser, "iterations", false);
    arguments.warmup = positiveInt(parser, "warmup", true);
    arguments.operation = optionalChoice(parser, "operation", {"encrypt", "decrypt", "both"});
    arguments.format = optionalChoice(parser, "format", {"csv", "json"});
    arguments.output = parser.value("output");
    return arguments;
}
