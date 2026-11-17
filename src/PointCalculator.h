#pragma once

#include <QString>

// The window shows "<title>: <message>" when message is not empty. Titles: "Resultado", "Aviso", "Erro".
struct PointResult {
    bool ok = false;
    int value = -1;
    QString message;
    QString title = QStringLiteral("Resultado");
};

class PointCalculator final {
public:
    [[nodiscard]] static PointResult bitbyteFromPtno(const QString& value);
    [[nodiscard]] static PointResult ptnoFromBitbyte(const QString& value);

private:
    [[nodiscard]] static int parseInteger(const QString& value, bool* ok);
    [[nodiscard]] static int bitbyteFromPtnoValue(int ptno);
    [[nodiscard]] static int ptnoFromBitbyteValue(int bitbyte);
    [[nodiscard]] static PointResult invalid();
};
