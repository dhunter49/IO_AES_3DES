#include "threedes.h"
#include "threedes_tables.h"
#include "threedes_bits.h"

QString ThreeDES::name() const {
    return QStringLiteral("3DES");
}

int ThreeDES::blockSize() {
    return 8;
}

void ThreeDES::generateSubkeys(uint64_t key64, uint64_t subkeys[16]) {
    uint64_t key56 = ThreeDESBits::permute(key64, ThreeDESTables::PC1, 64, 56);

    uint32_t C = static_cast<uint32_t>((key56 >> 28) & 0x0FFFFFFF);
    uint32_t D = static_cast<uint32_t>(key56 & 0x0FFFFFFF);

    for (int round = 0; round < 16; ++round) {
        int shift = ThreeDESTables::SHIFTS[round];

        C = ((C << shift) | (C >> (28 - shift))) & 0x0FFFFFFF;
        D = ((D << shift) | (D >> (28 - shift))) & 0x0FFFFFFF;

        uint64_t combined = (static_cast<uint64_t>(C) << 28) | D;
        subkeys[round] = ThreeDESBits::permute(combined, ThreeDESTables::PC2, 56, 48);
    }
}

bool ThreeDES::setKey(const QByteArray &key) {
    if (key.size() != 16 && key.size() != 24) {
        m_keySet = false;
        return false;
    }

    const auto *data = reinterpret_cast<const uchar *>(key.constData());

    uint64_t k1 = ThreeDESBits::bytesToUint64(data);
    uint64_t k2 = ThreeDESBits::bytesToUint64(data + 8);
    uint64_t k3 = (key.size() == 24) ? ThreeDESBits::bytesToUint64(data + 16) : k1;

    generateSubkeys(k1, m_subkeys1);
    generateSubkeys(k2, m_subkeys2);
    generateSubkeys(k3, m_subkeys3);

    m_keySet = true;
    return true;
}

void ThreeDES::encryptBlock(const uchar *in, uchar *out) const {
    if (!m_keySet || !in || !out) return;

    uint64_t block = ThreeDESBits::bytesToUint64(in);

    block = desProcessBlock(block, m_subkeys1, false);
    block = desProcessBlock(block, m_subkeys2, true);
    block = desProcessBlock(block, m_subkeys3, false);

    ThreeDESBits::uint64ToBytes(block, out);
}

void ThreeDES::decryptBlock(const uchar *in, uchar *out) const {
    if (!m_keySet || !in || !out) return;

    uint64_t block = ThreeDESBits::bytesToUint64(in);

    block = desProcessBlock(block, m_subkeys3, true);
    block = desProcessBlock(block, m_subkeys2, false);
    block = desProcessBlock(block, m_subkeys1, true);

    ThreeDESBits::uint64ToBytes(block, out);
}

uint32_t ThreeDES::feistel(uint32_t right32, uint64_t subkey48) {

    uint64_t expanded = ThreeDESBits::permute(right32, ThreeDESTables::E, 32, 48);
    uint64_t xored = expanded ^ subkey48;

    uint32_t sboxOutput = 0;
    for (int i = 0; i < 8; ++i) {
        int shift = 42 - (i * 6);
        uint8_t sixBits = static_cast<uint8_t>((xored >> shift) & 0x3F);

        int row = ((sixBits & 0x20) >> 4) | (sixBits & 0x01);
        int col = (sixBits >> 1) & 0x0F;

        uint32_t val = ThreeDESTables::SBOX[i][row][col];
        sboxOutput = (sboxOutput << 4) | (val & 0x0F);
    }
    return static_cast<uint32_t>(
        ThreeDESBits::permute(sboxOutput, ThreeDESTables::P, 32, 32)
        );
}

uint64_t ThreeDES::desProcessBlock(uint64_t block64, const uint64_t subkeys[16], bool decrypt) {

    uint64_t permuted = ThreeDESBits::permute(block64, ThreeDESTables::IP, 64, 64);

    uint32_t L = static_cast<uint32_t>((permuted >> 32) & 0xFFFFFFFF);
    uint32_t R = static_cast<uint32_t>(permuted & 0xFFFFFFFF);


    for (int round = 0; round < 16; ++round) {
        int keyIdx = decrypt ? (15 - round) : round;
        uint32_t nextR = L ^ feistel(R, subkeys[keyIdx]);
        L = R;
        R = nextR;
    }


    uint64_t preOutput = (static_cast<uint64_t>(R) << 32) | L;
    return ThreeDESBits::permute(preOutput, ThreeDESTables::FP, 64, 64);
}