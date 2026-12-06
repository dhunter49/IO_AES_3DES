#ifndef aes_H
#define aes_H

#include <iostream>

static class AES {
private:
	uint8_t* sbox;
	// todo: rcon, keyexpansion

public:
	// todo: add function args and return types

	// AES steps:
	static void sub_bytes(uint8_t* state);
	static void shift_rows(uint8_t* state);
	static void mix_columns(uint8_t* state);
	static void add_round_key(uint8_t* state);

	// main encryption loop for a single block: to be integrated with the crypto.h file
	static void cipher(uint8_t* state);
};
#endif