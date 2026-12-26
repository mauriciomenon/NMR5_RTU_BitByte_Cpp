// Analog calculator (src/core/analog.h): the vectors of the Rust app's analog.rs tests, taken from the spreadsheet
// (Plan1), the SCADA database (RANGER_SOANLG) and the Web version (tests/calculadora_v2.mjs).
#include "analog.h"

#include <QTest>

#include <cmath>

using namespace analog;
using namespace Qt::StringLiterals;

namespace {

using Row = std::tuple<double, double, qint64, QString>;

std::pair<double, double> biasScale(Transducer t, Polarity p, double min, double max)
{
    return Scaling::of(t, p, min, max).biasScale();
}

bool near(double a, double b, double tol)
{
    return std::abs(a - b) <= tol;
}

std::vector<Row> rows(Transducer t, Polarity p, double min, double max)
{
    std::vector<Row> out;
    for (const TableRow& r : table(t, p, min, max)) {
        out.emplace_back(r.eng, r.ma, *r.int16, hex16(*r.int16));
    }
    return out;
}

Calc calc(Transducer t, Polarity p, const QString& min, const QString& max)
{
    Calc c;
    c.setPolarity(p);
    if (p == Polarity::unipolar) {
        c.setTransducer(t);
    }
    c.edit(Field::min, min);
    c.edit(Field::max, max);
    return c;
}

QString texts(const Calc& c, std::initializer_list<Field> fields)
{
    QStringList out;
    for (const Field f : fields) {
        out.append(c.text(f));
    }
    return out.join(u'|');
}

bool isOutOfScale(const Calc& c)
{
    return c.status.kind == Status::Kind::outOfScale;
}

constexpr auto u4 = Transducer::ma4To20;
constexpr auto u0 = Transducer::ma0To20;
constexpr auto uni = Polarity::unipolar;
constexpr auto bi = Polarity::bipolar;

} // namespace

class AnalogTests : public QObject {
    Q_OBJECT

private slots:
    void fmt4KeepsAtMostFourDecimals()
    {
        const std::pair<double, const char*> cases[] = {
            {-0.0015259255, "-0.0015"}, {24.996948, "24.9969"}, {-2760.0842, "-2760.0842"}, {100.0, "100"},
            {-0.00001, "-0.00001"},     {-0.00004, "-0.00004"}, {0.123456, "0.1235"},     {-0.000049, "-0.000049"},
            {1234567.0, "1234567"},     {99999.99996, "100000"}, {0.0, "0"},
        };
        for (const auto& [x, want] : cases) {
            QCOMPARE(fmt4(x), QString::fromLatin1(want));
        }
    }

    void axisTextFitsTheRoomLeftOfThePlot()
    {
        const std::pair<double, const char*> cases[] = {
            {1000000000.0, "1000000000"}, {-123456.7, "-123457"}, {100000.0, "100000"}, {12345.678, "12345.7"},
            {3.999755852, "3.9998"},      {0.00005, "0.00005"},   {-0.0, "0"},
        };
        for (const auto& [x, want] : cases) {
            QCOMPARE(fmtAxis(x), QString::fromLatin1(want));
        }
    }

    // A value on the end of the range or on a whole count never loses one count to float rounding.
    void int16IsExactOnTheEndsAndOnWholeCounts()
    {
        Calc c = calc(u0, uni, "0", "0.94");
        c.edit(Field::eng, "0.94");
        QCOMPARE(c.text(Field::int16), u"32767"_s);
        c = calc(u0, bi, "0", "42.28");
        c.edit(Field::eng, "27.0");
        QCOMPARE(c.text(Field::int16), u"9083"_s);
    }

