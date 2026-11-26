#pragma once

// Search of the Localização das UTRs table (Rust search.rs): the typed text in any column, ignoring case and accents
// ("forca" finds "Casa de Força" and the other way round).

#include "data.h"

#include <QString>

#include <vector>

namespace search {

/// Search form of a text: lower case, no accents.
[[nodiscard]] QString fold(const QString& text);
/// Indexes of the rows with the (trimmed) text in any cell; every row for an empty text.
[[nodiscard]] std::vector<qsizetype> matchingRows(const data::Rows& rows, const QString& text);
/// "Ir": the cells (row, column) holding the (trimmed) text; none for an empty text.
[[nodiscard]] data::Cells matchingCells(const data::Rows& rows, const QString& text);

} // namespace search
