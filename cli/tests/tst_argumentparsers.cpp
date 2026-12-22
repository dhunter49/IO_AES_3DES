#include <QtTest>
#include <QCommandLineParser>
#include "argumentParsersAndValidators.h"
#include "usageError.h"

class TestArgumentParsers : public QObject
{
    Q_OBJECT

private:
    void setupCryptoParser(QCommandLineParser &p)
    {
        p.addOption(QCommandLineOption(QStringList{"a", "algorithm"}, "", "alg"));
        p.addOption(QCommandLineOption("impl", "", "impl", "auto"));
        p.addOption(QCommandLineOption(QStringList{"m", "mode"}, "", "mode", "cbc"));
        p.addOption(QCommandLineOption(QStringList{"k", "key-file"}, "", "file"));
        p.addOption(QCommandLineOption("key", "", "hex"));
        p.addOption(QCommandLineOption("key-size", "", "bits", "128"));
        p.addOption(QCommandLineOption(QStringList{"i", "input"}, "", "file", "-"));
        p.addOption(QCommandLineOption(QStringList{"o", "output"}, "", "file", "-"));
        p.addOption(QCommandLineOption(QStringList{"f", "force"}));
        p.addOption(QCommandLineOption("raw"));
        p.addOption(QCommandLineOption("iv", "", "hex"));
    }

    void setupKeygenParser(QCommandLineParser &p)
    {
        p.addOption(QCommandLineOption(QStringList{"a", "algorithm"}, "", "alg"));
        p.addOption(QCommandLineOption("key-size", "", "bits", "128"));
        p.addOption(QCommandLineOption(QStringList{"o", "output"}, "", "file", "-"));
        p.addOption(QCommandLineOption(QStringList{"f", "force"}));
    }

    void setupBenchParser(QCommandLineParser &p)
    {
        p.addOption(QCommandLineOption(QStringList{"a", "algorithm"}, "", "alg", "all"));
        p.addOption(QCommandLineOption("impl", "", "impl", "all"));
        p.addOption(QCommandLineOption(QStringList{"m", "mode"}, "", "mode", "cbc"));
        p.addOption(QCommandLineOption("sizes", "", "list", "1MB"));
        p.addOption(QCommandLineOption(QStringList{"n", "iterations"}, "", "n", "100"));
        p.addOption(QCommandLineOption("warmup", "", "n", "5"));
        p.addOption(QCommandLineOption("operation", "", "op", "both"));
        p.addOption(QCommandLineOption("format", "", "fmt", "csv"));
        p.addOption(QCommandLineOption(QStringList{"o", "output"}, "", "file", "-"));
    }

private slots:
    void encryptValidMinimal()
    {
        QCommandLineParser p;
        setupCryptoParser(p);
        QVERIFY(p.parse({"app", "-a", "aes", "--key", "00112233"}));
        auto args = parseAndValidateCryptoArguments(p, true);
        QCOMPARE(args.algorithm.value(), Algorithm::Aes);
        QCOMPARE(args.mode.value(), Mode::CBC);
        QCOMPARE(args.keyHex, QString("00112233"));
        QCOMPARE(args.keySize, 128);
    }

