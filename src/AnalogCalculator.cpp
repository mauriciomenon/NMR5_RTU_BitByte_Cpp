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
    AnalogInputMode inputMode,
    bool bipolar)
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
    if (bipolar && !(limSupValue > 0.0 && qFuzzyIsNull(limInfValue + limSupValue))) {
        return errorResult(QStringLiteral("Faixa bipolar: limites de corrente devem ser simetricos (ex.: -20 e 20 mA)."));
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
    // INT16 32767 is the upper current limit, so SCALE is Range sup itself; BIAS + slope lost it on extreme ranges.
    const double scale = rangeSupValue;
    // Original spreadsheet (Plan1 column C): positive counts INT(mA/20*32767); bipolar negative counts
    // ROUNDDOWN(mA/20*32768), so -20 mA is -32768. Unipolar keeps 32767 on both sides (negative is out of scale).
    const auto fullScale = [bipolar](double value) { return bipolar && value < 0.0 ? -double(RawMin) : double(RawMax); };

    double measuredValue = 0.0;
    double currentMa = 0.0;
    if (inputMode == AnalogInputMode::Measured) {
        measuredValue = inputValue;
        currentMa = ((measuredValue - rangeInfValue) * currentSpan / rangeSpan) + limInfValue;
    } else {
        // A typed count goes back through the same encoding; for counts >= 0 this equals the SCADA formula.
        currentMa = inputMode == AnalogInputMode::CurrentMa ? inputValue : inputValue * limSupValue / fullScale(inputValue);
        measuredValue = ((currentMa - limInfValue) * rangeSpan / currentSpan) + rangeInfValue;
    }
    const double scaledRaw = std::trunc((currentMa / limSupValue) * fullScale(currentMa));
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
        .rawPercent = (static_cast<double>(rawInt) / fullScale(rawInt)) * 100.0,
        // Bipolar uses the whole INT16 range.
        .outOfScale = currentMa < currentLow || currentMa > currentHigh
            || rawInt < (bipolar ? RawMin : 0) || rawInt > RawMax,
    };
}

AnalogRange AnalogCalculator::rangeFromBiasScale(double bias, double scale, double limInf, double limSup)
{
    if (qFuzzyIsNull(limSup)) {
        return {.ok = false, .error = QStringLiteral("Limite superior deve ser diferente de zero")};
    }
    // BIAS is the value at 0 mA and SCALE the value at the upper limit, so the line is unique:
    // 4-20 mA gives min = (4*BIAS + SCALE)/5, 0-20 mA gives min = BIAS, -20..20 mA gives min = 2*BIAS - SCALE.
    const double rangeInf = bias + (scale - bias) * limInf / limSup;
    if (!std::isfinite(rangeInf)) {
        return {.ok = false, .error = QStringLiteral("Range inf: resultado fora da faixa numerica.")};
    }
    return {.ok = true, .rangeInf = rangeInf, .rangeSup = scale};
}
