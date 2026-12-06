#include "aes.h"

AES::sub_bytes(uint8_t* state) {
	for (int i = 0; i < 16; i++) {
		state[i] = sbox[state[i]];
	}
}