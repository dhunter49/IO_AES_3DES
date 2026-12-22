#include <QtTest>
#include <QProcess>
#include <QTemporaryDir>
#include <QFile>

class TestCliIntegration : public QObject
{
    Q_OBJECT

private:
    struct RunResult {
        int exitCode = -1;
        QByteArray stdOut;
        QByteArray stdErr;
    };

    RunResult runCli(const QStringList &args, const QByteArray &stdIn = {})
    {
        QProcess proc;
        proc.start(QStringLiteral(CLI_BIN_PATH), args);
        proc.waitForStarted(3000);
        if (!stdIn.isEmpty()) {
            proc.write(stdIn);
        }
        proc.closeWriteChannel();
        proc.waitForFinished(10000);

        RunResult res;
        res.exitCode = proc.exitCode();
        res.stdOut = proc.readAllStandardOutput();
        res.stdErr = proc.readAllStandardError();
        return res;
    }

private slots:
    void noArgsReturnsUsageError()
    {
        auto res = runCli({});
        QCOMPARE(res.exitCode, 1);
    }

    void helpReturnsZero()
    {
        auto res = runCli({"--help"});
        QCOMPARE(res.exitCode, 0);
    }

    void unknownCommandReturnsUsageError()
    {
        auto res = runCli({"unknowncmd"});
        QCOMPARE(res.exitCode, 1);
    }

    void keygenOutputsValidAes128Hex()
    {
        auto res = runCli({"keygen", "-a", "aes", "--key-size", "128"});
        QCOMPARE(res.exitCode, 0);
        const QByteArray trimmed = res.stdOut.trimmed();
        QCOMPARE(trimmed.size(), 32);
        QCOMPARE(QByteArray::fromHex(trimmed).size(), 16);
    }

    void encryptDecryptHeaderRoundTrip()
    {
        QSKIP("Brak implementacji szyfrów blokowych w makeBlockCipher()");

        // SKIPPED
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QString plainPath = dir.filePath("plain.bin");
        const QString encPath = dir.filePath("enc.bin");
        const QString decPath = dir.filePath("dec.bin");
        const QByteArray original("Testowe dane do zaszyfrowania z naglowkiem ENC1.");

        QFile f(plainPath);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(original);
        f.close();

        const QString keyHex = "00112233445566778899aabbccddeeff";

        auto encRes = runCli({"encrypt", "-a", "aes", "-m", "cbc", "--key", keyHex, "-i", plainPath, "-o", encPath, "-f"});
        QVERIFY2(encRes.exitCode == 0, encRes.stdErr.constData());

        QFile ef(encPath);
        QVERIFY(ef.open(QIODevice::ReadOnly));
        const QByteArray encData = ef.readAll();
        ef.close();
        QVERIFY(encData.startsWith("ENC1"));

        auto decRes = runCli({"decrypt", "--key", keyHex, "-i", encPath, "-o", decPath, "-f"});
        QCOMPARE(decRes.exitCode, 0);

        QFile df(decPath);
        QVERIFY(df.open(QIODevice::ReadOnly));
        QCOMPARE(df.readAll(), original);
        df.close();
    }

    void encryptDecryptRawRoundTrip()
    {
        QSKIP("Brak implementacji szyfrów blokowych w makeBlockCipher()");

        // SKIPPED
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QString plainPath = dir.filePath("plain.bin");
        const QString encPath = dir.filePath("enc.raw");
        const QString decPath = dir.filePath("dec.bin");
        const QByteArray original("Raw mode round-trip test 1234567890.");

        QFile f(plainPath);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(original);
        f.close();

        const QString keyHex = "00112233445566778899aabbccddeeff";
        const QString ivHex = "0102030405060708090a0b0c0d0e0f10";

        auto encRes = runCli({"encrypt", "--raw", "-a", "aes", "-m", "cbc", "--key", keyHex, "--iv", ivHex, "-i", plainPath, "-o", encPath, "-f"});
        QVERIFY2(encRes.exitCode == 0, encRes.stdErr.constData());

        auto decRes = runCli({"decrypt", "--raw", "-a", "aes", "-m", "cbc", "--key", keyHex, "--iv", ivHex, "-i", encPath, "-o", decPath, "-f"});
        QCOMPARE(decRes.exitCode, 0);

        QFile df(decPath);
        QVERIFY(df.open(QIODevice::ReadOnly));
        QCOMPARE(df.readAll(), original);
        df.close();
    }

    void encryptOddKeyHexFails()
    {
        auto res = runCli({"encrypt", "-a", "aes", "--key", "001"});
        QCOMPARE(res.exitCode, 1);
    }

    void decryptCorruptedHeaderFails()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QString badPath = dir.filePath("bad.bin");
        const QString outPath = dir.filePath("out.bin");

        QFile f(badPath);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("BADHDR_DATA");
        f.close();

        auto res = runCli({"decrypt", "--key", "00112233445566778899aabbccddeeff", "-i", badPath, "-o", outPath, "-f"});
        QVERIFY(res.exitCode != 0);
    }
};

QTEST_MAIN(TestCliIntegration)
#include "tst_cli_integration.moc"