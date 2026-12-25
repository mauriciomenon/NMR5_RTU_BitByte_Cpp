#include "data.h"

#include <QFile>
#include <QHash>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <string>

namespace data {

namespace {

Rows readCsv(const QString& name)
{
    QFile file(QStringLiteral(":/data/") + name);
    // Built into the exe (tested): a missing resource is an empty table, never a crash.
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return parseCsv(QString::fromUtf8(file.readAll()));
}

bool isDigits(QStringView s)
{
    return !s.isEmpty() && std::ranges::all_of(s, [](QChar c) { return c >= u'0' && c <= u'9'; });
}

/// Value of a number cell: ASCII digits, sign, point and exponent only.
/// shortcut: a value past the double range is not a number here (Rust reads it as infinity); no table holds one.
std::optional<double> number(QStringView cell)
{
    if (!std::ranges::all_of(cell, [](QChar c) { return (c >= u'0' && c <= u'9') || QStringView(u"+-.e").contains(c); })) {
        return std::nullopt;
    }
    // from_chars takes no leading "+": drop one, but not before another sign.
    QStringView body = cell;
    if (body.startsWith(u'+')) {
        body = body.sliced(1);
        if (body.startsWith(u'+') || body.startsWith(u'-')) {
            return std::nullopt;
        }
    }
    const std::string ascii = body.toLatin1().toStdString();
    double value = 0;
    const auto result = std::from_chars(ascii.data(), ascii.data() + ascii.size(), value);
    if (result.ec != std::errc() || result.ptr != ascii.data() + ascii.size()) {
        return std::nullopt;
    }
    return value;
}

} // namespace

std::optional<quint32> colorSwatch(const QString& name)
{
    static const QHash<QString, quint32> swatches{
        {QStringLiteral("Azul"), 0x3d5a80},   {QStringLiteral("Vermelho"), 0x9b3b3b},
        {QStringLiteral("Cinza"), 0x8a9099},  {QStringLiteral("Amarelo"), 0xc9a43a},
        {QStringLiteral("Verde"), 0x4f7f5a},  {QStringLiteral("Marrom"), 0x6e4f3a},
        {QStringLiteral("Preto"), 0x2b2b2b},  {QStringLiteral("Branco"), 0xffffff},
        {QStringLiteral("Ciano"), 0x4f97a3},  {QStringLiteral("Rosa"), 0xc48b9f},
        {QStringLiteral("Laranja"), 0xc27a3a}, {QStringLiteral("Violeta"), 0x6d5c94},
    };
    const auto it = swatches.constFind(name);
    return it == swatches.cend() ? std::nullopt : std::optional(*it);
}

Rows parseCsv(const QString& text)
{
    Rows rows;
    QStringView all = text;
    if (all.startsWith(u'\xfeff')) {
        all = all.sliced(1);
    }
    bool header = true;
    for (QStringView line : all.tokenize(u'\n')) {
        if (line.endsWith(u'\r')) {
            line.chop(1);
        }
        if (std::exchange(header, false)) {
            continue;
        }
        QStringList fields{QString()};
        bool quoted = false;
        for (qsizetype i = 0; i < line.size(); ++i) {
            const QChar c = line[i];
            if (c == u'"' && quoted && i + 1 < line.size() && line[i + 1] == u'"') {
                fields.last() += u'"';
                ++i;
            } else if (c == u'"') {
                quoted = !quoted;
            } else if (c == u',' && !quoted) {
                fields.append(QString());
            } else {
                fields.last() += c;
            }
        }
        for (QString& field : fields) {
            field = field.trimmed();
        }
        if (std::ranges::any_of(fields, [](const QString& f) { return !f.isEmpty(); })) {
            rows.append(fields);
        }
    }
    return rows;
}

Rows rtuRows()
{
    return readCsv(QStringLiteral("rtu_rows.csv"));
}

Rows channelRows()
{
    return readCsv(QStringLiteral("rtu_channel_rows.csv"));
}

Rows cableRows()
{
    return readCsv(QStringLiteral("cable_rows.csv"));
}

std::optional<std::pair<QString, QString>> channelAddress(const QStringList& row)
{
    if (row.size() <= channelShown + 1 || row[channelShown].isEmpty()) {
        return std::nullopt;
    }
    return std::pair{row[channelShown], row[channelShown + 1]};
}

QString channelTip(const std::pair<QString, QString>& address)
{
    return QStringLiteral("IEC 104 (TCP): IP %1, porta %2").arg(address.first, address.second);
}

QString tsv(const Rows& rows)
{
    QStringList lines;
    for (const QStringList& row : rows) {
        QStringList cells;
        for (QString cell : row) {
            cells.append(cell.replace(u'\t', u' ').replace(u'\r', u' ').replace(u'\n', u' '));
        }
        lines.append(cells.join(u'\t'));
    }
    return lines.join(lineEnd);
}

QString cellsTsv(const Rows& rows, const Cells& cells)
{
    Rows lines;
    std::optional<qsizetype> lastRow;
    for (const auto& [r, c] : cells) {
        if (lastRow != r) {
            lines.append(QStringList());
            lastRow = r;
        }
        lines.last().append(rows[r][c]);
    }
    return tsv(lines);
}

bool isCableGroup(const QStringList& row)
{
    return cableGroupRings.contains(row[cableRingColor]);
}

Rows cableGroupRows(const Rows& cables, const QStringList& group)
{
    const auto first = [](const QString& s) { return s.section(u'-', 0, 0).toUInt(); };
    const uint firstPair = first(group[cablePair]);
    const uint firstWire = first(group[cableWire]);
    Rows rows;
    for (qsizetype i = 0; i < 9; ++i) {
        const QStringList& row = cables[i];
        QStringList conductor{row[0], row[1],
                              i == 8 ? QStringLiteral("-") : QString::number(firstPair + uint(i) / 2),
                              QStringLiteral("%1").arg(firstWire + uint(i), 2, 10, QLatin1Char('0'))};
        conductor.append(group.mid(cableRing));
        rows.append(conductor);
    }
    return rows;
}

std::vector<ShownCable> cableShown(const Rows& cables, std::optional<Sort> sort, const std::set<qsizetype>& open)
{
    std::vector<ShownCable> shown;
    for (const qsizetype i : sorted(cables, sort)) {
        const QStringList& row = cables[i];
        shown.push_back({isCableGroup(row) ? std::optional(i) : std::nullopt, row});
        if (open.contains(i)) {
            for (const QStringList& conductor : cableGroupRows(cables, row)) {
                shown.push_back({std::nullopt, conductor});
            }
        }
    }
    return shown;
}

std::weak_ordering compareCells(const QString& a, const QString& b)
{
    const auto value = [](const QString& s) { return number(s.trimmed().replace(u',', u'.')); };
    const auto x = value(a);
    const auto y = value(b);
    if (x && y) {
        return std::weak_order(*x, *y);
    }
    if (x || y) {
        return x ? std::weak_ordering::less : std::weak_ordering::greater;
    }
    return a.trimmed().toLower().compare(b.trimmed().toLower()) <=> 0;
}

std::vector<qsizetype> sorted(const Rows& rows, std::optional<Sort> sort)
{
    std::vector<qsizetype> order(rows.size());
    for (qsizetype i = 0; i < rows.size(); ++i) {
        order[i] = i;
    }
    if (sort) {
        std::ranges::stable_sort(order, [&](qsizetype a, qsizetype b) {
            const auto o = compareCells(rows[a][sort->col], rows[b][sort->col]);
            return sort->descending ? o > 0 : o < 0;
        });
    }
    return order;
}

Align align(CellKind kind)
{
    return kind == CellKind::number || kind == CellKind::code ? Align::center : Align::left;
}

CellKind cellKind(const QString& cell)
{
    if (cell.isEmpty() || cell == u"-" || cell == u"--") {
        return CellKind::empty;
    }
    // A range may group thousands with a dot (10.000-11.023).
    const qsizetype dash = cell.indexOf(u'-');
    const bool range = dash >= 0 && isDigits(QString(cell.left(dash)).remove(u'.'))
                       && isDigits(QString(cell.mid(dash + 1)).remove(u'.'));
    const bool hex = cell.startsWith(u"0x") && cell.size() > 2
                     && std::ranges::all_of(QStringView(cell).sliced(2), [](QChar c) {
                            return (c >= u'0' && c <= u'9') || (c >= u'a' && c <= u'f') || (c >= u'A' && c <= u'F');
                        });
    const QStringList parts = cell.split(u'.');
    const bool ip = parts.size() == 4 && std::ranges::all_of(parts, [](const QString& p) { return isDigits(p); });
    if (range || hex || ip) {
        return CellKind::code;
    }
    // A decimal comma ("127,6") is text here; sorting reads it as a number.
    return number(cell) ? CellKind::number : CellKind::text;
}

} // namespace data
