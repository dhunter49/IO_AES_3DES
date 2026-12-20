#include "gf2_8.h"
#include "aes.h"

#include <iostream>
#include <iomanip>

namespace {
	uint8_t aff(uint8_t a) {
		uint8_t a_inv = GF2_8::inv(a);
		uint16_t b = GF2_8::mult_no_mod(a_inv, 31);
		uint8_t c = GF2_8::mod(b, 257);
		return c ^ 99;
	}

	// temp
	void print_sbox(uint8_t* sbox) {
		for (int i = 0; i < 16; i++) {
			for (int j = 0; j < 16; j++) {
				std::cout << std::setw(2) << std::hex << (int)sbox[i * 16 + j] << " ";
			}
			std::cout << std::endl;
		}
	}

	void print_word(uint8_t* word) {
		for (int i = 0; i < 4; i++) {
			std::cout << std::setw(2) << std::hex << (int)word[i] << " ";
		}
		std::cout << std::endl;
	}

	// shift_row transformation
	void shift_row_left(uint8_t* row, int count) {
		while (count > 0) {
			uint8_t temp = row[0];
			for (int i = 0; i < 3; i++) {
				row[i] = row[i + 1];
			}
			row[3] = temp;
			count--;
		}
	}

	// key_expansion transformations
	void rot_word(uint8_t* word) {
		shift_row_left(word, 1);
	}

	void sub_word(uint8_t* word, uint8_t* sbox) {
		for (int i = 0; i < 4; i++) {
			word[i] = sbox[word[i]];
		}
	}
}

int AesBlockCipher::blockSize() { return 16; }
QString AesBlockCipher::name() const { return "AES"; }

// === init functions ===
void AesBlockCipher::gen_sbox() {
	for (int i = 0; i < 256; i++) {
		m_sbox[i] = (int)aff((uint8_t)i);
	}
}

void AesBlockCipher::gen_mix_col_matrix() {
	uint8_t mix_col_mat[16] =
	{
		2,3,1,1,
		1,2,3,1,
		1,1,2,3,
		3,1,1,2
	};
	std::memcpy(m_mix_col_matrix, mix_col_mat, 16);
}

void AesBlockCipher::gen_rcon() {
	uint8_t power_byte = 0x01;
	for (int i = 0; i < 10; i++) {
		m_rcon[i] = power_byte;
		power_byte = GF2_8::mult(power_byte, 2);
	}

}

void AesBlockCipher::gen_inv_sbox() {
	for (int i = 0; i < 256; i++) {
		m_inv_sbox[m_sbox[i]] = i;
	}
}

void AesBlockCipher::gen_inv_mix_col_matrix() {
	uint8_t inv_mix_col_mat[16] =
	{
		0x0e, 0x0b, 0x0d, 0x09,
		0x09, 0x0e, 0x0b, 0x0d,
		0x0d, 0x09, 0x0e, 0x0b,
		0x0b, 0x0d, 0x09, 0x0e
	};
	std::memcpy(m_inv_mix_col_matrix, inv_mix_col_mat, 16);
}


bool AesBlockCipher::setKey(const QByteArray& key) {
	switch (key.size()) {
	case 16:
		m_Nr = 10;
		m_Nk = 4;
		break;
	case 24:
		m_Nr = 12;
		m_Nk = 6;
		break;
	case 32:
		m_Nr = 14;
		m_Nk = 8;
		break;
	default:
		return false;
	}

	int key_len = key.size();
	std::memset(m_key, 0, sizeof(m_key)); // wyczyszczenie pamięci z poprzedniego klucza
	std::memcpy(m_key, key.constData(), static_cast<size_t>(key_len));

	key_expansion();
	return true;
}

void AesBlockCipher::key_expansion() {
	std::memset(m_expanded_key, 0, sizeof(m_expanded_key));

	// first Nk words of the expanded key are the key itself
	std::memcpy(m_expanded_key, m_key, static_cast<size_t>(m_Nk) * 4);

	int i = 4 * m_Nk;
	int total_bytes = 16 * (m_Nr + 1);
	while (i < total_bytes) {
		uint8_t temp[4]{};
		std::memcpy(temp, &m_expanded_key[i - 4], 4); // temp <- w[i-1]
		//std::cout << "temp: ";
		//print_word(temp);

		int word_index = i / 4;
		if (word_index % m_Nk == 0) {
			rot_word(temp);
			//std::cout << "after rot_word: ";
			//print_word(temp);

			sub_word(temp, m_sbox);
			//std::cout << "after sub_word: ";
			//print_word(temp);

			//std::cout << std::hex << std::setw(2) << "rcon[word_index / Nk]: " << (int)m_rcon[(word_index / m_Nk) - 1] << std::endl;
			temp[0] = temp[0] ^ m_rcon[(word_index / m_Nk) - 1];
			//std::cout << "after xor with rcon: ";
			//print_word(temp);
		}
		else if (m_Nk == 8 && (word_index % 8) == 4) {
			sub_word(temp, m_sbox);
		}

		for (int j = 0; j < 4; j++) {
			temp[j] = temp[j] ^ m_expanded_key[(4 * (word_index - m_Nk)) + j];
		}
		std::memcpy(&m_expanded_key[i], temp, 4);
		i = i + 4;
		//std::cout << "----------------" << std::endl;
	}
}

