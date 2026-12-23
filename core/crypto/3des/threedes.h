#ifndef THREEDES_H
#define THREEDES_H

#include "../iblockcipher.h"
#include <cstdint>
#include <QByteArray>
#include <QString>

class ThreeDES : public IBlockCipher {
public:
    ThreeDES() = default;
    ~ThreeDES() override = default;

    QString name() const override;
    int blockSize() override;
    bool setKey(const QByteArray &key) override;

    void encryptBlock(const uchar *in, uchar *out) const override;
    void decryptBlock(const uchar *in, uchar *out) const override;

private:
    uint64_t m_subkeys1[16]{};
    uint64_t m_subkeys2[16]{};
    uint64_t m_subkeys3[16]{};
    bool m_keySet = false;

    static void generateSubkeys(uint64_t key64, uint64_t subkeys[16]);
    static uint32_t feistel(uint32_t right32, uint64_t subkey48);
    static uint64_t desProcessBlock(uint64_t block64, const uint64_t subkeys[16], bool decrypt);
};

#endif