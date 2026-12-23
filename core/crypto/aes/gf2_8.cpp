#include "gf2_8.h"

uint16_t GF2_8::msb_uint16(uint16_t n) {
	n |= n >> 1;
	n |= n >> 2;
	n |= n >> 4;
	n |= n >> 8;
	n += 1;
	return (n >> 1);
}

uint8_t GF2_8::add(uint8_t a, uint8_t b) {
	return a ^ b;
}

// multiplication without dividing modulo poly 
uint16_t GF2_8::mult_no_mod(uint8_t a, uint8_t b) {
	uint16_t ab = 0;
	uint16_t a_uint16 = (uint16_t)a;
	uint16_t b_uint16 = (uint16_t)b;

	while (b_uint16 > 0) {
		if (b_uint16 % 2 == 1) {
			ab = ab ^ a_uint16;
		}
		b_uint16 = b_uint16 >> 1;
		a_uint16 = a_uint16 << 1;
	}

	return ab;
}

// division modulo irrpoly a % poly
uint8_t GF2_8::mod(uint16_t a, uint16_t poly) {
	uint16_t irrpoly_shift = 0;
	while (msb_uint16(a) >= msb_uint16(poly)) {
		irrpoly_shift = poly;
		while (msb_uint16(a) != msb_uint16(irrpoly_shift)) {
			irrpoly_shift = irrpoly_shift << 1;
		}
		a = a ^ irrpoly_shift;
	}
	return uint8_t(a);
}

// a * b w GF(2^8) => (a * b) % irrpoly
uint8_t GF2_8::mult(uint8_t a, uint8_t b) {
	uint16_t ab = GF2_8::mult_no_mod(a, b);
	ab = GF2_8::mod(ab, IRRPOLY_GF_2_8);
	return ab;
}

uint8_t GF2_8::pow(uint8_t a, uint8_t n) {
	// a^0 = 1
	if (n == 0) {
		return 1;
	}
	// a^n = (a^2)^n/2
	else if (n % 2 == 0) {
		return pow(mult(a, a), n >> 1);
	}
	// a^n = a * (a^2)^[(n-1)/2]
	else if (n % 2 == 1) {
		return mult(a,
			pow(mult(a, a), (add(n, 1) >> 1)));
	}
}

// a^254 = a^(-1) in GF(2^8)
uint8_t GF2_8::inv(uint8_t a) {
	return pow(a, 254);
}
