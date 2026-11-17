#include "AppBackend.h"

#include "AnalogCalculator.h"
#include "InputText.h"
#include "PointCalculator.h"

#include <QSettings>

#include <cmath>

namespace {

struct ParsedAnalogInput {
    bool ok = false;
    QString error;
    double limInf = 0.0;
    double limSup = 0.0;
    double rangeInf = 0.0;
    double rangeSup = 0.0;
    double inputValue = 0.0;
    AnalogInputMode mode = AnalogInputMode::Measured;
};

namespace AnalogModeId {
const QString measured = QStringLiteral("measured");
const QString currentMa = QStringLiteral("current_ma");
const QString rawInt16 = QStringLiteral("raw_int16");
const QString rawHex16 = QStringLiteral("raw_hex16");
} // namespace AnalogModeId

// Messages of the Java and Python apps (same text in the three).
const QString int16Message = QStringLiteral("INT16 deve ser um inteiro entre -32768 e 32767.");
const QString hex16Message = QStringLiteral("HEX16 deve estar entre 0x0000 e 0xffff.");

// On failure *ok is false and *error names the field: "<field>: valor numerico invalido." or, for a number
// too big for a double ("1" and 400 zeros), "<field>: valor deve ser um numero finito.".
double parseDecimal(const QString& value, const QString& field, bool* ok, QString* error)
{
    QString text = InputText::clean(value, InputText::Decimal, ok);
    double parsed = 0.0;
    if (*ok) {
        if (text.contains(QLatin1Char(',')) && !text.contains(QLatin1Char('.'))) {
            text.replace(QLatin1Char(','), QLatin1Char('.'));
        }
        parsed = text.toDouble(ok);
    }
    if (std::isinf(parsed)) {
        *ok = false;
        *error = field + QStringLiteral(": valor deve ser um numero finito.");
    } else if (!*ok) {
        *error = field + QStringLiteral(": valor numerico invalido.");
    }
    return parsed;
}

int parseHex16ToInt(const QString& value, bool* ok)
{
    QString text = InputText::clean(value, InputText::Hex, ok).toLower();
    if (!*ok) {
        return 0;
    }
    // Grammar (same in the Java and Python apps): [+-] [0x] hex digits.
    const bool negative = text.startsWith(QLatin1Char('-'));
    if (negative || text.startsWith(QLatin1Char('+'))) {
        text.remove(0, 1);
    }
    if (text.startsWith(QStringLiteral("0x"))) {
        text.remove(0, 2);
    }
    // toLongLong would take a second sign or prefix here ("0x+ff", "0x0x10").
    text = InputText::clean(text, QLatin1StringView("0123456789abcdef"), ok);
    if (!*ok) {
        return 0;
    }
    qlonglong rawValue = text.toLongLong(ok, 16);
    if (!*ok) {
        return 0;
    }
    if (negative) {
        rawValue = -rawValue;
    }
    if (rawValue < 0 || rawValue > 0xFFFF) {
        *ok = false;
        return 0;
    }
    if (rawValue > AnalogCalculator::RawMax) {
        return static_cast<int>(rawValue - 0x10000);
    }
    return static_cast<int>(rawValue);
}

QString formatRawHex(int rawInt)
{
    // Outside int16 a masked hex would look like a valid reading (same rule as the Python version).
    if (rawInt < -32768 || rawInt > 32767) {
        return QStringLiteral("--");
    }
    return QStringLiteral("0x%1").arg(rawInt & 0xFFFF, 4, 16, QLatin1Char('0'));
}

void parseAnalogValue(const QString& value, const QString& inputMode, ParsedAnalogInput* parsed);

ParsedAnalogInput parseAnalogInput(
    const QString& limInf,
    const QString& limSup,
    const QString& rangeInf,
    const QString& rangeSup,
    const QString& value,
    const QString& inputMode)
{
    ParsedAnalogInput parsed;
    bool ok = false;
    // Field names as in the Java and Python apps.
    parsed.limInf = parseDecimal(limInf, QStringLiteral("Limite inferior"), &ok, &parsed.error);
    if (ok) {
        parsed.limSup = parseDecimal(limSup, QStringLiteral("Limite superior"), &ok, &parsed.error);
    }
    if (ok) {
        parsed.rangeInf = parseDecimal(rangeInf, QStringLiteral("Range inf"), &ok, &parsed.error);
    }
    if (ok) {
        parsed.rangeSup = parseDecimal(rangeSup, QStringLiteral("Range sup"), &ok, &parsed.error);
    }
    if (!ok) {
        return parsed;
    }
    parseAnalogValue(value, inputMode, &parsed);
    return parsed;
}

// Value field of the calculator in the given mode; sets parsed->ok and parsed->error.
void parseAnalogValue(const QString& value, const QString& inputMode, ParsedAnalogInput* parsed)
{
    bool ok = false;
    if (inputMode == AnalogModeId::measured || inputMode == AnalogModeId::currentMa) {
        parsed->mode = inputMode == AnalogModeId::measured ? AnalogInputMode::Measured : AnalogInputMode::CurrentMa;
        parsed->inputValue = parseDecimal(value, QStringLiteral("Valor"), &ok, &parsed->error);
    } else if (inputMode == AnalogModeId::rawHex16) {
        parsed->mode = AnalogInputMode::RawHex16;
        parsed->inputValue = parseHex16ToInt(value, &ok);
        parsed->error = ok ? QString() : hex16Message;
    } else if (inputMode == AnalogModeId::rawInt16) {
        parsed->mode = AnalogInputMode::RawInt16;
        const QString text = InputText::clean(value, InputText::Integer, &ok);
        parsed->inputValue = ok ? static_cast<double>(text.toLongLong(&ok)) : 0.0;
        parsed->error = ok ? QString() : int16Message;
    } else {
        parsed->error = QStringLiteral("Modo analogico invalido.");
        ok = false;
    }
    parsed->ok = ok;
}

QString g6(double value)
{
    return QString::number(value, 'g', 6);
}

// Shown text, as in the Java and Python apps: "%.6g" for the values, "%.4g mA | %.1f% range | %.1f% raw"
// for the status line, with "FORA ESCALA | " in front when the reading is out of scale.
QVariantMap analogResultMap(const AnalogResult& result)
{
    const QString status = QStringLiteral("%1 mA | %2% range | %3% raw")
        .arg(QString::number(result.current, 'g', 4), QString::number(result.rangePercent, 'f', 1),
            QString::number(result.rawPercent, 'f', 1));
    return {
        {QStringLiteral("ok"), true},
        {QStringLiteral("measuredText"), g6(result.measured)},
        {QStringLiteral("currentText"), g6(result.current)},
        {QStringLiteral("biasText"), g6(result.bias)},
        {QStringLiteral("scaleText"), g6(result.scale)},
        {QStringLiteral("status"), result.outOfScale ? QStringLiteral("FORA ESCALA | ") + status : status},
        {QStringLiteral("measured"), result.measured},
        {QStringLiteral("current"), result.current},
        {QStringLiteral("bias"), result.bias},
        {QStringLiteral("scale"), result.scale},
        {QStringLiteral("rawInt"), result.rawInt},
        {QStringLiteral("rawHex"), formatRawHex(result.rawInt)},
        {QStringLiteral("rangePercent"), result.rangePercent},
        {QStringLiteral("rawPercent"), result.rawPercent},
        {QStringLiteral("outOfScale"), result.outOfScale},
    };
}

} // namespace

