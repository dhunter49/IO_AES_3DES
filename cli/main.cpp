#include <QCoreApplication>
#include "aes/gf2_8.h"
#include "aes/aes.h"

#include <iostream>
#include <iomanip>

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);

    // Set up code that uses the Qt event loop here.
    // Call QCoreApplication::quit() or QCoreApplication::exit() to quit the application.
    // A not very useful example would be including
    // #include <QTimer>s
    // near the top of the file and calling
    // QTimer::singleShot(5000, &a, &QCoreApplication::quit);
    // which quits the application after 5 seconds.

    // If you do not need a running Qt event loop, remove the call
    // to QCoreApplication::exec() or use the Non-Qt Plain C++ Application template.

    //return QCoreApplication::exec();
     
    // ===============
    //uint8_t test_state[16] = {
    //    0x63, 0x09, 0xcd, 0xba,
    //    0x53, 0x60, 0x70, 0xca,
    //    0xe0, 0xe1, 0xb7, 0xd0,
    //    0x8c, 0x04, 0x51, 0xe7
    //};
    //uint8_t* sbox = AES_init::sbox_gen();
    //uint8_t* mix_col_mat = AES_init::mix_col_matrix_gen();
    //uint8_t* rcon = AES_init::rcon_gen();

    AES aes;

    QByteArray key = QByteArray::fromHex("60 3d eb 10 15 ca 71 be 2b 73 ae f0 85 7d 77 81 1f 35 2c 07 3b 61 08 d7 2d 98 10 a3 09 14 df f4");
    aes.setKey(key);

    for (int word = 0; word < 60; word++) {
        for (int i = 0; i < 4; i++) {
            std::cout << std::hex << std::setw(2) << (int)aes.m_expanded_key[word * 4 + i] << " ";
        }
        std::cout << std::endl;
    }

    //AES::print_state(test_state);
    //AES::mix_columns(test_state, mix_col_mat);
    //AES::print_state(test_state);
   
}