// == helper functions ===

void AesBlockCipher::print_state(uint8_t* state) {
	for (int row = 0; row < 4; row++) {
		for (int col = 0; col < 4; col++) {
			std::cout << std::setw(3) << std::hex << (int)state[row * 4 + col] << " ";
		}
		std::cout << std::endl;
	}
	std::cout << std::endl;
}

bool AesBlockCipher::states_match(uint8_t* state_a, uint8_t* state_b) {
	for (int i = 0; i < 16; i++) {
		if (state_a[i] != state_b[i]) {
			return false;
		}
	}
	return true;
}

// == AES encryption steps ===

void AesBlockCipher::sub_bytes(uint8_t* state) const {
	for (int i = 0; i < 16; i++) {
		state[i] = m_sbox[state[i]];
	}
}

void AesBlockCipher::shift_rows(uint8_t* state) const {
	shift_row_left(&state[4],  1);
	shift_row_left(&state[8],  2);
	shift_row_left(&state[12], 3);
}

void AesBlockCipher::mix_columns(uint8_t* state) const {
	uint8_t state_after[16]{};
	for (int row = 0; row < 4; row++) {
		for (int col = 0; col < 4; col++) {
			state_after[4 * row + col] =
				GF2_8::mult(m_mix_col_matrix[4 * row + 0], state[4 * 0 + col]) ^
				GF2_8::mult(m_mix_col_matrix[4 * row + 1], state[4 * 1 + col]) ^
				GF2_8::mult(m_mix_col_matrix[4 * row + 2], state[4 * 2 + col]) ^
				GF2_8::mult(m_mix_col_matrix[4 * row + 3], state[4 * 3 + col]);
		}
	}
	for (int i = 0; i < 16; i++) {
		state[i] = state_after[i];
	}
}

void AesBlockCipher::add_round_key(uint8_t* state, const uint8_t* expanded_key_block) const {
	for (int row = 0; row < 4; row++) {
		for (int col = 0; col < 4; col++) {
			state[4 * col + row] = state[4 * col + row] ^ expanded_key_block[4 * row + col];
		}
	}
}

// == AES decryption steps ===

void AesBlockCipher::inv_sub_bytes(uint8_t* state) const {
	for (int i = 0; i < 16; i++) {
		state[i] = m_inv_sbox[state[i]];
	}
}

void AesBlockCipher::inv_shift_rows(uint8_t* state) const {
	shift_row_left(&state[4], 3);
	shift_row_left(&state[8], 2);
	shift_row_left(&state[12], 1);
}

void AesBlockCipher::inv_mix_columns(uint8_t* state) const {
	uint8_t state_after[16]{};
	for (int row = 0; row < 4; row++) {
		for (int col = 0; col < 4; col++) {
			state_after[4 * row + col] =
				GF2_8::mult(m_inv_mix_col_matrix[4 * row + 0], state[4 * 0 + col]) ^
				GF2_8::mult(m_inv_mix_col_matrix[4 * row + 1], state[4 * 1 + col]) ^
				GF2_8::mult(m_inv_mix_col_matrix[4 * row + 2], state[4 * 2 + col]) ^
				GF2_8::mult(m_inv_mix_col_matrix[4 * row + 3], state[4 * 3 + col]);
		}
	}
	for (int i = 0; i < 16; i++) {
		state[i] = state_after[i];
	}
}

// == main encryption / decryption functions ==

void AesBlockCipher::encryptBlock(const uchar* plaintext, uchar* ciphertext) const {
	
	//plaintext -> state
	uint8_t state[16]{};
	for (int row = 0; row < 4; row++) {
		for (int col = 0; col < 4; col++) {
			state[4 * row + col] = plaintext[4 * col + row];
		}
	}
	
	// AES encryption
	add_round_key(state, &m_expanded_key[0]);

	for (int round = 1; round <= m_Nr - 1; round++) {
		sub_bytes(state);
		shift_rows(state);
		mix_columns(state);
		add_round_key(state, &m_expanded_key[16 * round]);
	}

	sub_bytes(state);
	shift_rows(state);
	add_round_key(state, &m_expanded_key[16 * m_Nr]);

	//state -> ciphertext
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            ciphertext[4 * row + col] = state[4 * col + row];
        }
    }
}

void AesBlockCipher::decryptBlock(const uchar* ciphertext, uchar* plaintext) const {
	//ciphertext -> state
	uint8_t state[16]{};
	for (int row = 0; row < 4; row++) {
		for (int col = 0; col < 4; col++) {
			state[4 * row + col] = ciphertext[4 * col + row];
		}
	}

	// AES encryption
	add_round_key(state, &m_expanded_key[16 * m_Nr]);

	for (int round = m_Nr - 1; round >= 1; round--) {
		inv_shift_rows(state);
		inv_sub_bytes(state);
		add_round_key(state, &m_expanded_key[16 * round]);
		inv_mix_columns(state);
	}

	inv_shift_rows(state);
	inv_sub_bytes(state);
	add_round_key(state, &m_expanded_key[0]);

	//state -> plaintext
	for (int row = 0; row < 4; row++) {
		for (int col = 0; col < 4; col++) {
			plaintext[4 * row + col] = state[4 * col + row];
		}
	}
}


