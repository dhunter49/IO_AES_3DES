#ifndef ARGUMENTPARSERSANDVALIDATORS_H
#define ARGUMENTPARSERSANDVALIDATORS_H

#include <QCommandLineParser>
#include <QString>
#include <QStringList>
#include "algorithm.h"
#include "mode.h"

// Parsed arguments structures
struct CryptoArguments {
    std::optional<Algorithm> algorithm;
    std::optional<Mode> mode;
    QString implementation;
    QString keyPath;
    QString keyHex;
    int keySize = 128;
    QString input;
    QString output;
    bool force = false;
    bool raw = false;
    QString iv;
};

struct KeygenArguments {
    Algorithm algorithm;
    int keySize = 128;
    QString output;
    bool force = false;
};

struct BenchArguments {
    QStringList algorithms;
    QStringList implementations;
    QStringList modes;
    QStringList sizes;
    int iterations = 100;
    int warmup = 5;
    QString operation;
    QString format;
    QString output;
};

CryptoArguments parseAndValidateCryptoArguments(const QCommandLineParser &parser, bool isEncrypt);
KeygenArguments parseAndValidateKeygenArguments(const QCommandLineParser &parser);
BenchArguments parseAndValidateBenchmarkArguments(const QCommandLineParser &parser);

#endif // ARGUMENTPARSERSANDVALIDATORS_H
