#include "analog.h"

#include "bitbyte.h"

#include <QChar>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <string>

namespace analog {

namespace {

// 2^63 as a double: the first count a qint64 cannot hold.
constexpr double int64Limit = 9223372036854775808.0;
// Range ends (or BIAS and SCALE) closer than this are the same value.
constexpr double sameLimit = 1e-12;

bool isAsciiDigit(QChar c)
{
    return c >= u'0' && c <= u'9';
}

bool isAsciiHexDigit(QChar c)
{
    return isAsciiDigit(c) || (c >= u'a' && c <= u'f');
}

/// (negative, text after one leading sign).
std::pair<bool, QStringView> splitSign(QStringView s)
{
    if (s.startsWith(u'+')) {
        return {false, s.sliced(1)};
    }
    if (s.startsWith(u'-')) {
        return {true, s.sliced(1)};
    }
    return {false, s};
}

/// Text without the trailing zeros of its fraction (nor the point they leave), "-0" written "0".
QString trimFixed(QString fixed)
{
    if (fixed.contains(u'.')) {
        while (fixed.endsWith(u'0')) {
            fixed.chop(1);
        }
        if (fixed.endsWith(u'.')) {
            fixed.chop(1);
        }
    }
    return fixed == u"-0" ? QStringLiteral("0") : fixed;
}

QString toChars(double x, std::chars_format format, int precision)
{
    char buffer[400];
    const auto result = std::to_chars(std::begin(buffer), std::end(buffer), x, format, precision);
    return QString::fromLatin1(buffer, result.ptr - buffer);
}

/// Value of ASCII digits in `base`; nullopt past 64 bits.
std::optional<qint64> parseDigits(QStringView digits, int base)
{
    const std::string ascii = digits.toLatin1().toStdString();
    qint64 n = 0;
    const auto result = std::from_chars(ascii.data(), ascii.data() + ascii.size(), n, base);
    if (result.ec != std::errc() || result.ptr != ascii.data() + ascii.size()) {
        return std::nullopt;
    }
    return n;
}

} // namespace

QString label(Transducer t)
{
    return t == Transducer::ma0To20 ? QStringLiteral("0-20 mA") : QStringLiteral("4-20 mA");
}

QString label(Polarity p)
{
    return p == Polarity::unipolar ? QStringLiteral("Unipolar") : QStringLiteral("Bipolar");
}

Scaling Scaling::of(Transducer t, Polarity p, double min, double max)
{
    const double lo = p == Polarity::bipolar ? -20.0 : t == Transducer::ma4To20 ? 4.0 : 0.0;
    return {.lo = lo, .hi = 20.0, .min = min, .max = max, .bipolar = p == Polarity::bipolar};
}

std::pair<double, double> Scaling::biasScale() const
{
    const double slope = hi * (max - min) / (hi - lo);
    return {max - slope, max};
}

double Scaling::maFromEng(double eng) const
{
    return (eng - min) * (hi - lo) / (max - min) + lo;
}

double Scaling::engFromMa(double ma) const
{
    return (ma - lo) * (max - min) / (hi - lo) + min;
}

std::optional<qint64> Scaling::int16FromMa(double ma) const
{
    const double x = std::trunc(ma / hi * factor(ma < 0.0));
    if (!(x >= -int64Limit && x < int64Limit)) {
        return std::nullopt;
    }
    return qint64(x);
}

double Scaling::maFromInt16(qint64 raw) const
{
    return double(raw) * hi / factor(raw < 0);
}

double Scaling::factor(bool negative) const
{
    return bipolar && negative ? 32768.0 : double(rawMax);
}

bool Scaling::outOfScale(double ma, qint64 raw) const
{
    const double tol = std::abs(hi - lo) * 1e-9;
    return ma < lo - tol || ma > hi + tol || raw < rawLow() || raw > rawMax;
}

qint64 Scaling::rawLow() const
{
    return bipolar ? rawMin : 0;
}

std::pair<double, double> rangeFromBiasScale(Transducer t, Polarity p, double bias, double scale)
{
    if (p == Polarity::bipolar) {
        return {2.0 * bias - scale, scale};
    }
    if (t == Transducer::ma4To20) {
        return {(4.0 * bias + scale) / 5.0, scale};
    }
    return {bias, scale};
}

double engFromInt16(double bias, double scale, qint64 raw)
{
    return bias + (scale - bias) * double(raw) / double(rawMax);
}

bool fits16(qint64 raw)
{
    return raw >= rawMin && raw <= rawMax;
}

QString hex16(qint64 raw)
{
    if (!fits16(raw)) {
        return bitbyte::noValue;
    }
    return QStringLiteral("0x%1").arg(raw & 0xFFFF, 4, 16, QLatin1Char('0'));
}

std::vector<TableRow> table(Transducer t, Polarity p, double min, double max)
{
    const Scaling s = Scaling::of(t, p, min, max);
    const auto [bias, scale] = s.biasScale();
    std::vector<TableRow> rows;
    for (int k = 0; k < 5; ++k) {
        const double eng = k == 4 ? max : min + (max - min) * k / 4.0;
        const double ma = s.maFromEng(eng);
        auto int16 = s.int16FromMa(ma);
        if (int16 && !fits16(*int16)) {
            int16.reset();
        }
        std::optional<double> scadaEng;
        if (int16) {
            scadaEng = engFromInt16(bias, scale, *int16);
        }
        rows.push_back({.eng = eng, .ma = ma, .int16 = int16, .scadaEng = scadaEng});
    }
    return rows;
}

QString fmtG(double x, int precision)
{
    // A result past the double range (a range field of 300 digits) has no number to show.
    if (!std::isfinite(x)) {
        return bitbyte::noValue;
    }
    // to_chars "general" is printf %g: exact rounding, trailing zeros removed, two exponent digits at least.
    const QString text = toChars(x, std::chars_format::general, precision);
    return text == u"-0" ? QStringLiteral("0") : text;
}

QString fmtNum(double x)
{
    return fmtG(x, 6);
}

QString fmt4(double x)
{
    const QString s = fmtNum(x);
    const qsizetype point = s.indexOf(u'.');
    if (point >= 0 && s.size() - point - 1 > 4 && !s.contains(u'e')) {
        return trimFixed(toChars(x, std::chars_format::fixed, 4));
    }
    return s;
}

QStringView trimPy(QStringView s)
{
    const auto space = [](QChar c) { return c.isSpace() || (c.unicode() >= 0x1c && c.unicode() <= 0x1f); };
    while (!s.isEmpty() && space(s.front())) {
        s = s.sliced(1);
    }
    while (!s.isEmpty() && space(s.back())) {
        s.chop(1);
    }
    return s;
}

QString label(Field f)
{
    switch (f) {
    case Field::min:
        return QStringLiteral("Valor de ENG mínimo");
    case Field::max:
        return QStringLiteral("Valor de ENG máximo");
    case Field::bias:
        return QStringLiteral("BIAS");
    case Field::scale:
        return QStringLiteral("SCALE");
    case Field::eng:
        return QStringLiteral("Valor de ENG");
    case Field::ma:
        return QStringLiteral("Corrente (mA)");
    case Field::int16:
        return QStringLiteral("INT16");
    case Field::hex16:
        return QStringLiteral("HEX16");
    }
    return {};
}

QString Status::text() const
{
    switch (kind) {
    case Kind::inScale:
        return QStringLiteral("Dentro da escala");
    case Kind::outOfScale:
        return QStringLiteral("Fora da escala (%1 %2)").arg(label(transducer), label(polarity));
    case Kind::invalid:
        // "Corrente (mA)" is feminine.
        return QStringLiteral("%1 %2").arg(label(field),
                                           field == Field::ma ? QStringLiteral("inválida.") : QStringLiteral("inválido."));
    case Kind::int16Range:
        return QStringLiteral("INT16 fora de %1 a %2.").arg(rawMin).arg(rawMax);
    case Kind::hex16Range:
        return QStringLiteral("HEX16 fora de 0x0000 a 0xffff.");
    case Kind::sameRange:
        return QStringLiteral("Mínimo igual ao máximo.");
    case Kind::sameBiasScale:
        return QStringLiteral("BIAS igual a SCALE.");
    case Kind::outOfNumbers:
        return QStringLiteral("Resultado fora da faixa numérica.");
    case Kind::invalidScale:
        return QStringLiteral("Escala inválida.");
    }
    return {};
}

Result<double> parseFiniteFloat(QStringView text, Field field)
{
    const auto invalid = std::unexpected(Status::invalid(field));
    const QString t = trimPy(text).toString().replace(u',', u'.');
    const auto [negative, body] = splitSign(t);
    const auto digits = std::ranges::count_if(body, isAsciiDigit);
    const auto dots = std::ranges::count_if(body, [](QChar c) { return c == u'.'; });
    if (digits == 0 || dots > 1 || digits + dots != body.size()) {
        return invalid;
    }
    const std::string ascii = body.toLatin1().toStdString();
    double n = 0;
    const auto result = std::from_chars(ascii.data(), ascii.data() + ascii.size(), n);
    if (result.ec == std::errc::result_out_of_range) {
        // Too large (a nonzero integer part) is invalid; too small is 0, as the Rust and Python parsers read it.
        if (std::ranges::any_of(body.first(body.indexOf(u'.') < 0 ? body.size() : body.indexOf(u'.')),
                                [](QChar c) { return c != u'0'; })) {
            return invalid;
        }
        n = 0;
    } else if (result.ec != std::errc() || !std::isfinite(n)) {
        return invalid;
    }
    return negative ? -n : n;
}

Result<qint64> parseInt16(QStringView text)
{
    const auto error = std::unexpected(Status::of(Status::Kind::int16Range));
    const auto [negative, body] = splitSign(trimPy(text));
    if (body.isEmpty() || !std::ranges::all_of(body, isAsciiDigit)) {
        return error;
    }
    const auto n = parseDigits(body, 10);
    if (!n) {
        return error;
    }
    const qint64 value = negative ? -*n : *n;
    if (value < rawMin || value > rawMax) {
        return error;
    }
    return value;
}

Result<qint64> parseHex16(QStringView text)
{
    const auto error = std::unexpected(Status::of(Status::Kind::hex16Range));
    QString lower = trimPy(text).toString();
    for (QChar& c : lower) {
        if (c >= u'A' && c <= u'Z') {
            c = QChar(c.unicode() + 32);
        }
    }
    const auto [negative, body] = splitSign(lower);
    const QStringView digits = body.startsWith(u"0x") ? body.sliced(2) : body;
    if (digits.isEmpty() || !std::ranges::all_of(digits, isAsciiHexDigit)) {
        return error;
    }
    const auto n = parseDigits(digits, 16);
    if (!n) {
        return error;
    }
    const qint64 value = negative ? -*n : *n;
    if (value < 0 || value > 0xFFFF) {
        return error;
    }
    return value > 0x7FFF ? value - 0x10000 : value;
}

Calc::Calc()
{
    put(Field::min, QStringLiteral("0"));
    put(Field::max, QStringLiteral("100"));
    put(Field::eng, QStringLiteral("0"));
    edit(Field::min, QStringLiteral("0"));
}

void Calc::setTransducer(Transducer t)
{
    choose(t, t == Transducer::ma4To20 ? Polarity::unipolar : polarity);
}

void Calc::setPolarity(Polarity p)
{
    choose(p == Polarity::bipolar ? Transducer::ma0To20 : transducer, p);
}

void Calc::choose(Transducer t, Polarity p)
{
    transducer = t;
    polarity = p;
    edit(Field::min, QString(text(Field::min)));
}

QString Calc::faixa() const
{
    return QStringLiteral("%1 %2").arg(label(transducer), label(polarity));
}

std::optional<qint64> Calc::int16() const
{
    const auto raw = parseInt16(text(Field::int16));
    return raw ? std::optional(*raw) : std::nullopt;
}

Result<double> Calc::number(Field f) const
{
    return parseFiniteFloat(text(f), f);
}

void Calc::edit(Field field, const QString& value)
{
    put(field, value);
    Result<void> result;
    switch (field) {
    case Field::min:
    case Field::max:
        result = rangeChanged();
        break;
    case Field::bias:
    case Field::scale:
        result = biasScaleChanged();
        break;
    default:
        source = field;
        break;
    }
    if (result) {
        result = recomputeValues();
    }
    if (!result) {
        status = result.error();
    }
}

Result<Scaling> Calc::scaling() const
{
    const auto min = number(Field::min);
    if (!min) {
        return std::unexpected(min.error());
    }
    const auto max = number(Field::max);
    if (!max) {
        return std::unexpected(max.error());
    }
    if (std::abs(*max - *min) <= sameLimit) {
        return std::unexpected(Status::of(Status::Kind::sameRange));
    }
    const Scaling s = Scaling::of(transducer, polarity, *min, *max);
    // A range near the largest double gives an infinite BIAS: the message of the value fields, no table nor chart.
    const auto [bias, scale] = s.biasScale();
    if (!std::isfinite(bias) || !std::isfinite(scale)) {
        return std::unexpected(Status::of(Status::Kind::outOfNumbers));
    }
    return s;
}

Result<Range> Calc::range() const
{
    return scaling().transform([](const Scaling& s) {
        const auto [bias, scale] = s.biasScale();
        return Range{.min = s.min, .max = s.max, .bias = bias, .scale = scale};
    });
}

Result<void> Calc::rangeChanged()
{
    const auto r = range();
    if (!r) {
        return std::unexpected(r.error());
    }
    put(Field::bias, fmtNum(r->bias));
    put(Field::scale, fmtNum(r->scale));
    return {};
}

Result<void> Calc::biasScaleChanged()
{
    const auto bias = number(Field::bias);
    if (!bias) {
        return std::unexpected(bias.error());
    }
    const auto scale = number(Field::scale);
    if (!scale) {
        return std::unexpected(scale.error());
    }
    if (std::abs(*scale - *bias) <= sameLimit) {
        return std::unexpected(Status::of(Status::Kind::sameBiasScale));
    }
    const auto [min, max] = rangeFromBiasScale(transducer, polarity, *bias, *scale);
    if (!std::isfinite(min) || !std::isfinite(max)) {
        return std::unexpected(Status::of(Status::Kind::outOfNumbers));
    }
    put(Field::min, fmtG(min, 10));
    put(Field::max, fmtG(max, 10));
    return {};
}

Result<void> Calc::recomputeValues()
{
    const auto s = scaling();
    if (!s) {
        return std::unexpected(s.error());
    }
    const auto outOfNumbers = std::unexpected(Status::of(Status::Kind::outOfNumbers));
    double eng = 0;
    double ma = 0;
    qint64 raw = 0;
    if (source == Field::eng || source == Field::ma) {
        const auto typed = number(source);
        if (!typed) {
            return std::unexpected(typed.error());
        }
        eng = source == Field::eng ? *typed : s->engFromMa(*typed);
        ma = source == Field::ma ? *typed : s->maFromEng(*typed);
        const auto count = s->int16FromMa(ma);
        if (!count) {
            return outOfNumbers;
        }
        raw = *count;
    } else {
        const auto count = source == Field::int16 ? parseInt16(text(source)) : parseHex16(text(source));
        if (!count) {
            return std::unexpected(count.error());
        }
        raw = *count;
        ma = s->maFromInt16(raw);
        eng = s->engFromMa(ma);
    }
    if (!std::isfinite(eng) || !std::isfinite(ma)) {
        return outOfNumbers;
    }
    const std::array<std::pair<Field, QString>, 4> results{{
        {Field::eng, fmtNum(eng)},
        {Field::ma, fmtNum(ma)},
        {Field::int16, QString::number(raw)},
        {Field::hex16, hex16(raw)},
    }};
    for (const auto& [f, value] : results) {
        if (f != source) {
            put(f, value);
        }
    }
    status = s->outOfScale(ma, raw) ? Status::outOfScale(transducer, polarity) : Status{};
    return {};
}

std::optional<std::vector<TableRow>> Calc::table() const
{
    const auto r = range();
    if (!r) {
        return std::nullopt;
    }
    return analog::table(transducer, polarity, r->min, r->max);
}

QStringList analogHeaders()
{
    return {QStringLiteral("Ponto"), label(Field::eng), label(Field::ma), label(Field::int16), label(Field::hex16),
            QStringLiteral("SCADA")};
}

data::Rows analogRows(const Calc& c)
{
    const auto orNone = [](const std::optional<qint64>& v, auto text) { return v ? text(*v) : bitbyte::noValue; };
    std::vector<std::pair<std::optional<qint64>, QStringList>> rows;
    int k = 0;
    for (const TableRow& r : c.table().value_or(std::vector<TableRow>{})) {
        rows.emplace_back(r.int16, QStringList{
                                       QStringLiteral("%1%").arg(k++ * 25),
                                       fmt4(r.eng),
                                       fmt4(r.ma),
                                       orNone(r.int16, [](qint64 v) { return QString::number(v); }),
                                       orNone(r.int16, hex16),
                                       r.scadaEng ? fmt4(*r.scadaEng) : bitbyte::noValue,
                                   });
    }
    const auto current = c.status == Status{} ? c.int16() : std::nullopt;
    const auto range = c.range();
    if (current && range) {
        const qint64 raw = *current;
        const auto on = std::ranges::find_if(rows, [raw](const auto& row) { return row.first == raw; });
        if (on != rows.end()) {
            on->second[0] = QStringLiteral("%1 (%2)").arg(currentRow, on->second[0]);
        } else {
            const auto at = std::ranges::find_if_not(rows, [raw](const auto& row) { return row.first && *row.first < raw; });
            // The typed or computed value, cut to 4 decimals like the rest of the table.
            const auto value = [&c](Field f) {
                const auto n = c.number(f);
                return n ? fmt4(*n) : c.text(f);
            };
            rows.insert(at, {raw,
                             {currentRow, value(Field::eng), value(Field::ma),
                              // From the count, not the typed text ("1999", "0XFFFF", "+100").
                              QString::number(raw), hex16(raw), fmt4(engFromInt16(range->bias, range->scale, raw))}});
        }
    }
    data::Rows out;
    for (auto& row : rows) {
        out.append(std::move(row.second));
    }
    return out;
}

std::optional<QString> caption(const Calc& c)
{
    const auto range = c.range();
    if (!range) {
        return std::nullopt;
    }
    QString text = QStringLiteral("BIAS: %1   SCALE: %2").arg(fmtNum(range->bias), fmtNum(range->scale));
    // The pair is the calculator's own INT16 and Valor de ENG (0, not the SCADA -0.00152593).
    const auto raw = c.int16();
    const auto eng = c.number(Field::eng);
    if (raw && eng) {
        text += QStringLiteral("   (%1, %2)").arg(*raw).arg(fmtNum(*eng));
    }
    return text;
}

} // namespace analog
