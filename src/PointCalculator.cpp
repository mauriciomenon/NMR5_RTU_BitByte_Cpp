#include "PointCalculator.h"

#include "InputText.h"

// SDRM Section 21 (IEC-870-5 unbalanced), 21.1 Note 3 and 21.4. "PTNO" here is the IEC address (column BITBYT of
// the database) and "BitByte" is the Network Manager point number (column PNTNO).
namespace {

constexpr int kSostatPtnoMax = 2047;
constexpr int kPseudoBitbyteMin = 7000;
constexpr int kPseudoBitbyteMax = 8192;

struct Block {
    int ptnoFirst;
    int ptnoLast;
    int bitbyteBase;
};

// 1-bit points (2WAY): only even point numbers.
constexpr Block kOneBitBlocks[] = {{10000, 11023, 0}, {15000, 16023, 2048}};
// 2-bit points (4WAY, LACH): 256 addresses, the first 8 of every 16 point numbers.
constexpr Block kTwoBitBlocks[] = {
    {20000, 20255, 4096}, {25000, 25255, 4608}, {33000, 33255, 5120}, {36000, 36255, 5632}};
constexpr int kTwoBitSpan = 512;

} // namespace

int PointCalculator::parseInteger(const QString& value, bool* ok)
{
    const QString text = InputText::clean(value, InputText::Integer, ok);
    if (!*ok) {
        return -1;
    }
    const int parsed = text.toInt(ok);
    return *ok ? parsed : -1;
}

int PointCalculator::bitbyteFromPtnoValue(int ptno)
{
    if (ptno >= 0 && ptno <= kSostatPtnoMax) {
        return ptno;
    }
    for (const Block& block : kOneBitBlocks) {
        if (ptno >= block.ptnoFirst && ptno <= block.ptnoLast) {
            return ((ptno - block.ptnoFirst) * 2) + block.bitbyteBase;
        }
    }
    for (const Block& block : kTwoBitBlocks) {
        if (ptno >= block.ptnoFirst && ptno <= block.ptnoLast) {
            const int d = ptno - block.ptnoFirst;
            return ((d / 8) * 16) + (d % 8) + block.bitbyteBase;
        }
    }
    return -1;
}

int PointCalculator::ptnoFromBitbyteValue(int bitbyte)
{
    for (const Block& block : kOneBitBlocks) {
        if (bitbyte >= block.bitbyteBase && bitbyte <= block.bitbyteBase + 2047) {
            return bitbyte % 2 == 0 ? block.ptnoFirst + ((bitbyte - block.bitbyteBase) / 2) : -1;
        }
    }
    for (const Block& block : kTwoBitBlocks) {
        if (bitbyte >= block.bitbyteBase && bitbyte < block.bitbyteBase + kTwoBitSpan) {
            const int d = bitbyte - block.bitbyteBase;
            return d % 16 > 7 ? -1 : block.ptnoFirst + ((d / 16) * 8) + (d % 16);
        }
    }
    if (bitbyte >= kPseudoBitbyteMin && bitbyte <= kPseudoBitbyteMax) {
        return 0;
    }
    return -1;
}

QString PointCalculator::ptnoMessage(int ptno)
{
    if (ptno <= kSostatPtnoMax) {
        return QStringLiteral("SOSTAT");
    }
    return {};
}

QString PointCalculator::bitbyteMessage(int bitbyte)
{
    if (bitbyte <= kSostatPtnoMax) {
        return QStringLiteral("2WAY sem timestamp (Secao 21)");
    }
    if (bitbyte >= kPseudoBitbyteMin && bitbyte <= kPseudoBitbyteMax) {
        return QStringLiteral("Faixa de pseudo ponto (7000-8192): nas UTRs padrao nao ha endereco IEC "
                              "(BITBYT = 0). SEMD1, SEMD3 e SEMD4 tem pontos reais nesta faixa: consultar o banco.");
    }
    return {};
}

PointResult PointCalculator::bitbyteFromPtno(const QString& value)
{
    bool ok = false;
    const int ptno = parseInteger(value, &ok);
    if (!ok || ptno < 0) {
        return {.ok = false, .message = QStringLiteral("Entrada invalida")};
    }

    const int result = bitbyteFromPtnoValue(ptno);
    if (result < 0) {
        return {.ok = false, .message = QStringLiteral("Entrada fora dos intervalos validos")};
    }

    return {.ok = true, .value = result, .message = ptnoMessage(ptno)};
}

PointResult PointCalculator::ptnoFromBitbyte(const QString& value)
{
    bool ok = false;
    const int bitbyte = parseInteger(value, &ok);
    if (!ok || bitbyte < 0) {
        return {.ok = false, .message = QStringLiteral("Entrada invalida")};
    }

    const int result = ptnoFromBitbyteValue(bitbyte);
    if (result < 0) {
        return {.ok = false, .message = QStringLiteral("Entrada fora dos intervalos validos")};
    }

    return {.ok = true, .value = result, .message = bitbyteMessage(bitbyte)};
}
