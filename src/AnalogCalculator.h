#pragma once

#include <QString>

struct AnalogResult {
    bool ok = false;
    QString error;
    double measured = 0.0;
    double current = 0.0;
    double bias = 0.0;
    double scale = 0.0;
    int rawInt = 0;
    double rangePercent = 0.0;
    double rawPercent = 0.0;
    bool outOfScale = false;
};

struct AnalogRange {
    bool ok = false;
    QString error;
    double rangeInf = 0.0;
    double rangeSup = 0.0;
};

enum class AnalogInputMode {
    Measured,
    CurrentMa,
    RawInt16,
    RawHex16,
};

class AnalogCalculator final {
public:
    static constexpr int RawMax = 32767;
    static constexpr int RawMin = -32768;

    [[nodiscard]] static AnalogResult calculate(
        double limInf,
        double limSup,
        double rangeInf,
        double rangeSup,
        double inputValue,
        AnalogInputMode inputMode,
        bool bipolar = false);

    // Inverse path: engineering range from BIAS and SCALE (read from the SCADA database) for a known transducer.
    [[nodiscard]] static AnalogRange rangeFromBiasScale(double bias, double scale, double limInf, double limSup);
};
