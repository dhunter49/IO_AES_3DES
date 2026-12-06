#include "GF2_8.h"
#include "aes_init.h"

#include <iomanip>

// local namespace for preventing global symbol space leakage
namespace {
    // affinite transformation used for sbox generation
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
}

uint8_t* AES_init::sbox_gen() {
    static uint8_t sbox[256]{};
    for (int i = 0; i < 256; i++) {
        sbox[i] = (int)aff((uint8_t)i);
    }
    return sbox;
}