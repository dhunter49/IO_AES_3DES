#ifndef COMMANDS_H
#define COMMANDS_H

#include <QString>
#include <QList>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <functional>

struct CommandSpec {
    QString name;
    QString description;
    QList<QCommandLineOption> options;
    std::function<int(QCommandLineParser &)> handler;
};

QList<CommandSpec> &commands();

#endif // COMMANDS_H
