#pragma once

// Tables of every tab (Rust main.rs table_view, cell, math, equation): built from their data, marks only on screen,
// columns spaced by their centers, the copy menus of the right click and the Editar menu.

#include "data.h"

#include <QHeaderView>
#include <QStyledItemDelegate>
#include <QTableWidget>
#include <QWidget>

#include <functional>
#include <optional>
#include <set>

class QLabel;
class QLineEdit;
class QMenu;
class QPushButton;

namespace table {

/// How the cells of each column are aligned.
enum class Alignment {
    /// By what the column holds (numbers and codes centered, text left).
    kind,
    /// Every column centered.
    center,
    /// First column left (the row label), the values centered.
    label,
};

/// Read-only table with the copy menu, built from its data as the Rust app (table_data): `rows` are the data rows and
/// `shown` the clean rows on screen (searched, sorted), which copy and fit read; marks such as "*" exist only in the
/// cell texts (cellText). Columns are spaced by their centers (layout::fitWidths) and measured again whenever the
/// size, the rows or the font change. `scroll`: the table fills the height left and scrolls; else it takes the height
/// of its rows. `sortable`: a click on a header sorts the rows by that column, the same header again flips the order.
class DataTable : public QTableWidget {
    Q_OBJECT

public:
    DataTable(const QStringList& headers, bool scroll = true, int rowHeight = 32, bool sortable = false);

    /// Show `rows`; `boldRow`: index of a row shown in bold.
    void setRows(const data::Rows& rows, Alignment alignment = Alignment::kind, std::optional<qsizetype> boldRow = {});
    /// The clean rows on screen.
    [[nodiscard]] const data::Rows& shown() const { return m_shown; }
    /// Cells "Ir" found, in the rows on screen.
    [[nodiscard]] const data::Cells& found() const { return m_found; }
    /// Only the rows holding `text` in any column; typing ends the marks of "Ir".
    void filter(const QString& text);
    /// "Ir": the cells on screen holding `text` (none for "") get the theme's found color.
    void mark(const QString& text);
    /// Selecionar tudo: every cell (single selection otherwise).
    void selectAll() override;
    /// Columns measured again (theme font, new rows, new size).
    void fit();
    /// Text a header copies, without its sort mark.
    [[nodiscard]] QStringList headers() const;

protected:
    /// The rows on screen, from the data: the search text, in the order of the header clicked.
    [[nodiscard]] virtual data::Rows view();
    /// Text of a cell on screen (the data, plus the marks of a subclass).
    [[nodiscard]] virtual QString cellText(qsizetype row, qsizetype column) const;
    /// Hover text of row `row` on screen (empty: no hover text).
    [[nodiscard]] virtual QString rowTip(qsizetype row) const;
    /// Pixels `column` needs beyond its text for a mark drawn in it.
    [[nodiscard]] virtual int markRoom(qsizetype column) const;
    void refill();
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;

    data::Rows m_rows;
    std::optional<data::Sort> m_sort;

private:
    void sortBy(int column, Qt::SortOrder order);

    bool m_scroll;
    data::Rows m_shown;
    std::optional<qsizetype> m_boldRow;
    QString m_query;
    QString m_marked;
    data::Cells m_found;
};

/// IEC 104 rows: "*" after the UTR, explained by the note under the table, and their address as the hover text.
class ChannelTable : public DataTable {
    Q_OBJECT

public:
    explicit ChannelTable(const QStringList& headers);

protected:
    [[nodiscard]] QString cellText(qsizetype row, qsizetype column) const override;
    [[nodiscard]] QString rowTip(qsizetype row) const override;
};

/// Laranja/Violeta rows are groups: a click, Enter or Espaço opens their 9 conductor rows under them (the mark on the
/// Par cell shows it) and closes them again. The mouse pointer is a hand over a group row.
class CableTable : public DataTable {
    Q_OBJECT

public:
    explicit CableTable(const QStringList& headers);
    /// Open or close the group of row `row` on screen (nothing for another row).
    void toggle(int row);
    /// Index in the cable rows of the group of each row on screen.
    [[nodiscard]] const std::vector<std::optional<qsizetype>>& groups() const { return m_groups; }

protected:
    [[nodiscard]] data::Rows view() override;
    [[nodiscard]] QString cellText(qsizetype row, qsizetype column) const override;
    [[nodiscard]] QString rowTip(qsizetype row) const override;
    [[nodiscard]] int markRoom(qsizetype column) const override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    std::set<qsizetype> m_open;
    std::vector<std::optional<qsizetype>> m_groups;
};

/// A selected cell filled with the theme's selected color, whatever the platform style draws.
class CellDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;

protected:
    void initStyleOption(QStyleOptionViewItem* option, const QModelIndex& index) const override;
};

/// Cells "Ir" found: their text in the theme's found color, no background.
class FoundDelegate : public CellDelegate {
public:
    explicit FoundDelegate(DataTable* table);

protected:
    void initStyleOption(QStyleOptionViewItem* option, const QModelIndex& index) const override;
};

/// A cable color name after a small square of its (sober) color. Square and name form one block as wide as the
/// longest color name of the column, left aligned inside and centered in the cell, so the squares line up.
class SwatchDelegate : public CellDelegate {
public:
    static constexpr int swatch = 10;
    static constexpr int gap = 8;
    using CellDelegate::CellDelegate;
    /// Width of the square-and-name block (set by DataTable::fit, which knows the font and the names).
    double block = 0;
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
};

/// A rule of the ranges table typeset as an equation: every "=" of the column at the same place (the left sides
/// right aligned in the width of the widest, 4 px on each side of "=") and the variable d in italics.
class EquationDelegate : public CellDelegate {
public:
    using CellDelegate::CellDelegate;
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
};

/// Header that writes "S_F" as S with a subscript F.
class MathHeader : public QHeaderView {
public:
    using QHeaderView::QHeaderView;

protected:
    void paintSection(QPainter* painter, const QRect& rect, int logicalIndex) const override;
};

/// Search field of one table: typing filters its rows; "Ir" (or Enter) also marks the matching cells.
class SearchRow : public QWidget {
    Q_OBJECT

public:
    explicit SearchRow(DataTable* table);
    QLineEdit* input;
    QLabel* active;
    QPushButton* go;

    /// "Ir": no scroll to the first mark, the filter already leaves only the matching rows.
    void select();

private:
    DataTable* m_table;
};

/// Extra entries of the right-click menu of a cell (`row` on screen, -1 outside the rows).
using MenuExtra = std::function<void(QMenu* menu, int row)>;
/// Right-click menus on the cells and on the header, and double-click copy, on a table. Ctrl+C and the other keys are
/// the shortcuts of the window's Editar menu.
void installCopy(DataTable* table, MenuExtra extra = {});
/// Tab-separated text of the selected cells (or the "Ir" marks), laid out by row and column.
[[nodiscard]] QString valueText(const DataTable* table);
/// Every column of each row that has a selected cell, in the order shown.
[[nodiscard]] QString rowsText(const DataTable* table);
/// The header and every row on screen.
[[nodiscard]] QString tableText(const DataTable* table);
/// Editar > Copiar on a table: the selected cells, or the whole table with its header after Selecionar tudo.
void copySelection(const DataTable* table);

} // namespace table
