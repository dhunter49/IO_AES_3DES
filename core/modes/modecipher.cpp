#include "modecipher.h"
#include <stdexcept>

ModeCipher::ModeCipher(std::unique_ptr<IBlockCipher> block)
    : m_block(std::move(block)) {}

bool ModeCipher::setKey(const QByteArray &key) {
    return m_block && m_block->setKey(key);
}

int ModeCipher::blockSize() const {
    return m_block ? m_block->blockSize() : 0;
}

bool ModeCipher::begin(Mode mode, bool encrypt, const QByteArray &iv) {
    m_started = false;
    m_buffer.clear();

    const int blockSizeBytes = blockSize();
    if (blockSizeBytes <= 0)
        return false;

    if (mode != Mode::ECB && iv.size() != blockSizeBytes) {
        throw std::invalid_argument("IV size must be equal to the block size");
    }

    m_mode = mode;
    m_encrypt = encrypt;
    m_previousCiphertextBlock = iv;
    m_counter = iv;
    m_keystream = QByteArray(blockSizeBytes, 0);
    // Forces generation of the first keystream block.
    m_keystreamPosition = blockSizeBytes;
    m_started = true;
    return true;
}

QByteArray ModeCipher::processBlocks(const QByteArray &data) {
    const int blockSizeBytes = blockSize();
    QByteArray output(data.size(), Qt::Uninitialized);
    const uchar *inputBytes = reinterpret_cast<const uchar *>(data.constData());
    uchar *outputBytes = reinterpret_cast<uchar *>(output.data());

    for (int offset = 0; offset < data.size(); offset += blockSizeBytes) {
        switch (m_mode) {
        case Mode::ECB:
            if (m_encrypt)
                m_block->encryptBlock(inputBytes + offset, outputBytes + offset);
            else
                m_block->decryptBlock(inputBytes + offset, outputBytes + offset);
            break;

        case Mode::CBC:
            if (m_encrypt) {
                // XOR plaintext with the previous ciphertext block, then encrypt.
                QByteArray xoredBlock(blockSizeBytes, 0);
                for (int byteIndex = 0; byteIndex < blockSizeBytes; ++byteIndex) {
                    xoredBlock[byteIndex] = char(inputBytes[offset + byteIndex]
                                                 ^ uchar(m_previousCiphertextBlock[byteIndex]));
                }
                m_block->encryptBlock(reinterpret_cast<const uchar *>(xoredBlock.constData()),
                                      outputBytes + offset);
                m_previousCiphertextBlock = QByteArray(
                    reinterpret_cast<const char *>(outputBytes + offset), blockSizeBytes);
            } else {
                // Decrypt, then XOR with the previous ciphertext block.
                const QByteArray currentCiphertextBlock(
                    reinterpret_cast<const char *>(inputBytes + offset), blockSizeBytes);
                m_block->decryptBlock(inputBytes + offset, outputBytes + offset);
                for (int byteIndex = 0; byteIndex < blockSizeBytes; ++byteIndex)
                    outputBytes[offset + byteIndex] ^= uchar(m_previousCiphertextBlock[byteIndex]);
                m_previousCiphertextBlock = currentCiphertextBlock;
            }
            break;

        case Mode::CTR:
            // Handled in processCounter().
            break;
        }
    }
    return output;
}

QByteArray ModeCipher::processCtr(const QByteArray &data) {
    const int blockSizeBytes = blockSize();
    QByteArray output = data;
    uchar *outputBytes = reinterpret_cast<uchar *>(output.data());

    for (int byteIndex = 0; byteIndex < output.size(); ++byteIndex) {
        if (m_keystreamPosition == blockSizeBytes) {
            m_block->encryptBlock(reinterpret_cast<const uchar *>(m_counter.constData()),
                                  reinterpret_cast<uchar *>(m_keystream.data()));
            // Increment the counter as a big-endian integer.
            uchar *counterBytes = reinterpret_cast<uchar *>(m_counter.data());
            for (int counterIndex = blockSizeBytes - 1; counterIndex >= 0; --counterIndex) {
                if (++counterBytes[counterIndex] != 0)
                    break;
            }
            m_keystreamPosition = 0;
        }
        outputBytes[byteIndex] ^= uchar(m_keystream[m_keystreamPosition++]);
    }
    return output;
}

QByteArray ModeCipher::update(const QByteArray &chunk) {
    if (!m_started)
        return {};

    if (m_mode == Mode::CTR)
        return processCtr(chunk);

    const int blockSizeBytes = blockSize();
    if(blockSizeBytes <= 0) return {};

    m_buffer.append(chunk);

    int processableSize = (m_buffer.size() / blockSizeBytes) * blockSizeBytes;

    // When decrypting, the last full block may contain padding,
    // so it is held back until finish().
    if (!m_encrypt && processableSize == m_buffer.size() && processableSize > 0)
        processableSize -= blockSizeBytes;

    if (processableSize <= 0)
        return {};

    QByteArray output = processBlocks(m_buffer.left(processableSize));
    m_buffer.remove(0, processableSize);
    return output;
}

std::optional<QByteArray> ModeCipher::finish() {
    if (!m_started)
        return std::nullopt;
    m_started = false;

    // CTR does not use padding.
    if (!usesPadding())
        return QByteArray();

    const int blockSizeBytes = blockSize();

    if (m_encrypt) {
        // PKCS#7: always append between 1 and blockSizeBytes bytes.
        const int paddingLength = blockSizeBytes - m_buffer.size();
        QByteArray lastBlock = m_buffer;
        lastBlock.append(QByteArray(paddingLength, char(paddingLength)));
        m_buffer.clear();
        return processBlocks(lastBlock);
    }

    // Decryption: exactly one full block must remain in the buffer.
    if (m_buffer.size() != blockSizeBytes) {
        m_buffer.clear();
        // Truncated or corrupted input.
        return std::nullopt;
    }

    QByteArray lastBlock = processBlocks(m_buffer);
    m_buffer.clear();

    const int paddingLength = uchar(lastBlock.at(blockSizeBytes - 1));
    // Wrong key or corrupted data.
    if (paddingLength < 1 || paddingLength > blockSizeBytes)
        return std::nullopt;
    for (int byteIndex = blockSizeBytes - paddingLength; byteIndex < blockSizeBytes; ++byteIndex) {
        if (uchar(lastBlock.at(byteIndex)) != paddingLength)
            return std::nullopt;
    }

    lastBlock.chop(paddingLength);
    return lastBlock;
}