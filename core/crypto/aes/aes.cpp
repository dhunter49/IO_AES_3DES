#include "gf2_8.h"
#include "aes.h"

#include <iostream>
#include <iomanip>
// #include <QByteArray>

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

// === init functions ===
void AES::gen_sbox() {
	for (int i = 0; i < 256; i++) {
		m_sbox[i] = (int)aff((uint8_t)i);
	}
}

void AES::gen_mix_col_matrix() {
	uint8_t mix_col_mat[16] =
	{
		2,3,1,1,
		1,2,3,1,
		1,1,2,3,
		3,1,1,2
	};
	std::memcpy(m_mix_col_matrix, mix_col_mat, 16);
}

void AES::gen_rcon() {
	uint8_t power_byte = 0x01;
	for (int i = 0; i < 10; i++) {
		m_rcon[i] = power_byte;
		power_byte = GF2_8::mult(power_byte, 2);
	}

}

void AES::gen_inv_sbox() {
	for (int i = 0; i < 256; i++) {
		m_inv_sbox[m_sbox[i]] = i;
	}
}

void AES::gen_inv_mix_col_matrix() {
	uint8_t inv_mix_col_mat[16] =
	{
		0x0e, 0x0b, 0x0d, 0x09,
		0x09, 0x0e, 0x0b, 0x0d,
		0x0d, 0x09, 0x0e, 0x0b,
		0x0b, 0x0d, 0x09, 0x0e
	};
	std::memcpy(m_inv_mix_col_matrix, inv_mix_col_mat, 16);
}


bool AES::setKey(const QByteArray& key) {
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

void AES::key_expansion() {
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

void AES::print_state(uint8_t* state) {
	for (int row = 0; row < 4; row++) {
		for (int col = 0; col < 4; col++) {
			std::cout << std::setw(3) << std::hex << (int)state[row * 4 + col] << " ";
		}
		std::cout << std::endl;
	}
	std::cout << std::endl;
}

// == AES encryption steps ===

void AES::sub_bytes(uint8_t* state) {
	for (int i = 0; i < 16; i++) {
		state[i] = m_sbox[state[i]];
	}
}

void AES::shift_rows(uint8_t* state) {
	shift_row_left(&state[4],  1);
	shift_row_left(&state[8],  2);
	shift_row_left(&state[12], 3);
}

void AES::mix_columns(uint8_t* state) {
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

void AES::add_round_key(uint8_t* state, uint8_t* expanded_key_block) {
	for (int row = 0; row < 4; row++) {
		for (int col = 0; col < 4; col++) {
			state[4 * col + row] = state[4 * col + row] ^ expanded_key_block[4 * row + col];
		}
	}
}

// == AES decryption steps ===

void AES::inv_sub_bytes(uint8_t* state) {
	for (int i = 0; i < 16; i++) {
		state[i] = m_inv_sbox[state[i]];
	}
}

void AES::inv_shift_rows(uint8_t* state) {
	shift_row_left(&state[4], 3);
	shift_row_left(&state[8], 2);
	shift_row_left(&state[12], 1);
}

void AES::inv_mix_columns(uint8_t* state) {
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

void AES::cipher(uint8_t* plaintext, uint8_t* ciphertext) { 
	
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

void AES::inv_cipher(uint8_t* ciphertext, uint8_t* plaintext) {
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


