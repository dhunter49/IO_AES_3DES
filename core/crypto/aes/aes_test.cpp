#include <QTest>
#include "aes/gf2_8.h"
#include "aes/aes.h"

class GF2_8_test : public QObject {
	Q_OBJECT

private slots:
	void multiplication_data();
	void multiplication();

	void exponentiation_data();
	void exponentiation();

	void mult_inverse();
};

void GF2_8_test::multiplication_data()
{
	QTest::addColumn<int>("a");
	QTest::addColumn<int>("b");
	QTest::addColumn<int>("result");

	QTest::newRow("a*0 = 0") << 49 << 0 << 0;
	QTest::newRow("a*1 = a") << 255 << 1 << 255;
	QTest::newRow("a*b = c") << 87 << 163 << 207;
}

void GF2_8_test::multiplication()
{
	QFETCH(int, a);
	QFETCH(int, b);
	QFETCH(int, result);

	QCOMPARE((int)GF2_8::mult(a, b), result);
}

void GF2_8_test::exponentiation_data()
{
	QTest::addColumn<int>("a");
	QTest::addColumn<int>("n");
	QTest::addColumn<int>("result");

	QTest::newRow("a^0 = 1") << 68 << 0 << 1;
	QTest::newRow("a^1 = a") << 142 << 1 << 142;
	QTest::newRow("a^n = b") << 152 << 254 << 42;
}

void GF2_8_test::exponentiation()
{
	QFETCH(int, a);
	QFETCH(int, n);
	QFETCH(int, result);

	QCOMPARE((int)GF2_8::pow(a, n), result);
}

void GF2_8_test::mult_inverse()
{
	uint8_t a = 100;
	uint8_t inv_a = GF2_8::inv(100);
	QCOMPARE((int)GF2_8::mult(a, inv_a), 1);
}

class AesTest : public QObject {
	Q_OBJECT

private slots:
	void sub_bytes();
	void shift_rows();
	void mix_columns();
	void add_round_key();

	void key_expansion_data();
	void key_expansion();

	void encryptBlock_data();
	void decryptBlock_data();

	void encryptBlock();
	void decryptBlock();
};

void AesTest::sub_bytes() {
	uint8_t before[16] = {
		0x19, 0xa0, 0x9a, 0xe9,
		0x3d, 0xf4, 0xc6, 0xf8,
		0xe3, 0xe2, 0x8d, 0x48,
		0xbe, 0x2b, 0x2a, 0x08
	};
	uint8_t after[16] = {
		0xd4, 0xe0, 0xb8, 0x1e,
		0x27, 0xbf, 0xb4, 0x41,
		0x11, 0x98, 0x5d, 0x52,
		0xae, 0xf1, 0xe5, 0x30
	};

	AesBlockCipher aes;
	aes.sub_bytes(before);

	QCOMPARE(AesBlockCipher::states_match(before, after), true);
}

void AesTest::shift_rows()
{
	uint8_t before[16] = {
		0xd4, 0xe0, 0xb8, 0x1e,
		0x27, 0xbf, 0xb4, 0x41,
		0x11, 0x98, 0x5d, 0x52,
		0xae, 0xf1, 0xe5, 0x30
	};
	uint8_t after[16] = {
		0xd4, 0xe0, 0xb8, 0x1e,
		0xbf, 0xb4, 0x41, 0x27,
		0x5d, 0x52, 0x11, 0x98,
		0x30, 0xae, 0xf1, 0xe5
	};

	AesBlockCipher aes;
	aes.shift_rows(before);

	QCOMPARE(AesBlockCipher::states_match(before, after), true);
}

void AesTest::mix_columns()
{
	uint8_t before[16] = {
		0xd4, 0xe0, 0xb8, 0x1e,
		0xbf, 0xb4, 0x41, 0x27,
		0x5d, 0x52, 0x11, 0x98,
		0x30, 0xae, 0xf1, 0xe5
	};
	uint8_t after[16] = {
		0x04, 0xe0, 0x48, 0x28,
		0x66, 0xcb, 0xf8, 0x06,
		0x81, 0x19, 0xd3, 0x26,
		0xe5, 0x9a, 0x7a, 0x4c
	};

	AesBlockCipher aes;
	aes.mix_columns(before);

	QCOMPARE(AesBlockCipher::states_match(before, after), true);
}

