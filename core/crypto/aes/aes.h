#ifndef aes_H
#define aes_H

#include <iostream>
#include <QByteArray>

class AES {
public: // set to private after testing
	uint8_t m_sbox[256]{};
	uint8_t m_rcon[10]{};
	uint8_t m_mix_col_matrix[16]{};

	uint8_t m_key[32]{};
	uint8_t m_expanded_key[240]{};
	int m_Nr;                  // number of rounds in Cipher (128|192|256 -> 10|12|14)
	int m_Nk;                  // number of 32-bit words in the key (128|192|256 -> 4|6|8)

public:
	//init functions
	void sbox_gen();
	void rcon_gen();
	void mix_col_matrix_gen();

	bool setKey(const QByteArray& key); // add override
	void key_expansion();

	AES() {
		sbox_gen();
		rcon_gen();
		mix_col_matrix_gen();
	}

	// helper functions
	static void print_state(uint8_t* state);

	// == AES encryption steps ==
	void sub_bytes(uint8_t* state);
	void shift_rows(uint8_t* state);
	void mix_columns(uint8_t* state);
	void add_round_key(uint8_t* state, uint8_t* expanded_key_block);

	// == main encryption / decryption functions ==
	void cipher(uint8_t* state);
};
#endif