AppBackend::AppBackend(QObject* parent)
    : QObject(parent)
{
}

QString AppBackend::analogModeMeasured() const
{
    return AnalogModeId::measured;
}

QVariantList AppBackend::analogModeOptions() const
{
    return {
        QVariantMap{{QStringLiteral("label"), QStringLiteral("Medido")}, {QStringLiteral("mode"), AnalogModeId::measured}},
        QVariantMap{{QStringLiteral("label"), QStringLiteral("mA")}, {QStringLiteral("mode"), AnalogModeId::currentMa}},
        QVariantMap{{QStringLiteral("label"), QStringLiteral("INT16")}, {QStringLiteral("mode"), AnalogModeId::rawInt16}},
        QVariantMap{{QStringLiteral("label"), QStringLiteral("HEX16")}, {QStringLiteral("mode"), AnalogModeId::rawHex16}},
    };
}

QVariantMap AppBackend::makeError(const QString& message)
{
    return {
        {QStringLiteral("ok"), false},
        {QStringLiteral("message"), message},
    };
}

QVariantMap AppBackend::pointResultMap(const PointResult& result)
{
    if (!result.ok) {
        return makeError(result.message);
    }
    return {
        {QStringLiteral("ok"), true},
        {QStringLiteral("value"), result.value},
        {QStringLiteral("message"), result.message},
        // Line shown under the result. "With/without timestamp" comes only from the address block.
        {QStringLiteral("note"), result.message.contains(QStringLiteral("timestamp"))
            ? result.message + QStringLiteral(" (pelo bloco do endereco; o tipo de SOE real esta no banco, SOETYP)")
            : result.message},
    };
}

