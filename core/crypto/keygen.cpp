#include "keygen.h"
#include <QRandomGenerator>

bool isValidAesKeySize(int bits)
{
    return bits == 128 || bits == 192 || bits == 256;
}

// Generates key sizes: 16 bytes, 24 bytes, 32 bytes for aes and 24 bytes for 3des
QByteArray Keygen::generateKey(Algorithm algo, int aesBits)
{
    int bytes;
    if (algo == Algorithm::Aes) {
        if (!isValidAesKeySize(aesBits))
            return {};
        bytes = aesBits / 8;
    } else {
        bytes = 24;
    }

    QByteArray key(bytes, Qt::Uninitialized);
    for (int i = 0; i < bytes; ++i)
        key[i] = static_cast<char>(QRandomGenerator::system()->bounded(256));

    if (algo == Algorithm::TripleDes)
        setDesParity(key);
    return key;
}

void Keygen::setDesParity(QByteArray &key)
{
    for (char &c : key) {
        quint8 b = static_cast<quint8>(c) & 0xFE;
        int ones = 0;
        for (int i = 1; i < 8; ++i) ones += (b >> i) & 1;
        if (ones % 2 == 0) b |= 1;
        c = static_cast<char>(b);
    }
}