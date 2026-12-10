#include "mode.h"

std::optional<Mode> modeFromString(const QString &s)
{
    const QString v = s.trimmed().toLower();

    if (v == "ecb")
        return Mode::ECB;
    if (v == "ctr")
        return Mode::CTR;
    if (v == "cbc")
        return Mode::CBC;

    return std::nullopt;
}

QString modeToString(Mode a)
{
    switch (a) {
    case Mode::ECB:
        return "ecb";
    case Mode::CTR:
        return "ctr";
    case Mode::CBC:
        return "cbc";
    }
    return {};
}