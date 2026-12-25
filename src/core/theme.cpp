#include "theme.h"

#include "app.h"

#include <QFile>
#include <QRegularExpression>
#include <QSettings>

#include <algorithm>
#include <atomic>

namespace theme {

namespace {

std::atomic<std::size_t> currentIndex{defaultTheme};

const QString settingsKey = QStringLiteral("theme");

QSettings settings()
{
    return QSettings(QSettings::IniFormat, QSettings::UserScope, app::organization, app::id);
}

} // namespace

std::size_t current()
{
    return currentIndex.load(std::memory_order_relaxed);
}

const Palette& palette()
{
    return themes[current()].palette;
}

void set(std::size_t index)
{
    currentIndex.store(index < themes.size() ? index : defaultTheme, std::memory_order_relaxed);
}

std::optional<std::size_t> indexOf(const QString& key)
{
    for (std::size_t i = 0; i < themes.size(); ++i) {
        if (key == QLatin1StringView(themes[i].key)) {
            return i;
        }
    }
    return std::nullopt;
}

std::array<std::pair<QString, quint32>, 29> roles(const Palette& p)
{
    return {{
        {QStringLiteral("bg"), p.bg},
        {QStringLiteral("text"), p.text},
        {QStringLiteral("muted"), p.muted},
        {QStringLiteral("line"), p.line},
        {QStringLiteral("field"), p.field},
        {QStringLiteral("field_ro"), p.fieldRo},
        {QStringLiteral("field_border"), p.fieldBorder},
        {QStringLiteral("focus"), p.focus},
        {QStringLiteral("button"), p.button},
        {QStringLiteral("button_border"), p.buttonBorder},
        {QStringLiteral("hover"), p.hover},
        {QStringLiteral("table"), p.table},
        {QStringLiteral("table_alt"), p.tableAlt},
        {QStringLiteral("header"), p.header},
        {QStringLiteral("header_text"), p.headerText},
        {QStringLiteral("selected"), p.selected},
        {QStringLiteral("selected_text"), p.selectedText},
        {QStringLiteral("found"), p.found},
        {QStringLiteral("menu"), p.menu},
        {QStringLiteral("dialog"), p.dialog},
        {QStringLiteral("primary"), p.primary},
        {QStringLiteral("on_primary"), p.onPrimary},
        {QStringLiteral("ok"), p.ok},
        {QStringLiteral("bad"), p.bad},
        {QStringLiteral("error"), p.error},
        {QStringLiteral("point"), p.point},
        {QStringLiteral("grid"), p.grid},
        {QStringLiteral("accent"), p.accent},
        {QStringLiteral("accent_hover"), p.accentHover},
    }};
}

QString hex(quint32 color)
{
    return QStringLiteral("#%1").arg(color, 6, 16, QLatin1Char('0'));
}

std::size_t load()
{
    return indexOf(settings().value(settingsKey).toString()).value_or(defaultTheme);
}

bool save(std::size_t index)
{
    QSettings s = settings();
    s.setValue(settingsKey, QString::fromLatin1(themes[index].key));
    s.sync();
    return s.status() == QSettings::NoError;
}

QString styleSheet()
{
    QFile file(QStringLiteral(":/style.qss"));
    if (!file.open(QIODevice::ReadOnly)) {
        app::logError(QStringLiteral("style.qss: %1").arg(file.errorString()));
        return {};
    }
    QString sheet = QString::fromUtf8(file.readAll());
    const auto values = roles(palette());
    static const QRegularExpression role(QStringLiteral("\\$([a-z_]+)"));
    QString filled;
    qsizetype done = 0;
    for (const auto& match : role.globalMatch(sheet)) {
        const auto it = std::ranges::find(values, match.captured(1), &std::pair<QString, quint32>::first);
        filled += QStringView(sheet).sliced(done, match.capturedStart() - done);
        // An unknown role stays as written (the theme test fails on it).
        filled += it == values.end() ? match.captured() : hex(it->second);
        done = match.capturedEnd();
    }
    filled += QStringView(sheet).sliced(done);
    return filled;
}

} // namespace theme
