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
// Range ends (or BIAS and SCALE) closer than this are the same value; also the residue of a sum, per unit of its first
// term.
constexpr double nearZero = 1e-12;
// A count this close to a whole one is that one: float noise, far below one digit of any field.
constexpr double countNoise = 1e-8;
// Below smallValue, 4 decimals would hide a table value: it keeps smallDigits significant digits.
constexpr double smallValue = 0.0001;
constexpr int smallDigits = 6;
// Axis values from here up are written whole.
constexpr double wholeAxis = 100000;

/// a + b, and 0 for the float residue of a sum that should cancel (-1.4e-17 for -0.2 + 0.2). Against `a`, never against
/// the range: a small end of a large range (0.0001 to 1000000000) is a real value.
double add(double a, double b)
{
    const double total = a + b;
    // "<", not "<=": an infinite sum (a BIAS of 309 digits) goes on to the limit message.
    return std::abs(total) < nearZero * std::abs(a) ? 0.0 : total;
}

bool pastLimit(double value)
{
    // Written this way round, a NaN is past the limit too.
    return !(std::abs(value) <= double(maxValue));
}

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
    // Each form directly: max minus the slope left a residue where BIAS is min or 0. SCALE is max itself.
    return {bipolar ? add(min, max) / 2.0 : lo > 0.0 ? add(5.0 * min, -max) / 4.0 : min, max};
}

double Scaling::maFromEng(double eng) const
{
    // The fraction of the range first: exactly 1 at max (x * 20 / x is not always 20, and lost one count).
    return add((eng - min) / (max - min) * (hi - lo), lo);
}

double Scaling::engFromMa(double ma) const
{
    return add((ma - lo) / (hi - lo) * (max - min), min);
}

