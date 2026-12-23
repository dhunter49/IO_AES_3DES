#ifndef aes_H
#define aes_H

#include <iostream>
#include <QByteArray>
#include "../iblockcipher.h"

class AesBlockCipher : public IBlockCipher {
	friend class AesTest;

private:
	// fixed arrays for certain operations (sub_bytes/mix_columns/key_expansion) 
	uint8_t m_sbox[256]{};
	uint8_t m_mix_col_matrix[16]{};

	uint8_t m_inv_sbox[256]{};
	uint8_t m_inv_mix_col_matrix[16]{};

	uint8_t m_rcon[10]{};

	uint8_t m_key[32]{};
	uint8_t m_expanded_key[240]{};
	int m_Nr;                  // number of rounds in Cipher (128|192|256 -> 10|12|14)
	int m_Nk;                  // number of 32-bit words in the key (128|192|256 -> 4|6|8)

public:
	// Algorithm name such as "AES-128", "3DES"
	QString name() const override;

	// Implied unsigned value
	int blockSize() override;

	// init functions populating the fixed arrays
	void gen_sbox();
	void gen_mix_col_matrix();

	void gen_inv_sbox();
	void gen_inv_mix_col_matrix();

	void gen_rcon();

	AesBlockCipher() {
		gen_sbox();
		gen_mix_col_matrix();

		gen_inv_sbox();
		gen_inv_mix_col_matrix();

		gen_rcon();
	}

	// key handling functions 
	bool setKey(const QByteArray& key) override;
	void key_expansion();

	// helper functions for testing
	static void print_state(uint8_t* state);
	static bool states_match(uint8_t* state_a, uint8_t* state_b); 

	// == AES encryption steps ==
	void sub_bytes(uint8_t* state) const;
	void shift_rows(uint8_t* state) const;
	void mix_columns(uint8_t* state) const;
	void add_round_key(uint8_t* state, const uint8_t* expanded_key_block) const;

	// == AES decryption steps ==
	void inv_sub_bytes(uint8_t* state) const;
	void inv_shift_rows(uint8_t* state) const;
	void inv_mix_columns(uint8_t* state) const;

	// == main encryption / decryption functions ==
	void encryptBlock(const uchar* plaintext, uchar* ciphertext) const override;
	void decryptBlock(const uchar* ciphertext, uchar* plaintext) const override;
};
#endif