    // The app reads back what it wrote: no exponent, no residue, nothing rounded.
    void biasAndScaleOfTheAppAreAccepted()
    {
        Calc c = calc(u0, uni, "0", "0.11");
        c.edit(Field::scale, "0.2");
        QCOMPARE(c.status, Status{});
        QCOMPARE(texts(c, {Field::min, Field::max, Field::bias}), u"0|0.2|0"_s);
        c = Calc();
        c.edit(Field::bias, "-1,2499");
        c.edit(Field::scale, "5");
        QCOMPARE(c.text(Field::min), u"0.00008"_s);
        c.edit(Field::max, "5");
        QCOMPARE(c.scaling().has_value(), true);
        c = calc(u4, uni, "0", "123456.7");
        c.edit(Field::bias, "-30000");
        QCOMPARE(c.text(Field::max), u"123456.7"_s);
        QCOMPARE(c.text(Field::scale), u"123456.7"_s);
        c = calc(u4, uni, "0", "0.00005");
        c.edit(Field::bias, "0");
        QCOMPARE(c.text(Field::scale), u"0.00005"_s);
        QVERIFY(c.scaling().has_value());
        // The small end of a large range is a value, not a residue.
        c = calc(u0, uni, "0.0001", "1000000000");
        c.edit(Field::int16, "0");
        QCOMPARE(texts(c, {Field::bias, Field::eng}), u"0.0001|0.0001"_s);
    }

    void valuesPastTheLimitAreRefusedByName()
    {
        const QString limit = u" fora de -1000000000 a 1000000000."_s;
        Calc c = calc(u4, uni, "0", "1000000001");
        QCOMPARE(c.status.text(), u"Valor de ENG máximo"_s + limit);
        c = Calc();
        c.edit(Field::ma, "-1000000001");
        QCOMPARE(c.status.text(), u"Corrente (mA)"_s + limit);
        c.edit(Field::scale, QStringLiteral("1") + QString(400, u'0'));
        QCOMPARE(c.status.text(), u"SCALE"_s + limit);
        // The BIAS of the widest 4-20 mA range is past the limit and still accepted, also when the app reads it back.
        c = calc(u4, uni, "-1000000000", "1000000000");
        QCOMPARE(c.text(Field::bias), u"-1500000000"_s);
        c.edit(Field::scale, "1000000000");
        QVERIFY(c.scaling().has_value());
        QCOMPARE(texts(c, {Field::min, Field::max}), u"-1000000000|1000000000"_s);
    }

    // An invalid range field keeps its error, whatever is typed in the value fields, until the range is valid again.
    void rangeErrorStaysUntilTheRangeIsValid()
    {
        Calc c;
        c.edit(Field::scale, "x");
        c.edit(Field::eng, "50");
        QCOMPARE(c.status.text(), u"SCALE inválido."_s);
        QVERIFY(!c.table() && !c.point() && !caption(c) && analogRows(c).isEmpty());
        c.edit(Field::max, "200");
        QCOMPARE(c.status, Status{});
        QCOMPARE(c.text(Field::scale), u"200"_s);
        // An invalid value leaves the range and its table, without a point.
        c.edit(Field::eng, "abc");
        QCOMPARE(c.status.text(), u"Valor de ENG inválido."_s);
        QVERIFY(!c.point() && !c.int16());
        QCOMPARE(caption(c), std::optional<QString>(QStringLiteral("BIAS: -50   SCALE: 200")));
        QCOMPARE(analogRows(c).size(), 5);
    }

    // 4 mA is 6553.4 counts: the RTU sends 6553, which ENG 0 of 0..100 gives too.
    void int16OfTheLowCurrentIsInScale()
    {
        const std::tuple<Transducer, Polarity, const char*, bool> cases[] = {
            {u4, uni, "6553", false}, {u4, uni, "6552", true}, {u0, uni, "0", false},
            {u0, uni, "-1", true},    {u4, uni, "32767", false}, {u0, bi, "-32768", false}};
        for (const auto& [t, p, raw, out] : cases) {
            Calc c = calc(t, p, "0", "100");
            c.edit(Field::int16, QString::fromLatin1(raw));
            QVERIFY2(isOutOfScale(c) == out, raw);
        }
    }

    void spreadsheetTable4To20Unipolar0To80()
    {
        const std::vector<Row> expected{{0., 4., 6553, "0x1999"},
                                        {20., 8., 13106, "0x3332"},
                                        {40., 12., 19660, "0x4ccc"},
                                        {60., 16., 26213, "0x6665"},
                                        {80., 20., 32767, "0x7fff"}};
        QVERIFY(rows(u4, uni, 0., 80.) == expected);
        QVERIFY((biasScale(u4, uni, 0., 80.) == std::pair{-20., 80.}));
        for (const TableRow& r : table(u4, uni, 0., 80.)) {
            const double scada = *r.scadaEng;
            QVERIFY2(near(scada, r.eng, 80. / 32767. + 1e-12) && scada <= r.eng + 1e-12, qPrintable(QString::number(scada)));
        }
    }

