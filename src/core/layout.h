#pragma once

// Layout rules the NMR5 apps share (Rust layout.rs): table column widths and the spacing of chart axis labels.

#include "data.h"

#include <QStringList>

#include <vector>

namespace layout {

/// Width and alignment of a table column.
struct Col {
    double width = 0;
    data::Align align = data::Align::left;
    bool operator==(const Col&) const = default;
};

/// Characters a bold text of `n` characters takes in regular ones: about 10% more (headers of the tables).
[[nodiscard]] qsizetype boldChars(qsizetype n);
/// Column widths that fit the longest text (no cut field, e.g. IP), and the alignment of each column's cells: 8 px
/// per character of 14 px text plus 28 px of padding; a bold header counts as boldChars.
[[nodiscard]] std::vector<Col> columnWidths(const QStringList& headers, const data::Rows& rows);
/// Widths of the columns of a table `total` px wide: equal, spaced by their centers; a column whose text needs more
/// than its share keeps what it needs and the others split the rest equally. In a window too narrow for every
/// text, each column gives back in proportion.
[[nodiscard]] std::vector<double> fitWidths(const std::vector<double>& need, double total);
/// Which labels at positions `pos` (pixels along one axis) stay: none closer than `gap` to another. The last one
/// always stays, the first too unless it is the only one near the last; intermediate ones go first.
[[nodiscard]] std::vector<bool> spaced(const std::vector<double>& pos, double gap);

} // namespace layout
