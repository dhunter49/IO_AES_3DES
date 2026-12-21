#ifndef gf2_8_H
#define gf2_8_H

#include <iostream>

const uint16_t IRRPOLY_GF_2_8 = 0b100011011; // x^8 + x^4 + x^3 + x + 1 = 283(base 10) = 100011011

class GF2_8 {
public:
	// returns the most significant bit of a number in base 2
	static uint16_t msb_uint16(uint16_t n);

	static uint8_t add(uint8_t a, uint8_t b);

	static uint16_t mult_no_mod(uint8_t a, uint8_t b);
	static uint8_t mod(uint16_t a, uint16_t poly);
	static uint8_t mult(uint8_t a, uint8_t b);

	static uint8_t pow(uint8_t a, uint8_t n);
	static uint8_t inv(uint8_t a);
};

#endif