    void databaseBiasScale()
    {
        QVERIFY((biasScale(u4, uni, 0., 100.) == std::pair{-25., 100.}));
        QVERIFY((biasScale(u4, uni, -10., 10.) == std::pair{-15., 10.}));
        QVERIFY((biasScale(u0, uni, -36., 36.) == std::pair{-36., 36.}));
        QCOMPARE(engFromInt16(-25., 100., 32767), 100.);
    }

    void extremeRangeScaleIsRangeSupExactly()
    {
        QCOMPARE(biasScale(u4, uni, -1e16, 0.1).second, 0.1);
        QCOMPARE(biasScale(u0, bi, -1e16, 0.1).second, 0.1);
        QCOMPARE(calc(u4, uni, "-1000000000", "0.1").text(Field::scale), u"0.1"_s);
        QCOMPARE(calc(u0, bi, "-1000000000", "0.1").text(Field::scale), u"0.1"_s);
    }

    void bipolarTableMinus80To80()
    {
        const std::vector<Row> expected{{-80., -20., -32768, "0x8000"},
                                        {-40., -10., -16384, "0xc000"},
                                        {0., 0., 0, "0x0000"},
                                        {40., 10., 16383, "0x3fff"},
                                        {80., 20., 32767, "0x7fff"}};
        QVERIFY(rows(u0, bi, -80., 80.) == expected);
        // BIAS is the value at 0 mA (the center), SCALE the value at 20 mA.
        QVERIFY((biasScale(u0, bi, -80., 80.) == std::pair{0., 80.}));
        QVERIFY(near(*table(u0, bi, -80., 80.)[0].scadaEng, 80. / 32767. * -32768., 1e-9));
        const Scaling s = Scaling::of(u0, bi, -80., 80.);
        for (const TableRow& r : table(u0, bi, -80., 80.)) {
            QVERIFY(!s.maOutOfScale(r.ma) && !s.countOutOfScale(*r.int16));
        }
    }

    void bipolarInt16FollowsTheSpreadsheetFormula()
    {
        const Scaling s = Scaling::of(u0, bi, -80., 80.);
        for (int tenths = -200; tenths <= 200; ++tenths) {
            const double ma = tenths / 10.;
            const auto expected = qint64(ma > 0. ? std::floor(ma / 20. * 32767.) : std::trunc(ma / 20. * 32768.));
            QVERIFY2(s.int16FromMa(ma) == expected, qPrintable(QString::number(ma)));
        }
        const std::pair<Field, const char*> typed[] = {{Field::int16, "-32768"}, {Field::hex16, "8000"}};
        for (const auto& [field, text] : typed) {
            Calc c = calc(u0, bi, "-80", "80");
            c.edit(field, QString::fromLatin1(text));
            QCOMPARE(texts(c, {Field::ma, Field::eng}), u"-20|-80"_s);
            QVERIFY(!isOutOfScale(c));
        }
    }

    void unipolarNegativeCurrentUses32767AndIsOutOfScale()
    {
        Calc c = calc(u0, uni, "0", "100");
        c.edit(Field::ma, "-10");
        QCOMPARE(c.text(Field::int16), u"-16383"_s);
        QVERIFY(isOutOfScale(c));
    }

    void inversePathAndRoundTrip()
    {
        struct Case {
            Transducer t;
            Polarity p;
            double bias, scale, min, max;
        };
        const Case cases[] = {{u4, uni, -25., 100., 0., 100.}, {u4, uni, -20., 80., 0., 80.},
                              {u4, uni, -15., 10., -10., 10.}, {u0, uni, -36., 36., -36., 36.},
                              {u0, uni, 0., 100., 0., 100.},   {u0, bi, 0., 100., -100., 100.}};
        for (const Case& c : cases) {
            const auto got = rangeFromBiasScale(c.t, c.p, c.bias, c.scale);
            QVERIFY((got == std::pair{c.min, c.max}));
            QVERIFY((biasScale(c.t, c.p, got.first, got.second) == std::pair{c.bias, c.scale}));
        }
    }

