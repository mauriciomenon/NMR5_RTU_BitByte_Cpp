#pragma once

// UTR, channel/protocol and cable tables (Rust data.rs): the data/*.csv files built into the exe (":/data").

#include <QList>
#include <QString>
#include <QStringList>

#include <array>
#include <compare>
#include <optional>
#include <set>
#include <utility>
#include <vector>

namespace data {

using Rows = QList<QStringList>;
/// Cells (row, column) of a table.
using Cells = std::set<std::pair<qsizetype, qsizetype>>;

inline const QStringList rtuHeaders{
    QStringLiteral("UTR"),         QStringLiteral("SOM"),     QStringLiteral("Logic"),    QStringLiteral("Link"),
    QStringLiteral("Localização"), QStringLiteral("Unidade"), QStringLiteral("Cota [m]"), QStringLiteral("Eixo"),
};
inline const QStringList channelHeaders{
    QStringLiteral("UTR"),           QStringLiteral("Logic"),     QStringLiteral("Canal"),
    QStringLiteral("Canal alternativo"), QStringLiteral("Endereço no canal"), QStringLiteral("Protocolo"),
    QStringLiteral("Tipo do canal"), QStringLiteral("Baud"),      QStringLiteral("IP"),
    QStringLiteral("Porta"),
};
/// Lines under the channel table (the IEC 104 UTRs get a "*").
inline const QStringList channelNotes{
    QStringLiteral("Fonte: database SCADA NMR5 (RANGER_SORTU + RANGER_SOPCP)."),
    QStringLiteral("Obs. UTR-506 e UTR-506-1 utilizam o protocolo IEC 60870-5-104 atualmente."),
};

inline const QStringList cableHeaders{QStringLiteral("Cor"), QStringLiteral("P&B"),    QStringLiteral("Par"),
                                      QStringLiteral("Fio"), QStringLiteral("Anilha"), QStringLiteral("Cor Anilha")};
inline const QString cableTitle = QStringLiteral("Código e Cores dos Cabos de UTRs (6006-DC-7199-E R1)");
/// Columns of a cable row read by the group rules (Par, Fio, Anilha, Cor Anilha).
inline constexpr qsizetype cablePair = 2;
inline constexpr qsizetype cableWire = 3;
inline constexpr qsizetype cableRing = 4;
inline constexpr qsizetype cableRingColor = 5;
/// Columns of the cable table that hold a color name (Cor, P&B, Cor Anilha): a small square of the color comes
/// before it.
inline constexpr std::array<qsizetype, 3> cableColorColumns{0, 1, cableRingColor};
/// Sober tone (0xRRGGBB) of a cable color name, for the square beside it.
[[nodiscard]] std::optional<quint32> colorSwatch(const QString& name);
/// Ring colors whose rows stand for a group of 9 conductors (4 pairs + Ciano).
inline const QStringList cableGroupRings{QStringLiteral("Laranja"), QStringLiteral("Violeta")};

/// Data rows of a table CSV (header line dropped). Quoted fields may hold commas ("127,6"); fields are trimmed and
/// blank lines skipped.
[[nodiscard]] Rows parseCsv(const QString& text);
[[nodiscard]] Rows rtuRows();
[[nodiscard]] Rows channelRows();
[[nodiscard]] Rows cableRows();

/// Channel columns on screen: IP and Porta leave the table and become the hover text of their rows.
inline constexpr qsizetype channelShown = 8;
/// After a value that a note under the table explains (the IEC 104 UTRs): on screen only, never copied.
inline constexpr char16_t noteMark = u'*';
/// (IP, port) of a channel row with an IEC 104 address (UTR506, UTR506-1), nullopt for serial rows.
[[nodiscard]] std::optional<std::pair<QString, QString>> channelAddress(const QStringList& row);
/// Hover text of a channel row with an IEC 104 address.
[[nodiscard]] QString channelTip(const std::pair<QString, QString>& address);

/// Entries of the copy menus (right click, Editar), the same in the five apps.
inline const QString copy = QStringLiteral("Copiar");
inline const QString copyValue = QStringLiteral("Copiar valor");
inline const QString copyRow = QStringLiteral("Copiar linha");
inline const QString copyTable = QStringLiteral("Copiar tabela");
inline const QString copyHeader = QStringLiteral("Copiar cabeçalho");
inline const QString copyAddress = QStringLiteral("Copiar IP e porta");

/// Line end of copied text: the system's, the one its spreadsheets and editors expect.
#ifdef Q_OS_WIN
inline const QString lineEnd = QStringLiteral("\r\n");
#else
inline const QString lineEnd = QStringLiteral("\n");
#endif

/// Tab-separated lines (Excel pastes them as cells). Tabs and line breaks inside a cell become spaces.
[[nodiscard]] QString tsv(const Rows& rows);
/// The cells of `rows` laid out by row, as "Ir" marks them: one line per row, its cells tab-separated.
[[nodiscard]] QString cellsTsv(const Rows& rows, const Cells& cells);

/// Marks of a cable group row, closed and open, before its Par value: on screen only, never copied.
inline const QString cableGroupClosed = QStringLiteral("▸");
inline const QString cableGroupOpen = QStringLiteral("▾");
/// Hover text of a group row, closed and open; a click, Enter or Espaço toggles it.
inline const QStringList cableGroupTips{QStringLiteral("Abrir os 9 condutores do grupo"),
                                        QStringLiteral("Fechar o grupo")};

[[nodiscard]] bool isCableGroup(const QStringList& row);
/// The 9 conductor rows of a Laranja/Violeta group, as in document 6006-DC-7199-E: colors repeat the first 9 (Rosa)
/// rows; pairs and wires count from the first of the group ranges ("17-20", "51-59").
[[nodiscard]] Rows cableGroupRows(const Rows& cables, const QStringList& group);

/// A table sorted by a click on a header: the column and its direction.
struct Sort {
    qsizetype col = 0;
    bool descending = false;
    bool operator==(const Sort&) const = default;
};

/// A cable row as shown: the index in the cable rows of a group row (nullopt for others) and its cells.
struct ShownCable {
    std::optional<qsizetype> group;
    QStringList row;
};
/// Cable rows as shown, in the order of `sort`: group rows and, under an open group, its 9 conductors in their own
/// order. A group sorts by its own values and its conductors follow it both ways.
[[nodiscard]] std::vector<ShownCable> cableShown(const Rows& cables, std::optional<Sort> sort,
                                                 const std::set<qsizetype>& open);

/// Order of two cells: numbers (decimal comma or point, "127,6") first, by value; then text, ignoring case.
[[nodiscard]] std::weak_ordering compareCells(const QString& a, const QString& b);
/// Indexes of `rows` in the order of `sort` (the data order without one). Stable both ways.
[[nodiscard]] std::vector<qsizetype> sorted(const Rows& rows, std::optional<Sort> sort);

enum class Align { left, center };

/// What a table cell holds; a column takes the highest kind of its cells (one text cell makes it a text column).
enum class CellKind {
    /// "", "-" or "--" (no value): does not decide the column.
    empty,
    number,
    /// Range (0-2047), hex (0x4ccc) or IP address.
    code,
    text,
};
/// Numbers, ranges and short codes centered, text left.
[[nodiscard]] Align align(CellKind kind);
[[nodiscard]] CellKind cellKind(const QString& cell);

} // namespace data
