#ifndef MODECIPHER_H
#define MODECIPHER_H

#include "mode.h"
#include "iblockcipher.h"
#include <QByteArray>
#include <memory>
#include <optional>

// Stream encryption and decryption.
// Call order: setKey -> begin -> update (multiple times) -> finish
class ModeCipher
{
public:
    explicit ModeCipher(std::unique_ptr<IBlockCipher> block);

    // Returns false if the key length is wrong.
    bool setKey(const QByteArray &key);
    int blockSize() const;

    // ECB: iv is ignored. CBC/CTR: iv.size() must equal blockSize().
    bool begin(Mode mode, bool encrypt, const QByteArray &iv = {});

    // Returns data ready for writing. Output size may differ from input size.
    QByteArray update(const QByteArray &chunk);

    // Returns nullopt on error (bad padding, truncated data, begin() not called).
    std::optional<QByteArray> finish();

private:
    // ECB/CBC: data.size() must be a multiple of the block size.
    QByteArray processBlocks(const QByteArray &data);
    // CTR: accepts data of any size.
    QByteArray processCtr(const QByteArray &data);
    bool usesPadding() const { return m_mode != Mode::CTR; }

    std::unique_ptr<IBlockCipher> m_block;
    Mode m_mode = Mode::ECB;
    bool m_encrypt = true;
    bool m_started = false;
    // ECB/CBC: incomplete block (or the last full block when decrypting).
    QByteArray m_buffer;
    // CBC: previous ciphertext block (equals the IV at the start).
    QByteArray m_previousCiphertextBlock;
    // CTR: current counter value.
    QByteArray m_counter;
    // CTR: current keystream block.
    QByteArray m_keystream;
    // CTR: number of keystream bytes already consumed.
    int m_keystreamPosition = 0;
};

#endif // MODECIPHER_H