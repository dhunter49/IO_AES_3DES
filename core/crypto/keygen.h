#ifndef KEYGEN_H
#define KEYGEN_H

#include "algorithm.h"

class Keygen
{
public:
    Keygen();

    static QByteArray generateKey(Algorithm algo, int aesBits);
    static void setDesParity(QByteArray &key);
};

#endif // KEYGEN_H