void AesTest::add_round_key()
{
	uint8_t before[16] = {
		0x32, 0x88, 0x31, 0xe0,
		0x43, 0x5a, 0x31, 0x37,
		0xf6, 0x30, 0x98, 0x07,
		0xa8, 0x8d, 0xa2, 0x34
	};
	uint8_t round_key[16] = { 0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6, 0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c };
	uint8_t after[16] = {
		0x19, 0xa0, 0x9a, 0xe9,
		0x3d, 0xf4, 0xc6, 0xf8,
		0xe3, 0xe2, 0x8d, 0x48,
		0xbe, 0x2b, 0x2a, 0x08
	};

	AesBlockCipher aes;
	aes.add_round_key(before, round_key);

	QCOMPARE(AesBlockCipher::states_match(before, after), true);
}

void AesTest::key_expansion_data()
{
	QTest::addColumn<QByteArray>("key");
	QTest::addColumn<int>("key_length");
	QTest::addColumn<QByteArray>("expected_expanded_key");

	const QByteArray key_128 = QByteArray::fromHex(
		"2b7e151628aed2a6abf7158809cf4f3c"
	);
	const QByteArray key_192 = QByteArray::fromHex(
		"8e73b0f7da0e6452c810f32b809079e562f8ead2522c6b7b"
	);
	const QByteArray key_256 = QByteArray::fromHex(
		"603deb1015ca71be2b73aef0857d7781"
		"1f352c073b6108d72d9810a30914dff4"
	);

	const QByteArray expanded_key_128 = QByteArray::fromHex(
		"2b7e151628aed2a6abf7158809cf4f3c"
		"a0fafe1788542cb123a339392a6c7605"
		"f2c295f27a96b9435935807a7359f67f"
		"3d80477d4716fe3e1e237e446d7a883b"
		"ef44a541a8525b7fb671253bdb0bad00"
		"d4d1c6f87c839d87caf2b8bc11f915bc"
		"6d88a37a110b3efddbf98641ca0093fd"
		"4e54f70e5f5fc9f384a64fb24ea6dc4f"
		"ead27321b58dbad2312bf5607f8d292f"
		"ac7766f319fadc2128d12941575c006e"
		"d014f9a8c9ee2589e13f0cc8b6630ca6"
	);
	const QByteArray expanded_key_192 = QByteArray::fromHex(
		"8e73b0f7da0e6452c810f32b809079e562f8ead2522c6b7b"
		"fe0c91f72402f5a5ec12068e6c827f6b0e7a95b95c56fec2"
		"4db7b4bd69b5411885a74796e92538fde75fad44bb095386"
		"485af05721efb14fa448f6d94d6dce24aa326360113b30e6"
		"a25e7ed583b1cf9a27f939436a94f767c0a69407d19da4e1"
		"ec1786eb6fa64971485f703222cb8755e26d135233f0b7b3"
		"40beeb282f18a2596747d26b458c553ea7e1466c9411f1df"
		"821f750aad07d753ca4005388fcc5006282d166abc3ce7b5"
		"e98ba06f448c773c8ecc720401002202"
	);
	const QByteArray expanded_key_256 = QByteArray::fromHex(
		"603deb1015ca71be2b73aef0857d77811f352c073b6108d72d9810a30914dff4"
		"9ba354118e6925afa51a8b5f2067fcdea8b09c1a93d194cdbe49846eb75d5b9a"
		"d59aecb85bf3c917fee94248de8ebe96b5a9328a2678a647983122292f6c79b3"
		"812c81addadf48ba24360af2fab8b46498c5bfc9bebd198e268c3ba709e04214"
		"68007bacb2df331696e939e46c518d80c814e20476a9fb8a5025c02d59c58239"
		"de1369676ccc5a71fa2563959674ee155886ca5d2e2f31d77e0af1fa27cf73c3"
		"749c47ab18501ddae2757e4f7401905acafaaae3e4d59b349adf6acebd10190d"
		"fe4890d1e6188d0b046df344706c631e");

	QTest::newRow("AES-128 (16 byte key)") << key_128 << 176 << expanded_key_128;
	QTest::newRow("AES-192 (24 byte key)") << key_192 << 208 << expanded_key_192;
	QTest::newRow("AES-256 (32 byte key)") << key_256 << 240 << expanded_key_256;
}

void AesTest::key_expansion()
{
	QFETCH(QByteArray, key);
	QFETCH(int, key_length);
	QFETCH(QByteArray, expected_expanded_key);

	QVERIFY(key_length > 0 && key_length <= 240);

	AesBlockCipher aes;
	QVERIFY(aes.setKey(key));
	aes.key_expansion();

	const QByteArray actual_expanded_key(reinterpret_cast<const char*>(aes.m_expanded_key), key_length);

	QCOMPARE(actual_expanded_key, expected_expanded_key);
}

