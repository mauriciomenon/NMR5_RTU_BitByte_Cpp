#pragma once

// NMR5 analog calculator (Rust analog.rs).
//
// SCADA NMR5 rule (spreadsheet "Escala de conversao entre a UTR e o SCADA", Plan1):
//   eng = BIAS + (SCALE - BIAS) * INT16 / 32767, SCALE = engineering value at INT16 32767.
//   4-20 mA: BIAS = (5*min - max) / 4, SCALE = max.   0-20 mA: BIAS = min, SCALE = max.
//   Bipolar (always 0-20 type, -20..+20 mA): min = value at -20 mA, BIAS = value at 0 mA, SCALE = max.
// Same formulas, term by term, as the Rust and Web versions, so the 5 apps give the same numbers.

#include "data.h"

#include <QString>
#include <QStringView>

#include <array>
#include <expected>
#include <optional>
#include <utility>
#include <vector>

namespace analog {

inline constexpr qint64 rawMin = -32768;
inline constexpr qint64 rawMax = 32767;
/// Largest range end, engineering value or current (either sign): far above any point of the database (100000), low
/// enough for every result to be a finite number that the fields write in full.
inline constexpr qint64 maxValue = 1'000'000'000;
/// Significant digits of a field.
inline constexpr int fieldDigits = 10;

enum class Transducer { ma0To20, ma4To20 };
enum class Polarity { unipolar, bipolar };

[[nodiscard]] QString label(Transducer t);
[[nodiscard]] QString label(Polarity p);

/// Engineering range [min, max] over the transducer current range [lo, hi] mA.
struct Scaling {
    double lo = 0;
    double hi = 20;
    double min = 0;
    double max = 0;
    bool bipolar = false;

    /// Bipolar is always -20..+20 mA (the 4-20 choice is not used with it).
    [[nodiscard]] static Scaling of(Transducer t, Polarity p, double min, double max);
    /// (BIAS, SCALE): BIAS is the value at INT16 0 (0 mA), SCALE the value at INT16 32767 (20 mA), Range sup itself.
    [[nodiscard]] std::pair<double, double> biasScale() const;
    [[nodiscard]] double maFromEng(double eng) const;
    [[nodiscard]] double engFromMa(double ma) const;
    /// Spreadsheet: mA > 0 -> INT(mA/20*32767); bipolar mA < 0 -> ROUNDDOWN(mA/20*32768). Not limited to 16 bits (see
    /// fits16); nullopt past 64 bits (a cast would show a wrong count).
    [[nodiscard]] std::optional<qint64> int16FromMa(double ma) const;
    [[nodiscard]] double maFromInt16(qint64 raw) const;
    /// Outside the transducer current range.
    [[nodiscard]] bool maOutOfScale(double ma) const;
    /// Outside the counts the RTU sends: from the count of the low current, cut to a whole one (6553 at 4 mA, which
    /// goes back to 3.99976 mA), to rawMax.
    [[nodiscard]] bool countOutOfScale(qint64 raw) const;
    /// Lowest INT16 the RTU sends for this transducer: -32768 bipolar, 0 unipolar.
    [[nodiscard]] qint64 rawLow() const;

private:
    [[nodiscard]] double factor(bool negative) const;
};

/// (min, max) from BIAS and SCALE read from the database; unique only with the transducer chosen.
[[nodiscard]] std::pair<double, double> rangeFromBiasScale(Transducer t, Polarity p, double bias, double scale);
/// What the SCADA shows for a raw count (spreadsheet column I).
[[nodiscard]] double engFromInt16(double bias, double scale, qint64 raw);
[[nodiscard]] bool fits16(qint64 raw);
/// "0x%04x" of a 16-bit count; "--" outside 16 bits (a masked hex would look like a valid reading).
[[nodiscard]] QString hex16(qint64 raw);

/// One row of the 5-point table: UTR side (eng, mA, INT16) and the SCADA engineering value.
struct TableRow {
    double eng = 0;
    double ma = 0;
    std::optional<qint64> int16;
    std::optional<double> scadaEng;
    bool operator==(const TableRow&) const = default;
};

/// The 5 points of Plan1 rows 12-16: min, 25%, 50%, 75%, max.
[[nodiscard]] std::vector<TableRow> table(Transducer t, Polarity p, double min, double max);

/// Field text: `digits` significant digits, never with an exponent (a field does not read one back) nor as "-0".
[[nodiscard]] QString fmtNum(double x, int digits = fieldDigits);
/// Table and chart text of the Pontos Analógicos tab: fmtNum with at most 4 decimal places; a value they would hide
/// keeps 6 significant digits.
[[nodiscard]] QString fmt4(double x);
/// Chart axis text, short enough for the room left of the plot: a whole number from 100000 up, else at most 6
/// significant digits and 4 decimal places.
[[nodiscard]] QString fmtAxis(double x);

/// Python str.strip(): Unicode whitespace plus the ASCII separators 0x1C-0x1F.
[[nodiscard]] QStringView trimPy(QStringView s);

enum class Field { min, max, bias, scale, eng, ma, int16, hex16 };
inline constexpr std::array<Field, 8> fields{Field::min, Field::max, Field::bias, Field::scale,
                                             Field::eng, Field::ma,  Field::int16, Field::hex16};
/// What the screen calls the field, also in its error messages (one place).
[[nodiscard]] QString label(Field f);

/// Every message of the calculator's status line and of the chart, defined once; text() is what the screen shows.
struct Status {
    enum class Kind {
        inScale,
        outOfScale,
        invalid,
        /// A number past maxValue.
        pastLimit,
        int16Range,
        hex16Range,
        sameRange,
        sameBiasScale,
        outOfNumbers,
        /// In place of the chart while the range is invalid.
        invalidScale,
    };
    Kind kind = Kind::inScale;
    /// The field of `invalid` and `pastLimit`.
    Field field = Field::eng;
    /// The range form of `outOfScale`.
    Transducer transducer = Transducer::ma4To20;
    Polarity polarity = Polarity::unipolar;

