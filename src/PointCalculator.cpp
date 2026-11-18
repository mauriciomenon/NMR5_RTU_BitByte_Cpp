#include "PointCalculator.h"

#include "InputText.h"

// SDRM Section 21 (IEC-870-5 unbalanced), 21.1 Note 3 and 21.4. The internal names stay from the first version:
// "ptno" is the IEC address (screen and database: BITBYT) and "bitbyte" is the Network Manager point (screen and
// database: PNTNO). Texts are the same in the five apps (canonical: Web 0.3.0).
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

// Not an integer, negative or outside every range: one message for both directions.
PointResult PointCalculator::invalid()
{
    return {.ok = false,
        .message = QStringLiteral("Entrada invalida ou fora das faixas do SDRM."),
        .title = QStringLiteral("Erro")};
}

PointResult PointCalculator::bitbyteFromPtno(const QString& value)
{
    bool ok = false;
    const int ptno = parseInteger(value, &ok);
    const int result = ok && ptno >= 0 ? bitbyteFromPtnoValue(ptno) : -1;
    if (result < 0) {
        return invalid();
    }
    if (ptno <= kSostatPtnoMax) {
        return {.ok = true, .value = result, .message = QStringLiteral("Faixa 0-2047: mesmo numero (analogico, SOANLG).")};
    }
    return {.ok = true, .value = result};
}

PointResult PointCalculator::ptnoFromBitbyte(const QString& value)
{
    bool ok = false;
    const int bitbyte = parseInteger(value, &ok);
    const int result = ok && bitbyte >= 0 ? ptnoFromBitbyteValue(bitbyte) : -1;
    if (result < 0) {
        return invalid();
    }
    if (bitbyte <= kSostatPtnoMax) {
        return {.ok = true, .value = result, .message = QStringLiteral("Bloco 2WAY sem timestamp (Secao 21). Se for analogico (SOANLG): BITBYT = PNTNO.")};
    }
    if (bitbyte >= kPseudoBitbyteMin) {
        return {.ok = true,
            .value = result,
            .message = QStringLiteral(
                "Faixa de pseudo ponto: BITBYT 0 nas UTRs padrao. SEMD1, SEMD3 e SEMD4 tem pontos reais aqui."),
            .title = QStringLiteral("Aviso")};
    }
    return {.ok = true, .value = result};
}
