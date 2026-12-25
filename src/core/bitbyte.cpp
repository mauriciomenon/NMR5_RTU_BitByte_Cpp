#include "bitbyte.h"

#include "analog.h"

#include <algorithm>
#include <charconv>
#include <string>

namespace bitbyte {

std::optional<qint64> parseInput(QStringView text)
{
    const QStringView t = analog::trimPy(text);
    const QStringView body = t.startsWith(u'+') || t.startsWith(u'-') ? t.sliced(1) : t;
    if (body.isEmpty() || !std::ranges::all_of(body, [](QChar c) { return c >= u'0' && c <= u'9'; })) {
        return std::nullopt;
    }
    const std::string ascii = body.toLatin1().toStdString();
    qint64 n = 0;
    if (std::from_chars(ascii.data(), ascii.data() + ascii.size(), n).ec != std::errc()) {
        return std::nullopt;
    }
    return t.startsWith(u'-') ? -n : n;
}

std::optional<qint64> pntnoFromBitbyte(QStringView text)
{
    const auto bitbyte = parseInput(text);
    if (!bitbyte) {
        return std::nullopt;
    }
    const qint64 b = *bitbyte;
    if (b >= 0 && b <= 2047) {
        return b;
    }
    const auto inside = [b](const Block& block) { return b >= block.first && b <= block.last; };
    if (const auto one = std::ranges::find_if(oneBitBlocks, inside); one != oneBitBlocks.end()) {
        return one->pntno + 2 * (b - one->first);
    }
    if (const auto two = std::ranges::find_if(twoBitBlocks, inside); two != twoBitBlocks.end()) {
        const qint64 d = b - two->first;
        return two->pntno + 16 * (d / 8) + d % 8;
    }
    return std::nullopt;
}

std::optional<qint64> bitbyteFromPntno(QStringView text)
{
    const auto pntno = parseInput(text);
    if (!pntno) {
        return std::nullopt;
    }
    const qint64 p = *pntno;
    // Every block spans two PNTNO per address.
    const auto inside = [p](const Block& block) { return p >= block.pntno && p < block.pntno + 2 * (block.last - block.first + 1); };
    if (const auto one = std::ranges::find_if(oneBitBlocks, inside); one != oneBitBlocks.end()) {
        const qint64 d = p - one->pntno;
        return d % 2 == 0 ? std::optional(one->first + d / 2) : std::nullopt;
    }
    if (const auto two = std::ranges::find_if(twoBitBlocks, inside); two != twoBitBlocks.end()) {
        // Only the first 8 NM points of each group of 16 exist.
        const qint64 d = p - two->pntno;
        return d % 16 <= 7 ? std::optional(two->first + d / 16 * 8 + d % 16) : std::nullopt;
    }
    return p >= 7000 && p <= 8192 ? std::optional<qint64>(0) : std::nullopt;
}

} // namespace bitbyte