    void engToInt16ReadsBackAtMostOneCountBelow()
    {
        const Scaling s = Scaling::of(u4, uni, -10., 70.);
        const auto [bias, scale] = s.biasScale();
        const double count = (scale - bias) / 32767.;
        for (int i = 0; i <= 4000; ++i) {
            const double eng = -10. + 80. * i / 4000.;
            const double back = engFromInt16(bias, scale, *s.int16FromMa(s.maFromEng(eng)));
            QVERIFY2(back <= eng + 1e-9 && eng - back <= count + 1e-9, qPrintable(QString::number(eng)));
        }
    }

    void formLikeTheWebVersion()
    {
        Calc c = calc(u4, uni, "0", "80");
        c.edit(Field::eng, "40");
        QCOMPARE(texts(c, {Field::ma, Field::int16, Field::hex16}), u"12|19660|0x4ccc"_s);
        QCOMPARE(texts(c, {Field::bias, Field::scale}), u"-20|80"_s);
        c.edit(Field::int16, "6553");
        QCOMPARE(texts(c, {Field::ma, Field::hex16, Field::int16}), u"3.999755852|0x1999|6553"_s);
        c.edit(Field::max, "100");
        QCOMPARE(texts(c, {Field::int16, Field::bias, Field::scale}), u"6553|-25|100"_s);
        QCOMPARE(c.source, Field::int16);

        c = calc(u4, uni, "0", "80");
        c.edit(Field::hex16, "7fff");
        QCOMPARE(texts(c, {Field::ma, Field::int16, Field::eng, Field::hex16}), u"20|32767|80|7fff"_s);

        c = calc(u4, uni, "0", "80");
        c.edit(Field::bias, "-25");
        c.edit(Field::scale, "100");
        QCOMPARE(texts(c, {Field::min, Field::max, Field::bias, Field::scale}), u"0|100|-25|100"_s);

        c = calc(u0, uni, "0", "80");
        c.edit(Field::bias, "-36");
        QCOMPARE(texts(c, {Field::min, Field::max}), u"-36|80"_s);

        c = calc(u4, uni, "0", "80");
        c.setTransducer(u0);
        QCOMPARE(texts(c, {Field::min, Field::max, Field::bias, Field::scale}), u"0|80|0|80"_s);
        c.edit(Field::min, "-80");
        c.setTransducer(u4);
        c.setPolarity(bi);
        QCOMPARE(c.transducer, u0);
        QCOMPARE(texts(c, {Field::bias, Field::scale}), u"0|80"_s);
        c.setTransducer(u4);
        QCOMPARE(c.polarity, uni);
    }

    void errorsNeverEraseOtherFields()
    {
        const std::pair<Field, const char*> cases[] = {{Field::eng, "-"},     {Field::eng, ""},  {Field::int16, "40000"},
                                                      {Field::hex16, "g"},   {Field::max, "0"}, {Field::bias, ","}};
        for (const auto& [field, text] : cases) {
            Calc c = calc(u4, uni, "0", "80");
            c.edit(Field::eng, "40");
            const Calc before = c;
            c.edit(field, QString::fromLatin1(text));
            QVERIFY2(c.status != Status{}, text);
            for (const Field f : fields) {
                QCOMPARE(c.text(f), f == field ? QString::fromLatin1(text) : before.text(f));
            }
        }
    }

    void statusTextsAndClearing()
    {
        Calc c; // 4-20 mA Unipolar, 0..100
        c.edit(Field::eng, "150");
        QCOMPARE(c.status.text(), u"Fora da escala (4-20 mA Unipolar)"_s);
        c.edit(Field::max, "0");
        QCOMPARE(c.status.text(), u"Mínimo igual ao máximo."_s);
        c.edit(Field::max, "100");
        c.edit(Field::bias, "100");
        QCOMPARE(c.status.text(), u"BIAS igual a SCALE."_s);
        c.edit(Field::eng, "50");
        QCOMPARE(c.status.text(), u"BIAS igual a SCALE."_s);
        // 50 of 0..100 is 12 mA: INT(12 / 20 * 32767) = INT(19660.2).
        c.edit(Field::bias, "-25");
        QCOMPARE(c.status, Status{});
        QCOMPARE(c.text(Field::int16), u"19660"_s);
        c.setPolarity(bi);
        c.edit(Field::eng, "150");
        QCOMPARE(c.status.text(), u"Fora da escala (0-20 mA Bipolar)"_s);
    }

