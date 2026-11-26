#pragma once

// Digital point converter (SOSTAT): SDRM Section 21 (IEC-870-5 unbalanced), rule 6.1 of AUDITORIA_SOSTAT.md
// (Rust bitbyte.rs). BITBYTE is the IEC address (database column BITBYT), PNTNO the Network Manager point. Not a
// strict inverse: BITBYTE 0-2047 (analog identity) and the 2WAY block share PNTNO values.

#include "data.h"

#include <QString>
#include <QStringList>
#include <QStringView>

#include <array>
#include <optional>

namespace bitbyte {

/// The only message of the converter: a short error.
inline const QString invalidInput = QStringLiteral("Entrada inválida.");

// Visible texts of the converter tab.
inline const QString tab = QStringLiteral("Pontos Digitais");
inline const QString title = QStringLiteral("Conversão");
inline const QString referenceTitle = QStringLiteral("Referência");
inline const QString scopeLine = QStringLiteral("Fonte: SDRM Seção 21 (ABB/Hitachi) e database SCADA NMR5.");
inline const QString exceptions = QStringLiteral("Atenção: cálculo não aplicável para SEMD1, SEMD3, SEMD4, CAG60, "
                                                 "UTRCLP, pseudo (UTR), CD-01 (4WAY), ECCANDE e 765kV.");
inline const QString toPntno = QStringLiteral("BITBYTE → PNTNO");
inline const QString toBitbyte = QStringLiteral("PNTNO → BITBYTE");
inline const QString convert = QStringLiteral("Converter");
/// In place of a number that does not exist: the converter result of an invalid input, a count outside 16 bits.
inline const QString noValue = QStringLiteral("--");
inline const QString rangeTitle = QStringLiteral("Faixas definidas");
/// "S_F" is TeX notation: the screen writes S with a subscript F (start of the BITBYTE range of the row).
inline const QStringList rangeHeaders{QStringLiteral("Tipo"), QStringLiteral("S_F"), QStringLiteral("BITBYTE"),
                                      QStringLiteral("PNTNO"), QStringLiteral("Equação")};
/// Column of the equations in rangeHeaders and ranges.
inline constexpr int equation = 4;
/// One short line per equation, all with d = BITBYTE - S_F (rangeNote); no dot for thousands. U+2212 minus, U+00B7
/// product, "div" (integer division) pairs with "mod". S_F only where an equation uses d.
inline const data::Rows ranges{
    {QStringLiteral("Analógico"), {}, QStringLiteral("0-2047"), QStringLiteral("0-2047"),
     QStringLiteral("PNTNO = BITBYTE")},
    {QStringLiteral("2WAY sem timestamp"), QStringLiteral("10000"), QStringLiteral("10000-11023"),
     QStringLiteral("0-2046"), QStringLiteral("PNTNO = 2·d")},
    {QStringLiteral("2WAY com timestamp"), QStringLiteral("15000"), QStringLiteral("15000-16023"),
     QStringLiteral("2048-4094"), QStringLiteral("PNTNO = 2048 + 2·d")},
    {QStringLiteral("4WAY sem timestamp"), QStringLiteral("20000"), QStringLiteral("20000-20255"),
     QStringLiteral("4096-4599"), QStringLiteral("PNTNO = 4096 + 16·(d div 8) + (d mod 8)")},
    {QStringLiteral("4WAY com timestamp"), QStringLiteral("25000"), QStringLiteral("25000-25255"),
     QStringLiteral("4608-5111"), QStringLiteral("PNTNO = 4608 + 16·(d div 8) + (d mod 8)")},
    {QStringLiteral("LACH sem timestamp"), QStringLiteral("33000"), QStringLiteral("33000-33255"),
     QStringLiteral("5120-5623"), QStringLiteral("PNTNO = 5120 + 16·(d div 8) + (d mod 8)")},
    {QStringLiteral("LACH com timestamp"), QStringLiteral("36000"), QStringLiteral("36000-36255"),
     QStringLiteral("5632-6135"), QStringLiteral("PNTNO = 5632 + 16·(d div 8) + (d mod 8)")},
    {QStringLiteral("Pseudoponto"), {}, QStringLiteral("-"), QStringLiteral("7000-8192"),
     QStringLiteral("PNTNO → BITBYTE é 0")},
};
/// Legend under the table, one line: d with its example, a wide gap, div and mod.
inline const QStringList rangeNote{
    QStringLiteral("Legenda: d = BITBYTE − S_F  (Exemplo: no 4WAY sem timestamp S_F é 20000)"),
    QStringLiteral("div e mod: quociente e resto da divisão inteira."),
};

/// First BITBYTE, last BITBYTE and first PNTNO of a block.
struct Block {
    qint64 first;
    qint64 last;
    qint64 pntno;
};
/// The 1-bit blocks, SDRM 21.4 a: 2WAY without and with timestamp.
inline constexpr std::array<Block, 2> oneBitBlocks{{{10000, 11023, 0}, {15000, 16023, 2048}}};
/// The 2-bit blocks, SDRM 21.4 b/c: 4WAY and LACH, without and with timestamp; 8 BITBYTE per group of 16 PNTNO.
inline constexpr std::array<Block, 4> twoBitBlocks{
    {{20000, 20255, 4096}, {25000, 25255, 4608}, {33000, 33255, 5120}, {36000, 36255, 5632}}};

/// Optional sign and ASCII digits after trimming; nullopt for anything else (and for a number past 64 bits).
[[nodiscard]] std::optional<qint64> parseInput(QStringView text);
/// PNTNO of a typed BITBYTE; nullopt for an invalid input or an address outside the blocks.
[[nodiscard]] std::optional<qint64> pntnoFromBitbyte(QStringView text);
/// BITBYTE of a typed PNTNO; 0 for a pseudo point (7000-8192); nullopt for an invalid input or a PNTNO no address
/// gives (odd in a 1-bit block, the last 8 of each group of 16 in a 2-bit block).
[[nodiscard]] std::optional<qint64> bitbyteFromPntno(QStringView text);

/// One direction of the converter: its label and its conversion.
struct Direction {
    const QString& label;
    std::optional<qint64> (*convert)(QStringView);
};
/// The two directions of the converter, in the order on screen.
inline const std::array<Direction, 2> directions{{{toPntno, pntnoFromBitbyte}, {toBitbyte, bitbyteFromPntno}}};

} // namespace bitbyte
