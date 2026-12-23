#include "algorithm.h"

std::optional<Algorithm> algorithmFromString(const QString &s)
{
    const QString v = s.trimmed().toLower();

    if (v == "aes")
        return Algorithm::Aes;
    if (v == "aes128" || v == "aes-128")
        return Algorithm::Aes128;
    if (v == "aes192" || v == "aes-192")
        return Algorithm::Aes192;
    if (v == "aes256" || v == "aes-256")
        return Algorithm::Aes256;
    if (v == "3des" || v == "tripledes" || v == "des3")
        return Algorithm::TripleDes;

    return std::nullopt;
}

QString algorithmToString(Algorithm a)
{
    switch (a) {
    case Algorithm::Aes:
        return "aes";
    case Algorithm::Aes128:
        return "aes128";
    case Algorithm::Aes192:
        return "aes192";
    case Algorithm::Aes256:
        return "aes256";
    case Algorithm::TripleDes:
        return "3des";
    }
    return {};
}