void AesTest::encryptBlock_data()
{
	QTest::addColumn<QByteArray>("key");
	QTest::addColumn<QByteArray>("plaintext");
	QTest::addColumn<QByteArray>("ciphertext");

	const QByteArray plaintext = QByteArray::fromHex("6bc1Bee22e409f96e93d7e117393172a");

	const QByteArray key_128 = QByteArray::fromHex("2b7e151628aed2a6abf7158809cf4f3c");
	const QByteArray ciphertext_128 = QByteArray::fromHex("3ad77bb40d7a3660a89ecaf32466ef97");

	const QByteArray key_192 = QByteArray::fromHex("8e73b0f7da0e6452c810f32b809079e562f8ead2522c6b7b");
	const QByteArray ciphertext_192 = QByteArray::fromHex("bd334f1d6e45f25ff712a214571fa5cc");

	const QByteArray key_256 = QByteArray::fromHex("603deb1015ca71be2b73aef0857d77811f352c073b6108d72d9810a30914dff4");
	const QByteArray ciphertext_256 = QByteArray::fromHex("f3eed1bdb5d2a03c064b5a7e3db181f8");

	QTest::newRow("AES-128 ECB") << key_128 << plaintext << ciphertext_128;
	QTest::newRow("AES-192 ECB") << key_192 << plaintext << ciphertext_192;
	QTest::newRow("AES-256 ECB") << key_256 << plaintext << ciphertext_256;
}

void AesTest::decryptBlock_data()
{
	QTest::addColumn<QByteArray>("key");
	QTest::addColumn<QByteArray>("plaintext");
	QTest::addColumn<QByteArray>("ciphertext");

	const QByteArray plaintext = QByteArray::fromHex("6bc1Bee22e409f96e93d7e117393172a");

	const QByteArray key_128 = QByteArray::fromHex("2b7e151628aed2a6abf7158809cf4f3c");
	const QByteArray ciphertext_128 = QByteArray::fromHex("3ad77bb40d7a3660a89ecaf32466ef97");

	const QByteArray key_192 = QByteArray::fromHex("8e73b0f7da0e6452c810f32b809079e562f8ead2522c6b7b");
	const QByteArray ciphertext_192 = QByteArray::fromHex("bd334f1d6e45f25ff712a214571fa5cc");

	const QByteArray key_256 = QByteArray::fromHex("603deb1015ca71be2b73aef0857d77811f352c073b6108d72d9810a30914dff4");
	const QByteArray ciphertext_256 = QByteArray::fromHex("f3eed1bdb5d2a03c064b5a7e3db181f8");

	QTest::newRow("AES-128 ECB") << key_128 << plaintext << ciphertext_128;
	QTest::newRow("AES-192 ECB") << key_192 << plaintext << ciphertext_192;
	QTest::newRow("AES-256 ECB") << key_256 << plaintext << ciphertext_256;
}

void AesTest::encryptBlock()
{
	QFETCH(QByteArray, key);
	QFETCH(QByteArray, plaintext);
	QFETCH(QByteArray, ciphertext);

	AesBlockCipher aes;
	QVERIFY(aes.setKey(key));
	aes.key_expansion();

	QByteArray out(16, Qt::Uninitialized);
	aes.encryptBlock(
		reinterpret_cast<const uchar*>(plaintext.constData()),
		reinterpret_cast<uchar*>(out.data())
	);

	QCOMPARE(out, ciphertext);
}

void AesTest::decryptBlock()
{
	QFETCH(QByteArray, key);
	QFETCH(QByteArray, plaintext);
	QFETCH(QByteArray, ciphertext);

	AesBlockCipher aes;
	QVERIFY(aes.setKey(key));
	aes.key_expansion();

	QByteArray out(16, Qt::Uninitialized);
	aes.decryptBlock(
		reinterpret_cast<const uchar*>(ciphertext.constData()),
		reinterpret_cast<uchar*>(out.data())
	);

	QCOMPARE(out, plaintext);
}

int main(int argc, char* argv[])
{
	QCoreApplication app(argc, argv);

	int status = 0;
	auto runTest = [&status, argc, argv](QObject* obj) {
		status |= QTest::qExec(obj, argc, argv);
	};

	runTest(new GF2_8_test);
	std::cout << std::endl;
	runTest(new AesTest);
	return status;
}
#include "aes_test.moc"