QVariantMap AppBackend::bitbyteFromPtno(const QString& value) const
{
    return pointResultMap(PointCalculator::bitbyteFromPtno(value));
}

QVariantMap AppBackend::ptnoFromBitbyte(const QString& value) const
{
    return pointResultMap(PointCalculator::ptnoFromBitbyte(value));
}

QVariantMap AppBackend::calculateAnalog(
    const QString& limInf,
    const QString& limSup,
    const QString& rangeInf,
    const QString& rangeSup,
    const QString& value,
    const QString& inputMode) const
{
    const ParsedAnalogInput parsed = parseAnalogInput(
        limInf, limSup, rangeInf, rangeSup, value, inputMode);
    if (!parsed.ok) {
        return makeError(parsed.error);
    }

    const auto result = AnalogCalculator::calculate(
        parsed.limInf,
        parsed.limSup,
        parsed.rangeInf,
        parsed.rangeSup,
        parsed.inputValue,
        parsed.mode);
    if (!result.ok) {
        return makeError(result.error);
    }
    return analogResultMap(result);
}

QString AppBackend::transducerFor(const QString& limInf, const QString& limSup, const QString& polarity) const
{
    bool ok = false;
    QString error;
    const double low = parseDecimal(limInf, QStringLiteral("Limite inferior"), &ok, &error);
    const double high = ok ? parseDecimal(limSup, QStringLiteral("Limite superior"), &ok, &error) : 0.0;
    if (!ok || high != 20.0) {
        return QStringLiteral("outro");
    }
    if (polarity == QStringLiteral("bipolar")) {
        return low == -20.0 ? QStringLiteral("0-20") : QStringLiteral("outro");
    }
    return low == 4.0 ? QStringLiteral("4-20") : low == 0.0 ? QStringLiteral("0-20") : QStringLiteral("outro");
}

