// Digital point converter (src/core/bitbyte.h): vectors 6.2 and 6.3 of AUDITORIA_SOSTAT.md (the same list as the Rust
// bitbyte.rs and the Web tests/sostat.mjs), the input grammar and the texts of the tab.
#include "app.h"
#include "bitbyte.h"

#include <QDirIterator>
#include <QFile>
#include <QRegularExpression>
#include <QTest>

using namespace bitbyte;
using namespace Qt::StringLiterals;

namespace {

constexpr qint64 error = -1;

std::optional<qint64> expected(qint64 value)
{
    return value >= 0 ? std::optional(value) : std::nullopt;
}

/// String literals of a C++ source (char literals and comments skipped, so their quotes do not count).
QStringList literals(const QString& source)
{
    static const QRegularExpression token(QStringLiteral("'(?:[^'\\\\\\n]|\\\\.)*'|//[^\\n]*|/\\*.*?\\*/|\"((?:[^\"\\\\\\n]|\\\\.)*)\""),
                                          QRegularExpression::DotMatchesEverythingOption);
    QStringList out;
    for (const auto& match : token.globalMatch(source)) {
        if (match.capturedStart(1) >= 0) {
            out.append(match.captured(1));
        }
    }
    return out;
}

} // namespace

class BitbyteTests : public QObject {
    Q_OBJECT

private slots:
    // Cases the audit vectors and the grammar below do not hold.
    void trimmedInputsAndJavaCollision()
    {
        QCOMPARE(pntnoFromBitbyte(u" 15100 "), 2248);
        QCOMPARE(bitbyteFromPntno(u"\t2248\n"), 15100);
        // Intentional, as in Java: two BITBYTE give the same PNTNO.
        QCOMPARE(pntnoFromBitbyte(u"100"), 100);
        QCOMPARE(pntnoFromBitbyte(u"10050"), 100);
        QCOMPARE(bitbyteFromPntno(u"100"), 10050);
        for (const char16_t* text : {u"1.5", u" 99999 ", u"99999999999999999999999"}) {
            QVERIFY(!pntnoFromBitbyte(text));
        }
        QVERIFY(!bitbyteFromPntno(u"-5"));
        // Pseudo point range: 0 is a result, not an error.
        QCOMPARE(bitbyteFromPntno(u"7001"), 0);
    }

    void inputGrammar()
    {
        const std::pair<const char16_t*, int> valid[] = {{u" 7 ", 7}, {u"\t+5 ", 5}, {u"-0", 0},
                                                         {u"　 9 　", 9}, {u" 8 ", 8}};
        for (const auto& [text, v] : valid) {
            QCOMPARE(parseInput(text), v);
        }
        for (const char16_t* text : {u"１２", u"٣", u"३", u"1 2", u"1_0", u"1_000", u"_12", u"12_",
                                     u"++1", u"+-1", u"--1", u"1z", u"", u" ", u"+", u"​7"}) {
            QVERIFY2(!parseInput(text) && !pntnoFromBitbyte(text) && !bitbyteFromPntno(text),
                     qPrintable(QString::fromUtf16(text)));
        }
    }

    // AUDITORIA_SOSTAT.md 6.2 (BITBYT -> PNTNO), every row.
    void sostatVectorsBitbyteToPntno()
    {
        const std::pair<const char16_t*, qint64> vectors[] = {
            {u"10000", 0},     {u"10001", 2},     {u"10590", 1180},  {u"11023", 2046},  {u"11024", error},
            {u"15000", 2048},  {u"15134", 2316},  {u"16023", 4094},  {u"16024", error}, {u"20000", 4096},
            {u"20007", 4103},  {u"20008", 4112},  {u"20064", 4224},  {u"20255", 4599},  {u"20256", error},
            {u"25000", 4608},  {u"25007", 4615},  {u"25008", 4624},  {u"25063", 4727},  {u"25064", 4736},
            {u"25133", 4869},  {u"25143", 4887},  {u"25255", 5111},  {u"25256", error}, {u"33000", 5120},
            {u"33008", 5136},  {u"33255", 5623},  {u"33256", error}, {u"36000", 5632},  {u"36023", 5671},
            {u"36063", 5751},  {u"36064", 5760},  {u"36086", 5798},  {u"36087", 5799},  {u"36088", 5808},
            {u"36094", 5814},  {u"36095", 5815},  {u"36255", 6135},  {u"36256", error}, {u"0", 0},
            {u"1", 1},         {u"156", 156},     {u"2047", 2047},   {u"2048", error},  {u"9999", error},
            {u"40000", error}, {u"66817", error}, {u"-1", error},    {u"abc", error},   {u"", error},
            // Not in the audit table; kept from the range tests these lists replaced.
            {u"10100", 200},   {u"36008", 5648},  {u"2050", error},  {u"12000", error},
        };
        for (const auto& [bitbyte, want] : vectors) {
            QVERIFY2(pntnoFromBitbyte(bitbyte) == expected(want), qPrintable(QString::fromUtf16(bitbyte)));
        }
    }