    // Range min and max are 4/0 mA and 20 mA exactly; 0.001 beyond either end is out of scale.
    void unipolarOutOfScaleEdges()
    {
        const std::pair<const char*, bool> cases[] = {{"-10", false}, {"70", false}, {"-10.001", true}, {"70.001", true}};
        for (const Transducer t : {u4, u0}) {
            for (const auto& [eng, out] : cases) {
                Calc c = calc(t, uni, "-10", "70");
                c.edit(Field::eng, QString::fromLatin1(eng));
                QVERIFY2(isOutOfScale(c) == out, eng);
            }
        }
    }

    void hex16Edges()
    {
        const std::pair<qint64, const char*> cases[] = {{0, "0x0000"},          {-1, "0xffff"},         {rawMax, "0x7fff"},
                                                       {rawMin, "0x8000"},     {rawMax + 1, "--"},     {rawMin - 1, "--"},
                                                       {0xFFFF, "--"},         {0x10000, "--"}};
        for (const auto& [raw, want] : cases) {
            QCOMPARE(hex16(raw), QString::fromLatin1(want));
        }
        // ENG 100 of 0..10 is 164 mA, INT16 268689: no masked hex in the field.
        Calc c = calc(u4, uni, "0", "10");
        c.edit(Field::eng, "100");
        QCOMPARE(texts(c, {Field::int16, Field::hex16}), u"268689|--"_s);
    }

    void numericOverflowAndZeroSpan()
    {
        const QString outOfNumbers = QStringLiteral("Resultado fora da faixa numérica.");
        // ENG 1e9 of 0..1e-11 is 2.6e24 counts, past 64 bits: no saturated count in the INT16 field.
        Calc c = calc(u4, uni, "0", "0.00000000001");
        c.edit(Field::eng, "1000000000");
        QCOMPARE(c.status.text(), outOfNumbers);
        QCOMPARE(c.text(Field::int16), u"6553"_s);
        // A number near the largest double is past the limit of its field.
        const QString limit = QStringLiteral(" fora de -1000000000 a 1000000000.");
        c.edit(Field::eng, QStringLiteral("1") + QString(308, u'0'));
        QCOMPARE(c.status.text(), u"Valor de ENG"_s + limit);
        c = calc(u4, uni, "0", "100");
        c.edit(Field::max, QStringLiteral("1") + QString(308, u'0'));
        QCOMPARE(c.status.text(), u"Valor de ENG máximo"_s + limit);
        // The BIAS field keeps its value; a value typed next draws no table nor chart with an infinite BIAS.
        QCOMPARE(c.text(Field::bias), u"-25"_s);
        c.edit(Field::eng, "5");
        QCOMPARE(c.status.text(), u"Valor de ENG máximo"_s + limit);
        QVERIFY(!c.table());
        // The range such a BIAS gives is infinite.
        for (const QString& sign : {u"-"_s, QString()}) {
            c = calc(u4, uni, "0", "100");
            c.edit(Field::bias, sign + u'1' + QString(308, u'0'));
            QCOMPARE(c.status.text(), u"Valor de ENG mínimo"_s + limit);
            QVERIFY(!c.table());
        }
        // The widest range: every SCADA value of the table is a number.
        const QStringList row = analog::analogRows(calc(u4, uni, "0", "1000000000"))[2];
        QCOMPARE(row[3], u"19660"_s);
        QCOMPARE(row[5], u"499992370.4"_s);
        for (const char* max : {"0.000000000001", "-0.000000000001", "0.0000000000001", "0"}) {
            QCOMPARE(calc(u4, uni, "0", QString::fromLatin1(max)).status.text(), u"Mínimo igual ao máximo."_s);
        }
        QCOMPARE(calc(u4, uni, "0", "0.000000000002").status, Status{});
    }

