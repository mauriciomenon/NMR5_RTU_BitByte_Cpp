#include "AnalogCalculator.h"

#include <QtMath>

#include <cmath>
#include <limits>

namespace {

AnalogResult errorResult(const QString& message)
{
    return {.ok = false, .error = message};
}

} // namespace

AnalogResult AnalogCalculator::calculate(
    double limInfValue,
    double limSupValue,
    double rangeInfValue,
    double rangeSupValue,
    double inputValue,
    AnalogInputMode inputMode)
{
    const double rangeSpan = rangeSupValue - rangeInfValue;
    const double currentSpan = limSupValue - limInfValue;
    if (qFuzzyIsNull(rangeSpan)) {
        return errorResult(QStringLiteral("Range superior deve ser diferente do inferior"));
    }
    if (qFuzzyIsNull(limSupValue)) {
        return errorResult(QStringLiteral("Limite superior deve ser diferente de zero"));
    }
    if (qFuzzyIsNull(currentSpan)) {
        return errorResult(QStringLiteral("Limites de corrente invalidos"));
    }

    const bool rawInput = inputMode == AnalogInputMode::RawInt16
        || inputMode == AnalogInputMode::RawHex16;
    // Negated form also rejects NaN before the cast to int below.
    if (rawInput && !(inputValue >= RawMin && inputValue <= RawMax && std::trunc(inputValue) == inputValue)) {
        return errorResult(QStringLiteral("INT16 deve ser um inteiro entre -32768 e 32767."));
    }

    // NMR5 SCADA: eng = BIAS + (SCALE - BIAS) * INT16 / 32767, so SCALE is the value at INT16 32767, not the slope.
    const double slope = (limSupValue * rangeSpan) / currentSpan;
    const double bias = rangeSupValue - slope;
    const double scale = bias + slope;
    // Original spreadsheet (Plan1 column C): positive counts INT(mA/20*32767), negative ROUNDDOWN(mA/20*32768).
    constexpr double negativeFullScale = -double(RawMin);

    double measuredValue = 0.0;
    double currentMa = 0.0;
    if (inputMode == AnalogInputMode::Measured) {
        measuredValue = inputValue;
        currentMa = ((measuredValue - rangeInfValue) * currentSpan / rangeSpan) + limInfValue;
    } else if (inputMode == AnalogInputMode::CurrentMa) {
        currentMa = inputValue;
        measuredValue = ((currentMa - limInfValue) * rangeSpan / currentSpan) + rangeInfValue;
    } else {
        // A count is what the SCADA reads, so the value is the SCADA formula; the current undoes the encoding
        // (-32768 is -20 mA). Both agree within one count.
        currentMa = inputValue * limSupValue / (inputValue < 0.0 ? negativeFullScale : RawMax);
        measuredValue = bias + (scale - bias) * inputValue / RawMax;
    }
    const double scaledRaw = std::trunc((currentMa / limSupValue) * (currentMa < 0.0 ? negativeFullScale : RawMax));
    // Huge ranges overflow to inf; report it instead of showing inf (same checks as the Python version).
    const struct {
        const char* name;
        double value;
    } outputs[] = {{"Corrente (mA)", currentMa}, {"Medido", measuredValue}, {"SCALE", scale}, {"BIAS", bias}};
    for (const auto& output : outputs) {
        if (!std::isfinite(output.value)) {
            return errorResult(QStringLiteral("%1: resultado fora da faixa numerica.").arg(QLatin1String(output.name)));
        }
    }
    if (!std::isfinite(scaledRaw)) {
        return errorResult(QStringLiteral("INT16: resultado fora da faixa numerica."));
    }
    // A typed raw is the result raw: recomputing it through doubles can lose one count.
    const int rawInt = rawInput
        ? static_cast<int>(inputValue)
        : static_cast<int>(qBound(
            static_cast<double>(std::numeric_limits<int>::min()),
            scaledRaw,
            static_cast<double>(std::numeric_limits<int>::max())));
    // Exact full-scale inputs can land one rounding step outside the limits.
    const double tolerance = std::abs(currentSpan) * 1e-9;
    const double currentLow = qMin(limInfValue, limSupValue) - tolerance;
    const double currentHigh = qMax(limInfValue, limSupValue) + tolerance;

    return {
        .ok = true,
        .measured = measuredValue,
        .current = currentMa,
        .bias = bias,
        .scale = scale,
        .rawInt = rawInt,
        .rangePercent = ((measuredValue - rangeInfValue) / rangeSpan) * 100.0,
        .rawPercent = (static_cast<double>(rawInt) / RawMax) * 100.0,
        // A bipolar transducer (negative lower limit) uses the whole INT16 range.
        .outOfScale = currentMa < currentLow || currentMa > currentHigh
            || rawInt < (limInfValue < 0.0 ? RawMin : 0) || rawInt > RawMax,
    };
}

AnalogRange AnalogCalculator::rangeFromBiasScale(double bias, double scale, double limInf, double limSup)
{
    if (qFuzzyIsNull(limSup)) {
        return {.ok = false, .error = QStringLiteral("Limite superior deve ser diferente de zero")};
    }
    if (bias == scale) {
        return {.ok = false, .error = QStringLiteral("SCALE deve ser diferente de BIAS")};
    }
    // BIAS is the value at 0 mA and SCALE the value at the upper limit, so the line is unique:
    // 4-20 mA gives min = (4*BIAS + SCALE)/5, 0-20 mA gives min = BIAS, -20..20 mA gives min = 2*BIAS - SCALE.
    const double rangeInf = bias + (scale - bias) * limInf / limSup;
    if (!std::isfinite(rangeInf)) {
        return {.ok = false, .error = QStringLiteral("Range inf: resultado fora da faixa numerica.")};
    }
    return {.ok = true, .rangeInf = rangeInf, .rangeSup = scale};
}