QVariantMap AppBackend::analogUpdate(
    const QString& transducer,
    const QString& polarity,
    const QString& limInf,
    const QString& limSup,
    const QString& rangeInf,
    const QString& rangeSup,
    const QString& bias,
    const QString& scale,
    const QString& edited,
    const QString& valueMode,
    const QString& value) const
{
    const bool bipolar = polarity == QStringLiteral("bipolar");
    if (!bipolar && polarity != QStringLiteral("unipolar")) {
        return makeError(QStringLiteral("Faixa invalida (unipolar ou bipolar)."));
    }
    if (transducer != QStringLiteral("0-20") && transducer != QStringLiteral("4-20") && transducer != QStringLiteral("outro")) {
        return makeError(QStringLiteral("Transdutor invalido."));
    }

    ParsedAnalogInput parsed;
    bool ok = false;
    parsed.limInf = parseDecimal(limInf, QStringLiteral("Limite inferior"), &ok, &parsed.error);
    if (ok) {
        parsed.limSup = parseDecimal(limSup, QStringLiteral("Limite superior"), &ok, &parsed.error);
    }
    if (!ok) {
        return makeError(parsed.error);
    }
    const bool fromBiasScale = edited == QStringLiteral("bias_scale");
    if (fromBiasScale) {
        const double biasValue = parseDecimal(bias, QStringLiteral("BIAS"), &ok, &parsed.error);
        const double scaleValue = ok ? parseDecimal(scale, QStringLiteral("SCALE"), &ok, &parsed.error) : 0.0;
        if (!ok) {
            return makeError(parsed.error);
        }
        // Unique only for a known transducer: with typed limits the same BIAS/SCALE fit many current ranges.
        if (!bipolar && transducer == QStringLiteral("outro")) {
            return makeError(QStringLiteral("BIAS/SCALE -> Range so com transdutor 4-20 ou 0-20 mA escolhido."));
        }
        const double low = bipolar ? -20.0 : (transducer == QStringLiteral("4-20") ? 4.0 : 0.0);
        const AnalogRange range = AnalogCalculator::rangeFromBiasScale(biasValue, scaleValue, low, 20.0);
        if (!range.ok) {
            return makeError(range.error);
        }
        parsed.rangeInf = range.rangeInf;
        parsed.rangeSup = range.rangeSup;
    } else {
        parsed.rangeInf = parseDecimal(rangeInf, QStringLiteral("Range inf"), &ok, &parsed.error);
        if (ok) {
            parsed.rangeSup = parseDecimal(rangeSup, QStringLiteral("Range sup"), &ok, &parsed.error);
        }
        if (!ok) {
            return makeError(parsed.error);
        }
    }
    parseAnalogValue(value, valueMode, &parsed);
    if (!parsed.ok) {
        return makeError(parsed.error);
    }

    const AnalogResult result = AnalogCalculator::calculate(
        parsed.limInf, parsed.limSup, parsed.rangeInf, parsed.rangeSup, parsed.inputValue, parsed.mode, bipolar);
    if (!result.ok) {
        return makeError(result.error);
    }
    QVariantMap map = analogResultMap(result);
    // A range derived from BIAS/SCALE keeps 10 digits, so the next edit does not drift (same as the Web app).
    map.insert(QStringLiteral("rangeInfText"), QString::number(parsed.rangeInf, 'g', 10));
    map.insert(QStringLiteral("rangeSupText"), QString::number(parsed.rangeSup, 'g', 10));
    map.insert(QStringLiteral("rangeInf"), parsed.rangeInf);
    map.insert(QStringLiteral("rangeSup"), parsed.rangeSup);
    map.insert(QStringLiteral("limInf"), parsed.limInf);
    map.insert(QStringLiteral("limSup"), parsed.limSup);
    map.insert(QStringLiteral("rawMin"), bipolar ? AnalogCalculator::RawMin : 0);
    map.insert(QStringLiteral("rawIntText"), formatRawHex(result.rawInt) == QStringLiteral("--")
            ? QStringLiteral("--") : QString::number(result.rawInt));

    // Five points of the spreadsheet table (Plan1 rows 12-16): min, 25%, 50%, 75%, max of the range. Bipolar
    // with a range symmetric around BIAS gives -max, -50%, BIAS, +50%, max as in the spreadsheet.
    QVariantList points;
    for (int step = 0; step <= 4; ++step) {
        const double eng = step == 4 ? parsed.rangeSup : parsed.rangeInf + (parsed.rangeSup - parsed.rangeInf) * step / 4.0;
        const AnalogResult point = AnalogCalculator::calculate(
            parsed.limInf, parsed.limSup, parsed.rangeInf, parsed.rangeSup, eng, AnalogInputMode::Measured, bipolar);
        // What the SCADA shows for that count: eng = BIAS + (SCALE - BIAS) * INT16 / 32767.
        const double scada = point.bias + (point.scale - point.bias) * point.rawInt / AnalogCalculator::RawMax;
        points.append(QVariantMap{
            {QStringLiteral("eng"), eng},
            {QStringLiteral("engText"), g6(eng)},
            {QStringLiteral("ma"), point.current},
            {QStringLiteral("maText"), g6(point.current)},
            {QStringLiteral("raw"), point.rawInt},
            {QStringLiteral("hex"), formatRawHex(point.rawInt)},
            {QStringLiteral("scada"), scada},
            {QStringLiteral("scadaText"), g6(scada)},
        });
    }
    map.insert(QStringLiteral("points"), points);
    return map;
}

QString AppBackend::savedTheme() const
{
    // QSettings names come from the application (NMR5 / NMR5 RTU, set in main.cpp).
    return QSettings().value(QStringLiteral("theme"), QStringLiteral("gruvbox")).toString();
}

void AppBackend::saveTheme(const QString& name) const
{
    QSettings().setValue(QStringLiteral("theme"), name);
}
