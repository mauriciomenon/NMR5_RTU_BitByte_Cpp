// Themes (src/core/theme.h): the 7 themes of the Rust theme.rs, readable texts in each (WCAG), the saved choice and
// the style sheet filled from the palette.
#include "app.h"
#include "theme.h"

#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#include <cmath>

using namespace theme;
using namespace Qt::StringLiterals;

namespace {

double luminance(quint32 c)
{
    const auto channel = [c](int shift) {
        const double v = ((c >> shift) & 0xff) / 255.;
        return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * channel(16) + 0.7152 * channel(8) + 0.0722 * channel(0);
}

double contrast(quint32 a, quint32 b)
{
    const double x = luminance(a);
    const double y = luminance(b);
    return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
}

} // namespace

class ThemeTests : public QObject {
    Q_OBJECT

    QTemporaryDir m_settings;

private slots:
    void initTestCase()
    {
        // Never the user's own settings file.
        QVERIFY(m_settings.isValid());
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_settings.path());
    }

    void theSevenThemesInTheMenuOrder()
    {
        QStringList names;
        for (const Theme& t : themes) {
            names.append(QString::fromLatin1(t.name));
        }
        QCOMPARE(names, (QStringList{u"Gruvbox"_s, u"Escuro"_s, u"Claro"_s, u"Cinza"_s, u"Azul"_s, u"Dracula"_s, u"Rust"_s}));
        // The Rust theme (the look of the Rust app 1.0.0) is the default.
        QCOMPARE(QString::fromLatin1(themes[defaultTheme].key), u"rust"_s);
        QCOMPARE(mix(0xffffff, 0x000000, 255), 0xffffffu);
        QCOMPARE(mix(0xffffff, 0x000000, 0), 0x000000u);
    }

    void readableTextsInEveryTheme()
    {
        for (const Theme& t : themes) {
            const Palette& p = t.palette;
            const QByteArray key = t.key;
            for (const quint32 color : {p.text, p.ok, p.bad, p.error, p.muted}) {
                QVERIFY2(contrast(color, p.bg) >= 4.5, (key + ' ' + QByteArray::number(color, 16)).constData());
            }
            QVERIFY2(contrast(p.onPrimary, p.primary) >= 3., key.constData());
            // Links (Sobre, the Linux notice) are text in the accent color on the window.
            QVERIFY2(contrast(p.accent, p.dialog) >= 4.5, (key + " links").constData());
            // The selected cell and the selected text of a field are readable.
            QVERIFY2(contrast(p.selectedText, p.selected) >= 4.5, (key + " selected").constData());
            QVERIFY2(contrast(p.text, p.selected) >= 4.5, (key + " field selection").constData());
            // A found cell is told apart from the others by its text alone, on both row colors.
            QVERIFY2(p.found != p.text, key.constData());
            for (const quint32 row : {p.table, p.tableAlt}) {
                QVERIFY2(contrast(p.found, row) >= 3., (key + " found").constData());
            }
        }
    }

    void theChosenThemeComesBackOnTheNextRun()
    {
        QCOMPARE(load(), defaultTheme);
        QVERIFY(save(5));
        QCOMPARE(load(), std::size_t(5));
        // The same kind of file as the Rust and Python apps: %APPDATA%\NMR5\<slug>.ini, section General.
        QFile file(m_settings.path() + u"/NMR5/"_s + app::id + u".ini"_s);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(file.readAll()).simplified(), u"[General] theme=dracula"_s);
        file.close();
        QSettings(QSettings::IniFormat, QSettings::UserScope, app::organization, app::id)
            .setValue(u"theme"_s, u"no-such-theme"_s);
        QCOMPARE(load(), defaultTheme);
        set(99);
        QCOMPARE(current(), defaultTheme);
        set(2);
        QCOMPARE(palette().table, 0xf7f8fau);
        set(defaultTheme);
    }

    // Every role of style.qss exists in the palette, and the menus have their item rules (checklist item 11: without
    // them Windows 11 drew the shortcut over the longer names).
    void styleSheetFillsEveryRoleAndLaysOutTheMenus()
    {
        for (std::size_t i = 0; i < themes.size(); ++i) {
            set(i);
            const QString sheet = styleSheet();
            QVERIFY2(!sheet.isEmpty() && !sheet.contains(u'$'), themes[i].key);
            QVERIFY(sheet.contains(hex(palette().menu)));
        }
        set(defaultTheme);
        const QString sheet = styleSheet();
        for (const char* rule : {"QMenu::item {", "QMenu::item:selected {", "QMenu::item:disabled {", "QMenu::separator {"}) {
            QVERIFY2(sheet.contains(QLatin1StringView(rule)), rule);
        }
        QCOMPARE(hex(0x2563eb), u"#2563eb"_s);
        QCOMPARE(hex(0x0000ff), u"#0000ff"_s);
    }
};

QTEST_GUILESS_MAIN(ThemeTests)
#include "theme_tests.moc"