    // The spreadsheet assumes min 0, the apps add min.
    void unipolarTableStartsAtMin()
    {
        const std::vector<Row> expected{{50., 4., 6553, "0x1999"},
                                        {75., 8., 13106, "0x3332"},
                                        {100., 12., 19660, "0x4ccc"},
                                        {125., 16., 26213, "0x6665"},
                                        {150., 20., 32767, "0x7fff"}};
        QVERIFY(rows(u4, uni, 50., 150.) == expected);
    }

    void analogRowsCurrentValue()
    {
        // 4-20 mA 0..80: INT16 10000 is 20 * 10000 / 32767 = 6.1037 mA, SCADA -20 + 100 * 10000 / 32767 = 10.5185.
        const QStringList want{"Atual", "10.5185", "6.1037", "10000", "0x2710", "10.5185"};
        const std::pair<Field, const char*> cases[] = {{Field::int16, "+10000"}, {Field::hex16, "2710"}};
        for (const auto& [field, typed] : cases) {
            Calc c = calc(u4, uni, "0", "80");
            c.edit(field, QString::fromLatin1(typed));
            const data::Rows rows = analogRows(c);
            QCOMPARE(rows.size(), 6);
            QCOMPARE(rows[1], want);
        }
        // A value on a point marks that row instead of adding one.
        Calc c = calc(u4, uni, "0", "80");
        c.edit(Field::int16, "19660");
        const data::Rows rows = analogRows(c);
        QCOMPARE(rows.size(), 5);
        QCOMPARE(rows[2][0], u"Atual (50%)"_s);
        QCOMPARE(analogHeaders(), (QStringList{"Ponto", "Valor de ENG", "Corrente (mA)", "INT16", "HEX16", "SCADA"}));
    }

    void captionOfTheSmallChart()
    {
        // Default calculator: 4-20 mA, 0..100, ENG 0 (INT16 6553).
        Calc c;
        QCOMPARE(caption(c), std::optional<QString>(QStringLiteral("BIAS: -25   SCALE: 100   (6553, 0)")));
        // BIAS and SCALE as in the fields, the value as in the table.
        c.edit(Field::int16, "16383");
        QCOMPARE(caption(c), std::optional<QString>(QStringLiteral("BIAS: -25   SCALE: 100   (16383, 37.4981)")));
        c.edit(Field::int16, "abc");
        QCOMPARE(caption(c), std::optional<QString>(QStringLiteral("BIAS: -25   SCALE: 100")));
    }

    void randomEditsNeverRewriteTheTypedFieldNorBlankAnother()
    {
        quint64 seed = 7;
        const auto random = [&seed] {
            seed = (seed * 1103515245 + 12345) % 2147483648;
            return double(seed) / 2147483648.;
        };
        const Field keys[] = {Field::eng, Field::ma, Field::int16, Field::hex16,
                              Field::min, Field::max, Field::bias, Field::scale};
        Calc c = calc(u4, uni, "0", "80");
        for (int i = 0; i < 5000; ++i) {
            const auto pick = std::size_t(random() * 10.);
            if (pick >= 8) {
                // Transducer or range switch.
                if (random() < 0.5) {
                    c.setTransducer(random() < 0.5 ? u4 : u0);
                } else {
                    c.setPolarity(random() < 0.5 ? uni : bi);
                }
                QVERIFY(!(c.polarity == bi && c.transducer == u4));
                continue;
            }
            const Field key = keys[pick];
            QString text;
            if (key == Field::hex16) {
                text = QString::number(qint64(random() * 65536.), 16);
            } else if (key == Field::int16) {
                text = QString::number(qint64(random() * 65536.) - 32768);
            } else {
                text = fmtNum(std::round((random() - 0.3) * 2000.) / 10.);
            }
            const Calc before = c;
            c.edit(key, text);
            QCOMPARE(c.text(key), text);
            for (const Field f : fields) {
                QVERIFY(c.text(f) == before.text(f) || f == key || !c.text(f).isEmpty());
            }
        }
    }

