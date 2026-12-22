#include <QCoreApplication>
#include <QCommandLineParser>
#include <QTextStream>
#include <iostream>

#include "commands.h"
#include "errors.h"

namespace {

void printGlobalHelp(const QString &appName)
{
    QTextStream err(stderr);
    err << "Użycie: " << appName << " <komenda> [opcje]\n\nKomendy:\n";
    for (const CommandSpec &spec : commands())
        err << "  " << spec.name.leftJustified(10) << spec.description << "\n";
    err << "\nUżyj: " << appName << " <komenda> --help\n";
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName("cli");
    QCoreApplication::setApplicationVersion("0.1");

    const QStringList args = app.arguments();
    if (args.size() < 2 || args.at(1) == "--help" || args.at(1) == "-h") {
        printGlobalHelp(args.value(0));
        return args.size() < 2 ? static_cast<int>(ExitCode::Usage) : static_cast<int>(ExitCode::Ok);
    }

    const QString cmdName = args.at(1);
    const CommandSpec *found = nullptr;
    for (const CommandSpec &spec : commands()) {
        if (spec.name == cmdName) { found = &spec; break; }
    }
    if (!found) {
        QTextStream(stderr) << "Nieznana komenda: " << cmdName << "\n";
        printGlobalHelp(args.value(0));
        return static_cast<int>(ExitCode::Usage);
    }

    QCommandLineParser parser;
    parser.setApplicationDescription(found->description);
    parser.addHelpOption();
    for (const QCommandLineOption &opt : found->options)
        parser.addOption(opt);

    // Parsing arguments so removal of command name is required.
    QStringList parseArgs = args;
    parseArgs.removeAt(1);

    if (!parser.parse(parseArgs)) {
        QTextStream(stderr) << "Błąd: " << parser.errorText() << "\n";
        return static_cast<int>(ExitCode::Usage);
    }
    if (parser.isSet("help")) {
        parser.showHelp(0);
    }

    try {
        return found->handler(parser);
    } catch (const AppError &e) {
        QTextStream(stderr) << "Błąd: " << e.what() << "\n";
        return static_cast<int>(e.code());
    } catch (const std::exception &e) {
        QTextStream(stderr) << "Błąd wewnętrzny: " << e.what() << "\n";
        return static_cast<int>(ExitCode::Unexpected);
    }
}