    [[nodiscard]] static Status of(Kind kind) { return {.kind = kind}; }
    [[nodiscard]] static Status invalid(Field f) { return {.kind = Kind::invalid, .field = f}; }
    [[nodiscard]] static Status pastLimit(Field f) { return {.kind = Kind::pastLimit, .field = f}; }
    [[nodiscard]] static Status outOfScale(Transducer t, Polarity p)
    {
        return {.kind = Kind::outOfScale, .transducer = t, .polarity = p};
    }
    [[nodiscard]] QString text() const;
    bool operator==(const Status&) const = default;
};

template <typename T>
using Result = std::expected<T, Status>;

/// Decimal number typed in `field`; the comma is a decimal point (operators type PT-BR numbers).
[[nodiscard]] Result<double> parseFiniteFloat(QStringView text, Field field);
[[nodiscard]] Result<qint64> parseInt16(QStringView text);
/// 0x0000..0xffff, read as two's complement 16 bits.
[[nodiscard]] Result<qint64> parseHex16(QStringView text);

/// (min, max, BIAS, SCALE) of a valid range.
struct Range {
    double min = 0;
    double max = 0;
    double bias = 0;
    double scale = 0;
};

/// The calculator value: engineering value, current and count (not limited to 16 bits).
struct Point {
    double eng = 0;
    double ma = 0;
    qint64 raw = 0;
};

/// Calculator state: any field recalculates the others, nothing typed is erased. The app never reads its own rounded
/// text: the exact number behind each text it wrote is kept.
class Calc {
public:
    Calc();

    Transducer transducer = Transducer::ma4To20;
    Polarity polarity = Polarity::unipolar;
    /// The value field (eng, mA, INT16 or HEX16) the others are computed from.
    Field source = Field::eng;
    Status status;

    [[nodiscard]] const QString& text(Field f) const { return m_text[std::size_t(f)]; }
    /// 4-20 mA has no bipolar form: choosing it while Bipolar switches to Unipolar.
    void setTransducer(Transducer t);
    /// Bipolar is -20..+20 mA: choosing it forces the 0-20 mA transducer.
    void setPolarity(Polarity p);
    /// "4-20 mA Unipolar": the range form on screen.
    [[nodiscard]] QString faixa() const;
    /// The calculator value, or nullopt while the value typed or the range is invalid.
    [[nodiscard]] const std::optional<Point>& point() const { return m_point; }
    /// INT16 of the calculator value, or nullopt without a value or past 16 bits.
    [[nodiscard]] std::optional<qint64> int16() const;
    /// Value of a decimal field, or the status of its error.
    [[nodiscard]] Result<double> number(Field f) const;
    /// The user typed `text` in `field`: keep it and recompute what depends on it.
    void edit(Field field, const QString& text);
    /// The range in use, or its error, which stays until a range field makes the range valid again.
    [[nodiscard]] const Result<Scaling>& scaling() const { return m_scaling; }
    [[nodiscard]] Result<Range> range() const;
    [[nodiscard]] std::optional<std::vector<TableRow>> table() const;

private:
    void put(Field f, const QString& s);
    /// A result in its field, with the exact number.
    void write(Field f, double value);
    /// write, except in a field that already has this value: editing BIAS does not rewrite the max typed.
    void writeRange(Field f, double value);
    void choose(Transducer t, Polarity p);
    /// (min, max) from BIAS and SCALE or as typed.
    [[nodiscard]] Result<std::pair<double, double>> typedRange(bool fromBias) const;
    void readRange(bool fromBias);
    [[nodiscard]] Result<Point> typedPoint() const;
    void recompute();

    std::array<QString, 8> m_text;
    std::array<std::optional<double>, 8> m_exact;
    Result<Scaling> m_scaling;
    std::optional<Point> m_point;
};

/// Columns of the calculator table: the value fields between the point and what the SCADA shows.
[[nodiscard]] QStringList analogHeaders();
/// Label of the calculator's own row in its table.
inline const QString currentRow = QStringLiteral("Atual");
/// The 5 points (0% to 100% of the range) and the value of the calculator (currentRow), in INT16 order. A current
/// value on one of the points marks that row instead of repeating it.
[[nodiscard]] data::Rows analogRows(const Calc& c);
/// Line under the small chart: "BIAS: b   SCALE: s   (INT16, Valor de ENG)", BIAS and SCALE in the number format of
/// the fields, the value in the one of the table; without the point while the value is invalid; nullopt when the scale
/// is invalid (the chart says so).
[[nodiscard]] std::optional<QString> caption(const Calc& c);

} // namespace analog
