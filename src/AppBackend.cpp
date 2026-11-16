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

    if (inputMode == AnalogModeId::measured || inputMode == AnalogModeId::currentMa) {
        parsed.mode = inputMode == AnalogModeId::measured ? AnalogInputMode::Measured : AnalogInputMode::CurrentMa;
        parsed.inputValue = parseDecimal(value, QStringLiteral("Valor"), &ok, &parsed.error);
    } else if (inputMode == AnalogModeId::rawHex16) {
        parsed.mode = AnalogInputMode::RawHex16;
        parsed.inputValue = parseHex16ToInt(value, &ok);
        parsed.error = ok ? QString() : hex16Message;
    } else if (inputMode == AnalogModeId::rawInt16) {
        parsed.mode = AnalogInputMode::RawInt16;
        const QString text = InputText::clean(value, InputText::Integer, &ok);
        parsed.inputValue = ok ? static_cast<double>(text.toLongLong(&ok)) : 0.0;
        parsed.error = ok ? QString() : int16Message;
    } else {
        parsed.error = QStringLiteral("Modo analogico invalido.");
        return parsed;
    }
    parsed.ok = ok;
    return parsed;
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
        {QStringLiteral("display"), result.message.isEmpty()
            ? QString::number(result.value)
            : QStringLiteral("%1 (%2)").arg(result.value).arg(result.message)},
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

    // Shown text, as in the Java and Python apps: "%.6g" for the values, "%.4g mA | %.1f% range | %.1f% raw"
    // for the status line, with "FORA ESCALA | " in front when the reading is out of scale.
    const auto g6 = [](double value) { return QString::number(value, 'g', 6); };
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

QString AppBackend::savedTheme() const
{
    // QSettings names come from the application (NMR5 / NMR5 RTU, set in main.cpp).
    return QSettings().value(QStringLiteral("theme"), QStringLiteral("gruvbox")).toString();
}

void AppBackend::saveTheme(const QString& name) const
{
    QSettings().setValue(QStringLiteral("theme"), name);
}
