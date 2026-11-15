#pragma once

#include <QString>

// Input grammar shared by the Java, Python and C++ apps: Unicode whitespace is trimmed from both ends and
// what is left must be made only of the ASCII characters the field takes (sign, digits 0-9, decimal
// separator, hex digits). The Qt number parsers then check the structure ("++1", "1.2.3").
namespace InputText {

inline constexpr QLatin1StringView Integer{"+-0123456789"};
// No exponent ("1e3"), as in the Java and Python apps.
inline constexpr QLatin1StringView Decimal{"+-0123456789.,"};
inline constexpr QLatin1StringView Hex{"+-0123456789abcdefABCDEFxX"};

// QChar::isSpace plus the separators U+001C..U+001F, which Python's str.strip() and Java also trim.
[[nodiscard]] inline bool isSpace(QChar ch)
{
    return ch.isSpace() || (ch.unicode() >= 0x1c && ch.unicode() <= 0x1f);
}

// Returns the trimmed text; *ok is false when it is empty or has a character outside `allowed`.
[[nodiscard]] inline QString clean(const QString& value, QLatin1StringView allowed, bool* ok)
{
    qsizetype begin = 0;
    qsizetype end = value.size();
    while (begin < end && isSpace(value.at(begin))) {
        ++begin;
    }
    while (end > begin && isSpace(value.at(end - 1))) {
        --end;
    }
    const QString text = value.mid(begin, end - begin);
    *ok = !text.isEmpty();
    for (const QChar ch : text) {
        if (!allowed.contains(ch)) {
            *ok = false;
        }
    }
    return text;
}

} // namespace InputText