    // Up to 2.0.1 Python "%.6g"; now 10 digits and never an exponent, which the fields do not read back.
    void numberTextIsPythonG6()
    {
        QCOMPARE(fmtNum(-25.0), u"-25"_s);
        QCOMPARE(fmtNum(37.5), u"37.5"_s);
        QCOMPARE(fmtNum(3.999755851924192), u"3.999755852"_s);
        QCOMPARE(fmtNum(11.99987792596851), u"11.99987793"_s);
        QCOMPARE(fmtNum(-0.0001526), u"-0.0001526"_s);
        QCOMPARE(fmtNum(1234567.0), u"1234567"_s);
        QCOMPARE(fmtNum(0.00001), u"0.00001"_s);
        QCOMPARE(fmtNum(9.99999999995), u"10"_s);
        QCOMPARE(fmtNum(-0.0), u"0"_s);
        QCOMPARE(fmtNum(-36.0, 10), u"-36"_s);
        QCOMPARE(fmtNum(12345678901.0), u"12345678900"_s);
        QCOMPARE(fmtNum(-1.5e12), u"-1500000000000"_s);
        QCOMPARE(fmtNum(1.6e22, 6), u"16000000000000000000000"_s);
    }

    void numberGrammar()
    {
        const std::pair<const char16_t*, int> valid[] = {{u" 7 ", 7}, {u"\t+5 ", 5}, {u"-0", 0},
                                                         {u"　 9 　", 9}, {u" 8 ", 8}};
        for (const auto& [t, v] : valid) {
            QCOMPARE(parseInt16(t), Result<qint64>(v));
            QCOMPARE(parseHex16(t), Result<qint64>(v));
            QCOMPARE(parseFiniteFloat(t, Field::eng), Result<double>(v));
        }
        for (const char16_t* t : {u"１２", u"٣", u"३", u"1 2", u"1_0", u"++1", u"+-1", u"--1", u"1z",
                                  u"", u" ", u"+", u"​7"}) {
            QCOMPARE(parseInt16(t).error().text(), u"INT16 fora de -32768 a 32767."_s);
            QCOMPARE(parseHex16(t).error().text(), u"HEX16 fora de 0x0000 a 0xffff."_s);
            QCOMPARE(parseFiniteFloat(t, Field::eng).error().text(), u"Valor de ENG inválido."_s);
            QCOMPARE(parseFiniteFloat(t, Field::ma).error().text(), u"Corrente (mA) inválida."_s);
        }
        const std::pair<const char16_t*, double> decimals[] = {{u"1,5", 1.5}, {u"-1.5", -1.5}, {u" +,5 ", 0.5}, {u"5.", 5.0}};
        for (const auto& [t, v] : decimals) {
            QCOMPARE(parseFiniteFloat(t, Field::eng), Result<double>(v));
        }
        for (const char16_t* t : {u"1e3", u"inf", u"nan", u"0x10", u"1.2.3", u"1,2,3", u".", u"１,5", u"1.٥"}) {
            QVERIFY2(!parseFiniteFloat(t, Field::eng), qPrintable(QString::fromUtf16(t)));
        }
        const std::pair<const char16_t*, int> hexes[] = {{u"0xFF", 255}, {u"ff", 255}, {u" 0X7fff ", 32767}, {u"+8000", -32768}};
        for (const auto& [t, v] : hexes) {
            QCOMPARE(parseHex16(t), Result<qint64>(v));
        }
        for (const char16_t* t : {u"0x", u"0x0x10", u"0x+ff", u"f f", u"ｆｆ", u"0x١", u"fg", u"1_0", u"0x1_0",
                                  u"-1", u"10000"}) {
            QVERIFY2(!parseHex16(t), qPrintable(QString::fromUtf16(t)));
        }
        QVERIFY(!parseInt16(u"32768"));
        QVERIFY(!parseInt16(u"-32769"));
        // A number too small for a double is 0, as the Rust and Python parsers read it; too large is past the limit.
        QCOMPARE(parseFiniteFloat(QStringLiteral("0.") + QString(400, u'0') + u'1', Field::eng), Result<double>(0.0));
        QCOMPARE(parseFiniteFloat(QStringLiteral("1") + QString(400, u'0'), Field::eng).error(), Status::pastLimit(Field::eng));
    }
};

QTEST_GUILESS_MAIN(AnalogTests)
#include "analog_tests.moc"
