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
    if (!m_keySet) return;
    Q_UNUSED(in);
    Q_UNUSED(out);

}

void ThreeDES::decryptBlock(const uchar *in, uchar *out) const {
    if (!m_keySet) return;
    Q_UNUSED(in);
    Q_UNUSED(out);
}