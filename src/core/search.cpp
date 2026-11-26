#include "search.h"

#include <algorithm>

namespace search {

namespace {

/// The search rule: `cell` holds the folded `needle`.
bool holds(const QString& cell, const QString& needle)
{
    return fold(cell).contains(needle);
}

} // namespace

QString fold(const QString& text)
{
    // Canonical decomposition puts each accent in a mark of its own ("ç" = "c" + U+0327); the marks go.
    QString folded = text.normalized(QString::NormalizationForm_D);
    folded.removeIf([](QChar c) { return c.category() == QChar::Mark_NonSpacing; });
    return folded.toLower();
}

std::vector<qsizetype> matchingRows(const data::Rows& rows, const QString& text)
{
    const QString needle = fold(text.trimmed());
    std::vector<qsizetype> found;
    for (qsizetype r = 0; r < rows.size(); ++r) {
        if (needle.isEmpty() || std::ranges::any_of(rows[r], [&](const QString& cell) { return holds(cell, needle); })) {
            found.push_back(r);
        }
    }
    return found;
}

data::Cells matchingCells(const data::Rows& rows, const QString& text)
{
    const QString needle = fold(text.trimmed());
    data::Cells found;
    if (needle.isEmpty()) {
        return found;
    }
    for (qsizetype r = 0; r < rows.size(); ++r) {
        for (qsizetype c = 0; c < rows[r].size(); ++c) {
            if (holds(rows[r][c], needle)) {
                found.emplace(r, c);
            }
        }
    }
    return found;
}

} // namespace search
