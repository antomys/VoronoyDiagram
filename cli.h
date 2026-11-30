#ifndef CLI_H
#define CLI_H

#include <QCommandLineParser>
#include <QString>

#include <cstdint>

namespace cli {

struct Options
{
    std::uint32_t seed = 0;
};

// Adds --help, --version and --seed to the parser.
void setup(QCommandLineParser &parser);

// Reads the values of a parser that has parsed its arguments. Returns false and sets *error if the
// seed is not a whole number from 0 to 4294967295.
bool readOptions(const QCommandLineParser &parser, Options *options, QString *error);

} // namespace cli

#endif // CLI_H
