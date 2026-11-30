#include "cli.h"

#include <QCoreApplication>
#include <QRegularExpression>

namespace cli {

namespace {

QCommandLineOption seedOption()
{
    return QCommandLineOption(
        {QStringLiteral("s"), QStringLiteral("seed")},
        QCoreApplication::translate("cli", "Seed of the random scene, a whole number from 0 to "
                                           "4294967295 (default: 0)."),
        QCoreApplication::translate("cli", "seed"), QStringLiteral("0"));
}

} // namespace

void setup(QCommandLineParser &parser)
{
    parser.setApplicationDescription(
        QCoreApplication::translate("cli", "Moving Voronoi diagram and Delaunay triangulation."));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOption(seedOption());
}

bool readOptions(const QCommandLineParser &parser, Options *options, QString *error)
{
    const QString text = parser.value(QStringLiteral("seed")).trimmed();
    bool ok = false;
    // toUInt alone would also accept a leading plus sign and other spellings.
    static const QRegularExpression digits(QStringLiteral("^[0-9]+$"));
    const uint value = digits.match(text).hasMatch() ? text.toUInt(&ok, 10) : 0u;
    if (!ok) {
        if (error)
            *error = QCoreApplication::translate(
                         "cli", "Invalid seed \"%1\": expected a whole number from 0 to 4294967295.")
                         .arg(text);
        return false;
    }
    options->seed = static_cast<std::uint32_t>(value);
    return true;
}

} // namespace cli