std::optional<qint64> Scaling::int16FromMa(double ma) const
{
    const double count = ma / hi * factor(ma < 0.0);
    const double nearest = std::round(count);
    const double x = std::abs(count - nearest) <= countNoise ? nearest : std::trunc(count);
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

bool Scaling::maOutOfScale(double ma) const
{
    const double tol = std::abs(hi - lo) * 1e-9;
    return ma < lo - tol || ma > hi + tol;
}

bool Scaling::countOutOfScale(qint64 raw) const
{
    return raw < int16FromMa(lo).value_or(0) || raw > rawMax;
}

qint64 Scaling::rawLow() const
{
    return bipolar ? rawMin : 0;
}

std::pair<double, double> rangeFromBiasScale(Transducer t, Polarity p, double bias, double scale)
{
    if (p == Polarity::bipolar) {
        return {add(2.0 * bias, -scale), scale};
    }
    if (t == Transducer::ma4To20) {
        return {add(4.0 * bias, scale) / 5.0, scale};
    }
    return {bias, scale};
}

double engFromInt16(double bias, double scale, qint64 raw)
{
    return add((scale - bias) * double(raw) / double(rawMax), bias);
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
        const double eng = k == 4 ? max : add((max - min) * k / 4.0, min);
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

QString fmtNum(double x, int digits)
{
    // "-1.234500000e-05": the rounded digits and the exponent they are left with.
    const QString scientific = toChars(x, std::chars_format::scientific, digits - 1);
    const qsizetype e = scientific.indexOf(u'e');
    const int exponent = scientific.sliced(e + 1).toInt();
    if (exponent < digits) {
        return trimFixed(toChars(x, std::chars_format::fixed, digits - 1 - exponent));
    }
    // More whole digits than asked for: zeros after the rounded ones.
    return scientific.first(e).remove(u'.') + QString(exponent - digits + 1, u'0');
}

QString fmt4(double x)
{
    if (std::abs(x) < smallValue) {
        return fmtNum(x, smallDigits);
    }
    const QString s = fmtNum(x);
    const qsizetype point = s.indexOf(u'.');
    return point >= 0 && s.size() - point - 1 > 4 ? trimFixed(toChars(x, std::chars_format::fixed, 4)) : s;
}

QString fmtAxis(double x)
{
    return std::abs(x) >= wholeAxis ? toChars(x, std::chars_format::fixed, 0) : fmt4(fmtNum(x, smallDigits).toDouble());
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
    case Kind::pastLimit:
        return QStringLiteral("%1 fora de -%2 a %2.").arg(label(field)).arg(maxValue);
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
    const QString t = trimPy(text).toString().replace(u',', u'.');
    const auto [negative, body] = splitSign(t);
    const auto digits = std::ranges::count_if(body, isAsciiDigit);
    const auto dots = std::ranges::count_if(body, [](QChar c) { return c == u'.'; });
    if (digits == 0 || dots > 1 || digits + dots != body.size()) {
        return std::unexpected(Status::invalid(field));
    }
    // Qt's parser (always the C locale), as libc++ 19 has no std::from_chars of double. The digits are checked above,
    // so it only fails out of range: infinity when too large, 0 when too small, as the Python parser reads it.
    const double n = body.toDouble();
    if (!std::isfinite(n)) {
        return std::unexpected(Status::pastLimit(field));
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
    readRange(false);
    recompute();
}

QString Calc::faixa() const
{
    return QStringLiteral("%1 %2").arg(label(transducer), label(polarity));
}

std::optional<qint64> Calc::int16() const
{
    return m_point && fits16(m_point->raw) ? std::optional(m_point->raw) : std::nullopt;
}

Result<double> Calc::number(Field f) const
{
    if (const auto& exact = m_exact[std::size_t(f)]) {
        return *exact;
    }
    const auto typed = parseFiniteFloat(text(f), f);
    // BIAS and SCALE are checked by the range they give: BIAS alone goes past the limit in 4-20 mA.
    if (typed && f != Field::bias && f != Field::scale && pastLimit(*typed)) {
        return std::unexpected(Status::pastLimit(f));
    }
    return typed;
}

void Calc::edit(Field field, const QString& value)
{
    put(field, value);
    switch (field) {
    case Field::min:
    case Field::max:
        readRange(false);
        break;
    case Field::bias:
    case Field::scale:
        readRange(true);
        break;
    default:
        source = field;
        break;
    }
    recompute();
}

Result<Range> Calc::range() const
{
    return m_scaling.transform([](const Scaling& s) {
        const auto [bias, scale] = s.biasScale();
        return Range{.min = s.min, .max = s.max, .bias = bias, .scale = scale};
    });
}

void Calc::put(Field f, const QString& s)
{
    m_text[std::size_t(f)] = s;
    m_exact[std::size_t(f)].reset();
}

void Calc::write(Field f, double value)
{
    put(f, fmtNum(value));
    m_exact[std::size_t(f)] = value;
}

void Calc::writeRange(Field f, double value)
{
    const auto shown = number(f);
    if (!shown || *shown != value) {
        write(f, value);
    }
}

Result<std::pair<double, double>> Calc::typedRange(bool fromBias) const
{
    const auto first = number(fromBias ? Field::bias : Field::min);
    if (!first) {
        return std::unexpected(first.error());
    }
    const auto second = number(fromBias ? Field::scale : Field::max);
    if (!second) {
        return std::unexpected(second.error());
    }
    std::pair<double, double> ends{*first, *second};
    if (fromBias) {
        if (std::abs(*second - *first) <= nearZero) {
            return std::unexpected(Status::of(Status::Kind::sameBiasScale));
        }
        ends = rangeFromBiasScale(transducer, polarity, *first, *second);
        if (pastLimit(ends.second)) {
            return std::unexpected(Status::pastLimit(Field::max));
        }
        if (pastLimit(ends.first)) {
            return std::unexpected(Status::pastLimit(Field::min));
        }
    }
    if (std::abs(ends.second - ends.first) <= nearZero) {
        return std::unexpected(Status::of(Status::Kind::sameRange));
    }
    return ends;
}

void Calc::readRange(bool fromBias)
{
    m_scaling = typedRange(fromBias).transform(
        [this](const auto& ends) { return Scaling::of(transducer, polarity, ends.first, ends.second); });
    const auto r = range();
    if (!r) {
        return;
    }
    // The other two fields, written from the range.
    if (fromBias) {
        writeRange(Field::min, r->min);
        writeRange(Field::max, r->max);
    } else {
        writeRange(Field::bias, r->bias);
        writeRange(Field::scale, r->scale);
    }
}

Result<Point> Calc::typedPoint() const
{
    if (!m_scaling) {
        return std::unexpected(m_scaling.error());
    }
    if (source == Field::eng || source == Field::ma) {
        const auto typed = number(source);
        if (!typed) {
            return std::unexpected(typed.error());
        }
        const double eng = source == Field::eng ? *typed : m_scaling->engFromMa(*typed);
        const double ma = source == Field::ma ? *typed : m_scaling->maFromEng(*typed);
        const auto raw = m_scaling->int16FromMa(ma);
        if (!raw) {
            return std::unexpected(Status::of(Status::Kind::outOfNumbers));
        }
        return Point{.eng = eng, .ma = ma, .raw = *raw};
    }
    // The typed count is the result; the float round trip can truncate to raw-1.
    const auto raw = source == Field::int16 ? parseInt16(text(source)) : parseHex16(text(source));
    if (!raw) {
        return std::unexpected(raw.error());
    }
    const double ma = m_scaling->maFromInt16(*raw);
    return Point{.eng = m_scaling->engFromMa(ma), .ma = ma, .raw = *raw};
}

void Calc::recompute()
{
    const auto point = typedPoint();
    m_point.reset();
    if (!point) {
        status = point.error();
        return;
    }
    m_point = *point;
    if (source != Field::eng) {
        write(Field::eng, point->eng);
    }
    if (source != Field::ma) {
        write(Field::ma, point->ma);
    }
    if (source != Field::int16) {
        put(Field::int16, QString::number(point->raw));
    }
    if (source != Field::hex16) {
        put(Field::hex16, hex16(point->raw));
    }
    const bool count = source == Field::int16 || source == Field::hex16;
    const bool outside = count ? m_scaling->countOutOfScale(point->raw) : m_scaling->maOutOfScale(point->ma);
    status = outside ? Status::outOfScale(transducer, polarity) : Status{};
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
            rows.insert(at, {raw,
                             {currentRow, fmt4(c.point()->eng), fmt4(c.point()->ma), QString::number(raw), hex16(raw),
                              fmt4(engFromInt16(range->bias, range->scale, raw))}});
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
    if (const auto raw = c.int16()) {
        text += QStringLiteral("   (%1, %2)").arg(*raw).arg(fmt4(c.point()->eng));
    }
    return text;
}

} // namespace analog
