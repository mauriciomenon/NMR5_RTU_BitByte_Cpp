#include "layout.h"

#include <algorithm>
#include <numeric>
#include <optional>

namespace layout {

qsizetype boldChars(qsizetype n)
{
    return n * 11 / 10 + 1;
}

std::vector<Col> columnWidths(const QStringList& headers, const data::Rows& rows)
{
    std::vector<qsizetype> chars;
    for (const QString& h : headers) {
        chars.push_back(boldChars(h.size()));
    }
    std::vector<data::CellKind> kinds(headers.size(), data::CellKind::empty);
    for (const QStringList& row : rows) {
        for (qsizetype c = 0; c < std::min(row.size(), headers.size()); ++c) {
            chars[c] = std::max(chars[c], row[c].size());
            kinds[c] = std::max(kinds[c], data::cellKind(row[c]));
        }
    }
    std::vector<Col> cols;
    for (std::size_t c = 0; c < chars.size(); ++c) {
        cols.push_back({.width = double(chars[c]) * 8 + 28, .align = data::align(kinds[c])});
    }
    return cols;
}

std::vector<double> fitWidths(const std::vector<double>& need, double total)
{
    const double sum = std::accumulate(need.begin(), need.end(), 0.0);
    std::vector<double> widths;
    if (sum >= total) {
        for (const double n : need) {
            widths.push_back(n * total / sum);
        }
        return widths;
    }
    double share = total / double(need.size());
    // Each pass fixes the columns wider than the share; n passes reach the end.
    for (std::size_t pass = 0; pass < need.size(); ++pass) {
        double wide = 0;
        int rest = 0;
        for (const double n : need) {
            if (n > share) {
                wide += n;
            } else {
                ++rest;
            }
        }
        share = (total - wide) / rest;
    }
    for (const double n : need) {
        widths.push_back(std::max(n, share));
    }
    return widths;
}

std::vector<bool> spaced(const std::vector<double>& pos, double gap)
{
    std::vector<std::size_t> order(pos.size());
    std::iota(order.begin(), order.end(), 0);
    std::ranges::stable_sort(order, [&](std::size_t a, std::size_t b) { return pos[a] < pos[b]; });
    std::vector<bool> keep(pos.size(), false);
    if (order.empty()) {
        return keep;
    }
    const std::size_t last = order.back();
    std::optional<double> prev;
    for (const std::size_t i : order) {
        const bool clear = (!prev || pos[i] - *prev >= gap) && (i == last || pos[last] - pos[i] >= gap);
        if (clear || i == last) {
            keep[i] = true;
            prev = pos[i];
        }
    }
    return keep;
}

} // namespace layout
