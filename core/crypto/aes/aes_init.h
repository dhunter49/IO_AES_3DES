#ifndef aes_init
#define aes_init

#include <iostream>

class AES_init {
public:
	static uint8_t* sbox_gen();
	static uint8_t** rcon_gen();

	// todo: keyexpansion(), sub_bytes(), rot_word()
};

#endif