    // AUDITORIA_SOSTAT.md 6.3 (PNTNO -> BITBYT), every row.
    void sostatVectorsPntnoToBitbyte()
    {
        const std::pair<const char16_t*, qint64> vectors[] = {
            {u"0", 10000},    {u"2", 10001},    {u"1180", 10590}, {u"2046", 11023}, {u"1", error},
            {u"2047", error}, {u"2049", error}, {u"4095", error}, {u"2048", 15000}, {u"2316", 15134},
            {u"4094", 16023}, {u"4096", 20000}, {u"4103", 20007}, {u"4104", error}, {u"4112", 20008},
            {u"4599", 20255}, {u"4600", error}, {u"4608", 25000}, {u"4615", 25007}, {u"4616", error},
            {u"4624", 25008}, {u"4727", 25063}, {u"4728", error}, {u"4736", 25064}, {u"4869", 25133},
            {u"4887", 25143}, {u"5111", 25255}, {u"5112", error}, {u"5120", 33000}, {u"5127", 33007},
            {u"5128", error}, {u"5136", 33008}, {u"5623", 33255}, {u"5632", 36000}, {u"5671", 36023},
            {u"5751", 36063}, {u"5752", error}, {u"5760", 36064}, {u"5798", 36086}, {u"5799", 36087},
            {u"5808", 36088}, {u"5814", 36094}, {u"5815", 36095}, {u"5816", error}, {u"6135", 36255},
            {u"6136", error}, {u"6144", error}, {u"6999", error}, {u"8193", error},
            // Not in the audit table; kept from the range tests these lists replaced.
            {u"200", 10100},  {u"5648", 36008}, {u"4607", error}, {u"9000", error},
            // Pseudo points.
            {u"7000", 0},     {u"7934", 0},     {u"8192", 0},
        };
        for (const auto& [pntno, want] : vectors) {
            QVERIFY2(bitbyteFromPntno(pntno) == expected(want), qPrintable(QString::fromUtf16(pntno)));
        }
    }

    // Each written equation, with d = BITBYTE - S_F, gives the converter's answer at both ends; S_F is the start of
    // the BITBYTE range and the PNTNO range written next to it is what those ends give.
    void writtenRulesMatchTheConverter()
    {
        const auto n = [](const QString& s) { return QString(s).remove(u'.').toLongLong(); };
        const auto eval = [](const QString& rule, qint64 d, qint64 b) -> qint64 {
            const QStringList numbers = rule.split(QRegularExpression(u"[^0-9]+"_s), Qt::SkipEmptyParts);
            if (rule.contains(u"div")) {
                return numbers[0].toLongLong() + 16 * (d / 8) + d % 8;
            }
            if (rule.contains(u"2·d")) {
                return 2 * d + (numbers.size() > 1 ? numbers[0].toLongLong() : 0);
            }
            return b;
        };
        for (qsizetype r = 0; r < 7; ++r) {
            const QStringList& row = ranges[r];
            const QStringList bits = row[2].split(u'-');
            const QStringList points = row[3].split(u'-');
            const bool usesD = row[equation].contains(u'd');
            QCOMPARE(row[1].isEmpty(), !usesD);
            if (usesD) {
                QCOMPARE(n(row[1]), n(bits[0]));
            }
            for (int end = 0; end < 2; ++end) {
                const qint64 b = n(bits[end]);
                const qint64 got = eval(row[equation], b - n(bits[0]), b);
                QCOMPARE(std::optional(got), pntnoFromBitbyte(QString::number(b)));
                QCOMPARE(got, n(points[end]));
            }
        }
    }

    // No visible text says "PTNO" or "BitByte" (the app name "NMR5 RTU BitByte" is the only exception), never the
    // bare database column BITBYT, and no lecturing hint, copyright line or "->" arrow on screen (REGRA_VISUAL.md).
    void visibleTextsUseTheDatabaseNames()
    {
        QStringList texts{invalidInput, tab,     title,      referenceTitle, scopeLine, exceptions,
                          toPntno,      toBitbyte, convert, rangeTitle,      app::function};
        texts += rangeNote + rangeHeaders;
        for (const QStringList& row : ranges) {
            texts += row;
        }
        const QStringList hints{u"recalcula"_s, u"verifique"_s, u"confira"_s, u"lembre"_s, u"Com/sem"_s, u"clique"_s,
                                u"Copyright"_s, u"eng."_s,      u"->"_s,      u"eng = "_s, u"DB4"_s,     u"2026-07-14"_s};
        // String literals of every source of the app (the screen code too).
        QDirIterator sources(QStringLiteral(NMR5_SOURCE_DIR "/src"), {u"*.cpp"_s, u"*.h"_s}, QDir::Files,
                             QDirIterator::Subdirectories);
        int files = 0;
        while (sources.hasNext()) {
            QFile file(sources.next());
            QVERIFY(file.open(QIODevice::ReadOnly));
            texts += literals(QString::fromUtf8(file.readAll()));
            ++files;
        }
        QVERIFY(files >= 16);
        for (QString text : texts) {
            // The app name and the repository name (help link) are the only allowed "BitByte".
            text.remove(u"NMR5 RTU BitByte"_s).remove(u"NMR5_RTU_BitByte"_s);
            QVERIFY2(!text.contains(u"PTNO"_s) && !text.contains(u"BitByte"_s), qPrintable(text));
            QVERIFY2(!QString(text).remove(u"BITBYTE"_s).contains(u"BITBYT"_s), qPrintable(text));
            QVERIFY2(std::ranges::none_of(hints, [&](const QString& h) { return text.contains(h); }), qPrintable(text));
        }
    }

    void roundTripOfEveryBlockAddress()
    {
        int count = 0;
        const std::pair<int, int> blocks[] = {{10000, 11023}, {15000, 16023}, {20000, 20255}, {25000, 25255},
                                               {33000, 33255}, {36000, 36255}};
        for (const auto& [start, end] : blocks) {
            for (int x = start; x <= end; ++x) {
                const auto pntno = pntnoFromBitbyte(QString::number(x));
                QVERIFY(pntno);
                QVERIFY2(bitbyteFromPntno(QString::number(*pntno)) == x, qPrintable(QString::number(x)));
                ++count;
            }
        }
        QCOMPARE(count, 3072);
    }
};

QTEST_GUILESS_MAIN(BitbyteTests)
#include "bitbyte_tests.moc"
