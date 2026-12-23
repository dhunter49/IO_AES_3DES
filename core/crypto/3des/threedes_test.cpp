#include <QtTest>
#include <QByteArray>
#include "threedes.h"

class ThreeDESTest : public QObject {
    Q_OBJECT

private slots:
    void metadata();
    void invalidKeyLengths_data();
    void invalidKeyLengths();
    void validKeyLengths();
    void keyResetAfterInvalidKey();
    void desVectors_data();
    void desVectors();
    void twoKeyMatchesThreeKey();
    void parityBitsIgnored();
    void threeKeyRoundTripAndInPlace();
    void encryptDecryptWithoutKeyDoNothing();
};

void ThreeDESTest::metadata() {
    ThreeDES des;
    QCOMPARE(des.name(), QStringLiteral("3DES"));
    QCOMPARE(des.blockSize(), 8);
}

void ThreeDESTest::invalidKeyLengths_data() {
    QTest::addColumn<int>("length");
    QTest::newRow("0 B")  << 0;
    QTest::newRow("8 B")  << 8;
    QTest::newRow("15 B") << 15;
    QTest::newRow("17 B") << 17;
    QTest::newRow("23 B") << 23;
    QTest::newRow("25 B") << 25;
    QTest::newRow("32 B") << 32;
}

void ThreeDESTest::invalidKeyLengths() {
    QFETCH(int, length);
    ThreeDES des;
    QVERIFY(!des.setKey(QByteArray(length, '\x03')));
}

void ThreeDESTest::validKeyLengths() {
    ThreeDES des;
    QVERIFY(des.setKey(QByteArray(16, '\x01')));
    QVERIFY(des.setKey(QByteArray(24, '\x02')));
}

void ThreeDESTest::keyResetAfterInvalidKey() {
    ThreeDES des;
    QVERIFY(des.setKey(QByteArray(24, '\x01')));
    QVERIFY(!des.setKey(QByteArray(8, '\x02')));

    const QByteArray pt("listopad");
    const QByteArray sentinel = QByteArray::fromHex("AAAAAAAAAAAAAAAA");
    QByteArray out = sentinel;

    des.encryptBlock(reinterpret_cast<const uchar *>(pt.constData()),
                     reinterpret_cast<uchar *>(out.data()));
    QCOMPARE(out, sentinel);
}

void ThreeDESTest::desVectors_data() {
    QTest::addColumn<QByteArray>("key");
    QTest::addColumn<QByteArray>("plaintext");
    QTest::addColumn<QByteArray>("expected");

    const QByteArray kDes = QByteArray::fromHex("133457799BBCDFF1");
    const QByteArray kOther = QByteArray::fromHex("0123456789ABCDEF");
    const QByteArray pt = QByteArray::fromHex("0123456789ABCDEF");
    const QByteArray ct = QByteArray::fromHex("85E813540F0AB405");

    // K1 = K2 = K3 -> EDE
    QTest::newRow("K1=K2=K3") << (kDes + kDes + kDes) << pt << ct;
    // K1 = K2 -> D(E(x))
    QTest::newRow("K1=K2, K3=DES") << (kOther + kOther + kDes) << pt << ct;
    // K2 = K3 -> E(D(x))
    QTest::newRow("K1=DES, K2=K3") << (kDes + kOther + kOther) << pt << ct;
}

void ThreeDESTest::desVectors() {
    QFETCH(QByteArray, key);
    QFETCH(QByteArray, plaintext);
    QFETCH(QByteArray, expected);

    ThreeDES des;
    QByteArray ct(8, '\0');
    QByteArray dec(8, '\0');

    QVERIFY(des.setKey(key));
    des.encryptBlock(reinterpret_cast<const uchar *>(plaintext.constData()),
                     reinterpret_cast<uchar *>(ct.data()));
    QCOMPARE(ct.toHex().toUpper(), expected.toHex().toUpper());

    des.decryptBlock(reinterpret_cast<const uchar *>(ct.constData()),
                     reinterpret_cast<uchar *>(dec.data()));
    QCOMPARE(dec, plaintext);
}

void ThreeDESTest::twoKeyMatchesThreeKey() {
    ThreeDES des;
    const QByteArray key16 = QByteArray::fromHex("0123456789ABCDEF23456789ABCDEF01");
    const QByteArray key24 = key16 + key16.left(8);
    const QByteArray pt("listopad");

    QByteArray ct16(8, '\0');
    QByteArray ct24(8, '\0');

    QVERIFY(des.setKey(key16));
    des.encryptBlock(reinterpret_cast<const uchar *>(pt.constData()),
                     reinterpret_cast<uchar *>(ct16.data()));

    QVERIFY(des.setKey(key24));
    des.encryptBlock(reinterpret_cast<const uchar *>(pt.constData()),
                     reinterpret_cast<uchar *>(ct24.data()));

    QCOMPARE(ct16, ct24);
}

void ThreeDESTest::parityBitsIgnored() {
    ThreeDES des;
    const QByteArray key = QByteArray::fromHex("0123456789ABCDEF23456789ABCDEF01456789ABCDEF0123");
    QByteArray flipped = key;
    for (char &b : flipped) {
        b = static_cast<char>(static_cast<unsigned char>(b) ^ 0x01);
    }

    const QByteArray pt("listopad");
    QByteArray ct1(8, '\0');
    QByteArray ct2(8, '\0');

    QVERIFY(des.setKey(key));
    des.encryptBlock(reinterpret_cast<const uchar *>(pt.constData()),
                     reinterpret_cast<uchar *>(ct1.data()));

    QVERIFY(des.setKey(flipped));
    des.encryptBlock(reinterpret_cast<const uchar *>(pt.constData()),
                     reinterpret_cast<uchar *>(ct2.data()));

    QCOMPARE(ct1, ct2);
}

void ThreeDESTest::threeKeyRoundTripAndInPlace() {
    ThreeDES des;
    const QByteArray key24 = QByteArray::fromHex("0123456789ABCDEF23456789ABCDEF01456789ABCDEF0123");
    const QByteArray pt("listopad");
    QByteArray buf = pt;

    QVERIFY(des.setKey(key24));
    des.encryptBlock(reinterpret_cast<const uchar *>(buf.constData()),
                     reinterpret_cast<uchar *>(buf.data()));
    QCOMPARE(buf.toHex().toUpper(), QByteArray("3D48A3BFD4C45872"));

    des.decryptBlock(reinterpret_cast<const uchar *>(buf.constData()),
                     reinterpret_cast<uchar *>(buf.data()));
    QCOMPARE(buf, pt);
}

void ThreeDESTest::encryptDecryptWithoutKeyDoNothing() {
    ThreeDES des;
    const QByteArray pt("listopad");
    const QByteArray sentinel = QByteArray::fromHex("AAAAAAAAAAAAAAAA");
    QByteArray out = sentinel;

    des.encryptBlock(reinterpret_cast<const uchar *>(pt.constData()),
                     reinterpret_cast<uchar *>(out.data()));
    QCOMPARE(out, sentinel);

    des.decryptBlock(reinterpret_cast<const uchar *>(pt.constData()),
                     reinterpret_cast<uchar *>(out.data()));
    QCOMPARE(out, sentinel);
}

QTEST_APPLESS_MAIN(ThreeDESTest)
#include "threedes_test.moc"