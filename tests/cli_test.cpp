// Command-line options and instance slots. Needs only Qt Core and Qt Test.

#include "cli.h"
#include "instanceslot.h"

#include <QCommandLineParser>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

namespace {

struct Parsed
{
    bool parsed = false;
    bool valid = false;
    cli::Options options;
    QString error;
    QString parserError;
};

Parsed parse(const QStringList &arguments)
{
    Parsed result;
    QCommandLineParser parser;
    cli::setup(parser);
    result.parsed = parser.parse(QStringList{QStringLiteral("VoronoyDiagram")} + arguments);
    result.parserError = parser.errorText();
    if (result.parsed)
        result.valid = cli::readOptions(parser, &result.options, &result.error);
    return result;
}

} // namespace

class CliTest : public QObject
{
    Q_OBJECT

private slots:
    void defaultSeedIsZero();
    void seedLongAndShortForms_data();
    void seedLongAndShortForms();
    void invalidSeedIsRejected_data();
    void invalidSeedIsRejected();
    void helpAndVersionAreKnown();
    void unknownOptionIsAParserError();

    void slotsAreDistinctAndReused();
    void slotsFallBackWhenAllAreHeld();
    void slotsFallBackInUnwritableDirectory();
};

void CliTest::defaultSeedIsZero()
{
    const Parsed p = parse({});
    QVERIFY(p.parsed);
    QVERIFY(p.valid);
    QCOMPARE(p.options.seed, 0u);
}

void CliTest::seedLongAndShortForms_data()
{
    QTest::addColumn<QStringList>("arguments");
    QTest::addColumn<quint32>("seed");
    QTest::newRow("--seed 7") << QStringList{"--seed", "7"} << 7u;
    QTest::newRow("--seed=42") << QStringList{"--seed=42"} << 42u;
    QTest::newRow("-s 5") << QStringList{"-s", "5"} << 5u;
    QTest::newRow("-s5") << QStringList{"-s5"} << 5u;
    QTest::newRow("zero") << QStringList{"--seed", "0"} << 0u;
    QTest::newRow("leading zeros") << QStringList{"--seed", "007"} << 7u;
    QTest::newRow("largest") << QStringList{"--seed", "4294967295"} << 4294967295u;
    QTest::newRow("last one wins") << QStringList{"--seed", "1", "--seed", "2"} << 2u;
}

void CliTest::seedLongAndShortForms()
{
    QFETCH(QStringList, arguments);
    QFETCH(quint32, seed);
    const Parsed p = parse(arguments);
    QVERIFY2(p.parsed, qPrintable(p.parserError));
    QVERIFY2(p.valid, qPrintable(p.error));
    QCOMPARE(quint32(p.options.seed), seed);
}

void CliTest::invalidSeedIsRejected_data()
{
    QTest::addColumn<QString>("value");
    QTest::newRow("text") << "abc";
    QTest::newRow("empty") << "";
    QTest::newRow("fraction") << "1.5";
    QTest::newRow("too large") << "4294967296";
    QTest::newRow("much too large") << "99999999999999999999";
    QTest::newRow("plus sign") << "+3";
    QTest::newRow("hex") << "0x10";
    QTest::newRow("trailing text") << "12abc";
}

void CliTest::invalidSeedIsRejected()
{
    QFETCH(QString, value);
    const Parsed p = parse({QStringLiteral("--seed=") + value});
    QVERIFY(p.parsed);
    QVERIFY(!p.valid);
    QVERIFY2(p.error.contains(QStringLiteral("seed")), qPrintable(p.error));
}

void CliTest::helpAndVersionAreKnown()
{
    QCommandLineParser parser;
    cli::setup(parser);
    QVERIFY(parser.parse({QStringLiteral("VoronoyDiagram"), QStringLiteral("--help")}));
    QVERIFY(parser.isSet(QStringLiteral("help")));

    QCommandLineParser versionParser;
    cli::setup(versionParser);
    QVERIFY(versionParser.parse({QStringLiteral("VoronoyDiagram"), QStringLiteral("--version")}));
    QVERIFY(versionParser.isSet(QStringLiteral("version")));

    const QString help = parser.helpText();
    QVERIFY(help.contains(QStringLiteral("--seed")));
    QVERIFY(help.contains(QStringLiteral("--version")));
}

void CliTest::unknownOptionIsAParserError()
{
    const Parsed p = parse({QStringLiteral("--bogus")});
    QVERIFY(!p.parsed);
    QVERIFY(!p.parserError.isEmpty());
}

void CliTest::slotsAreDistinctAndReused()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    auto first = std::make_unique<InstanceSlot>(dir.path());
    auto second = std::make_unique<InstanceSlot>(dir.path());
    auto third = std::make_unique<InstanceSlot>(dir.path());
    QVERIFY(first->isLocked() && second->isLocked() && third->isLocked());
    QCOMPARE(first->index(), 0);
    QCOMPARE(second->index(), 1);
    QCOMPARE(third->index(), 2);

    // A freed slot is the next one handed out.
    second.reset();
    InstanceSlot again(dir.path());
    QCOMPARE(again.index(), 1);
    InstanceSlot fourth(dir.path());
    QCOMPARE(fourth.index(), 3);

    // Other directories and prefixes have their own numbering.
    QTemporaryDir other;
    QCOMPARE(InstanceSlot(other.path()).index(), 0);
    QCOMPARE(InstanceSlot(dir.path(), QStringLiteral("another")).index(), 0);
}

void CliTest::slotsFallBackWhenAllAreHeld()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    InstanceSlot a(dir.path(), QStringLiteral("t"), 2);
    InstanceSlot b(dir.path(), QStringLiteral("t"), 2);
    InstanceSlot c(dir.path(), QStringLiteral("t"), 2);
    QVERIFY(a.isLocked() && b.isLocked());
    QVERIFY(!c.isLocked());
    QVERIFY(c.index() >= 0 && c.index() < 2);
}

void CliTest::slotsFallBackInUnwritableDirectory()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const InstanceSlot slot(dir.filePath(QStringLiteral("does/not/exist")), QStringLiteral("t"), 4);
    QVERIFY(!slot.isLocked());
    QVERIFY(slot.index() >= 0 && slot.index() < 4);
}

QTEST_MAIN(CliTest)
#include "cli_test.moc"