    void encryptMissingKeyThrows()
    {
        QCommandLineParser p;
        setupCryptoParser(p);
        QVERIFY(p.parse({"app", "-a", "aes"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateCryptoArguments(p, true));
    }

    void encryptBothKeyAndKeyFileThrows()
    {
        QCommandLineParser p;
        setupCryptoParser(p);
        QVERIFY(p.parse({"app", "-a", "aes", "--key", "0011", "--key-file", "k.txt"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateCryptoArguments(p, true));
    }

    void encryptInvalidAlgorithmThrows()
    {
        QCommandLineParser p;
        setupCryptoParser(p);
        QVERIFY(p.parse({"app", "-a", "des", "--key", "0011"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateCryptoArguments(p, true));
    }

    void encryptInvalidModeThrows()
    {
        QCommandLineParser p;
        setupCryptoParser(p);
        QVERIFY(p.parse({"app", "-a", "aes", "-m", "gcm", "--key", "0011"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateCryptoArguments(p, true));
    }

    void encryptInvalidImplThrows()
    {
        QCommandLineParser p;
        setupCryptoParser(p);
        QVERIFY(p.parse({"app", "-a", "aes", "--impl", "neon", "--key", "0011"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateCryptoArguments(p, true));
    }

    void encryptKeySizeFor3DesThrows()
    {
        QCommandLineParser p;
        setupCryptoParser(p);
        QVERIFY(p.parse({"app", "-a", "3des", "--key-size", "192", "--key", "0011"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateCryptoArguments(p, true));
    }

    void encryptIvWithoutRawThrows()
    {
        QCommandLineParser p;
        setupCryptoParser(p);
        QVERIFY(p.parse({"app", "-a", "aes", "--key", "0011", "--iv", "aabb"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateCryptoArguments(p, true));
    }

    void decryptAlgorithmWithoutRawThrows()
    {
        QCommandLineParser p;
        setupCryptoParser(p);
        QVERIFY(p.parse({"app", "-a", "aes", "--key", "0011"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateCryptoArguments(p, false));
    }

    void decryptModeWithoutRawThrows()
    {
        QCommandLineParser p;
        setupCryptoParser(p);
        QVERIFY(p.parse({"app", "-m", "cbc", "--key", "0011"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateCryptoArguments(p, false));
    }

    void decryptKeySizeWithoutRawThrows()
    {
        QCommandLineParser p;
        setupCryptoParser(p);
        QVERIFY(p.parse({"app", "--key-size", "256", "--key", "0011"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateCryptoArguments(p, false));
    }

    void rawWithoutModeThrows()
    {
        QCommandLineParser p;
        setupCryptoParser(p);
        QVERIFY(p.parse({"app", "--raw", "-a", "aes", "--key", "0011", "--iv", "aabb"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateCryptoArguments(p, true));
    }

    void rawCbcWithoutIvThrows()
    {
        QCommandLineParser p;
        setupCryptoParser(p);
        QVERIFY(p.parse({"app", "--raw", "-a", "aes", "-m", "cbc", "--key", "0011"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateCryptoArguments(p, true));
    }

    void rawEcbWithIvThrows()
    {
        QCommandLineParser p;
        setupCryptoParser(p);
        QVERIFY(p.parse({"app", "--raw", "-a", "aes", "-m", "ecb", "--key", "0011", "--iv", "aabb"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateCryptoArguments(p, true));
    }

    void keygenValidAes256()
    {
        QCommandLineParser p;
        setupKeygenParser(p);
        QVERIFY(p.parse({"app", "-a", "aes", "--key-size", "256", "-o", "out.key", "-f"}));
        auto args = parseAndValidateKeygenArguments(p);
        QCOMPARE(args.algorithm, Algorithm::Aes);
        QCOMPARE(args.keySize, 256);
        QCOMPARE(args.output, QString("out.key"));
        QVERIFY(args.force);
    }

    void keygenMissingAlgorithmThrows()
    {
        QCommandLineParser p;
        setupKeygenParser(p);
        QVERIFY(p.parse({"app"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateKeygenArguments(p));
    }

    void keygenKeySizeFor3DesThrows()
    {
        QCommandLineParser p;
        setupKeygenParser(p);
        QVERIFY(p.parse({"app", "-a", "3des", "--key-size", "128"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateKeygenArguments(p));
    }

    void benchValidListsAndZeroWarmup()
    {
        QCommandLineParser p;
        setupBenchParser(p);
        QVERIFY(p.parse({"app", "-a", "aes,3des", "-m", "ecb,ctr", "--sizes", "1KB,1MB", "-n", "10", "--warmup", "0", "--operation", "encrypt", "--format", "json"}));
        auto args = parseAndValidateBenchmarkArguments(p);
        QCOMPARE(args.algorithms, (QStringList{"aes", "3des"}));
        QCOMPARE(args.implementations, (QStringList{"all"}));
        QCOMPARE(args.modes, (QStringList{"ecb", "ctr"}));
        QCOMPARE(args.sizes, (QStringList{"1KB", "1MB"}));
        QCOMPARE(args.iterations, 10);
        QCOMPARE(args.warmup, 0);
        QCOMPARE(args.operation, QString("encrypt"));
        QCOMPARE(args.format, QString("json"));
    }

    void benchAllCombinedWithValueThrows()
    {
        QCommandLineParser p;
        setupBenchParser(p);
        QVERIFY(p.parse({"app", "-a", "all,aes"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateBenchmarkArguments(p));
    }

    void benchEmptySizesThrows()
    {
        QCommandLineParser p;
        setupBenchParser(p);
        QVERIFY(p.parse({"app", "--sizes", ""}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateBenchmarkArguments(p));
    }

    void benchInvalidIterationsThrows()
    {
        QCommandLineParser p;
        setupBenchParser(p);
        QVERIFY(p.parse({"app", "-n", "0"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateBenchmarkArguments(p));

        QCommandLineParser p2;
        setupBenchParser(p2);
        QVERIFY(p2.parse({"app", "-n", "abc"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateBenchmarkArguments(p2));
    }

    void benchNegativeWarmupThrows()
    {
        QCommandLineParser p;
        setupBenchParser(p);
        QVERIFY(p.parse({"app", "--warmup", "-1"}));
        QVERIFY_THROWS_EXCEPTION(UsageError, parseAndValidateBenchmarkArguments(p));
    }
};

QTEST_MAIN(TestArgumentParsers)
#include "tst_argumentparsers.moc"