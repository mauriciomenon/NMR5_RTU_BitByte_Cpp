// REGRA_X11.md decision (src/core/display.h): (environment, os-release, X11 libraries missing, X server answered) ->
// backend and text, the vectors of the Rust display.rs and the Python test_display.py.
#include "display.h"

#include <QTest>

using namespace display;
using namespace Qt::StringLiterals;

namespace {

const QMap<QString, QString> wsl{{u"DISPLAY"_s, u":0"_s}, {u"WAYLAND_DISPLAY"_s, u"wayland-0"_s}};
const QMap<QString, QString> noX{{u"WAYLAND_DISPLAY"_s, u"wayland-0"_s}};
const QString debian = u"PRETTY_NAME=\"Debian GNU/Linux 13 (trixie)\"\nNAME=\"Debian GNU/Linux\"\nID=debian\n"_s;

} // namespace

class DisplayTests : public QObject {
    Q_OBJECT

private slots:
    void x11FirstWhenItWorks()
    {
        const Choice choice = decide(wsl, debian, {}, true);
        QCOMPARE(choice.backend, Backend::xcb);
        QVERIFY(choice.error.isEmpty());
    }

    void noDisplayFallsBackToWaylandWithTheThreeLines()
    {
        const Choice choice = decide(noX, debian, {}, false);
        QCOMPARE(choice.backend, Backend::wayland);
        QCOMPARE(choice.warning.lines(), (QStringList{u"X11 indisponível; usando Wayland."_s,
                                                       u"Servidor X não definido (DISPLAY)"_s,
                                                       u"Debian GNU/Linux 13 (trixie): sudo apt install xwayland"_s}));
        QVERIFY(choice.warning.text().endsWith(u"\nAjuda: "_s + helpUrl));
        QVERIFY(helpUrl.endsWith(u"NMR5_RTU_BitByte_Cpp#linux-x11-e-wayland"_s));
        QCOMPARE(previewWarning(debian), choice.warning);
    }

    void missingLibraryIsNamedWithTheDistroPackage()
    {
        const std::pair<QString, QString> cases[] = {
            {debian, u"Debian GNU/Linux 13 (trixie): sudo apt install libxcb-cursor0"_s},
            {u"PRETTY_NAME=\"Ubuntu 24.04 LTS\"\nID=ubuntu\nID_LIKE=debian"_s, u"Ubuntu 24.04 LTS: sudo apt install libxcb-cursor0"_s},
            {u"PRETTY_NAME=\"Fedora Linux 43\"\nID=fedora"_s, u"Fedora Linux 43: sudo dnf install xcb-util-cursor"_s},
            {u"PRETTY_NAME=\"Rocky Linux 10\"\nID=\"rocky\"\nID_LIKE=\"rhel centos fedora\""_s,
             u"Rocky Linux 10: sudo dnf install xcb-util-cursor"_s},
            {u"PRETTY_NAME=\"Arch Linux\"\nID=arch"_s, u"Arch Linux: sudo pacman -S xcb-util-cursor"_s},
            {u"PRETTY_NAME=\"Manjaro\"\nID=manjaro\nID_LIKE=arch"_s, u"Manjaro: sudo pacman -S xcb-util-cursor"_s},
            {u"PRETTY_NAME=\"openSUSE Tumbleweed\"\nID=\"opensuse-tumbleweed\"\nID_LIKE=\"opensuse suse\""_s,
             u"openSUSE Tumbleweed: sudo zypper install libxcb-cursor0"_s},
        };
        for (const auto& [osRelease, line] : cases) {
            const Choice choice = decide(wsl, osRelease, {u"libxcb-cursor.so.0"_s}, false);
            QCOMPARE(choice.backend, Backend::wayland);
            QCOMPARE(choice.warning.lines().mid(1), (QStringList{u"libxcb-cursor.so.0 não instalada"_s, line}));
        }
        const Choice several = decide(wsl, u"PRETTY_NAME=\"Fedora Linux 43\"\nID=fedora"_s,
                                      {u"libxcb-randr.so.0"_s, u"libxcb-shm.so.0"_s}, false);
        QCOMPARE(several.warning.lines().mid(1), (QStringList{u"libxcb-randr.so.0, libxcb-shm.so.0 não instaladas"_s,
                                                              u"Fedora Linux 43: sudo dnf install libxcb"_s}));
    }

    void otherDistroAndDeadServer()
    {
        // Other distro: what is missing, no command line.
        QCOMPARE(decide(noX, u"PRETTY_NAME=\"Void Linux\"\nID=void"_s, {}, false).warning.lines(),
                 (QStringList{u"X11 indisponível; usando Wayland."_s, u"Servidor X não definido (DISPLAY)"_s}));
        // DISPLAY set but no X server behind it.
        const Choice dead = decide(wsl, debian, {}, false);
        QCOMPARE(dead.backend, Backend::wayland);
        QCOMPARE(dead.warning.cause, u"Servidor X sem resposta (DISPLAY=:0)"_s);
    }

    void userChoiceIsKept()
    {
        for (const QString& value : {u"wayland"_s, u"xcb"_s, u"offscreen"_s, QString()}) {
            QMap<QString, QString> env = wsl;
            env.insert(u"QT_QPA_PLATFORM"_s, value);
            QCOMPARE(decide(env, debian, {}, false).backend, Backend::user);
        }
    }

    void neitherX11NorWaylandIsAnError()
    {
        const std::pair<QMap<QString, QString>, QStringList> cases[] = {
            {{}, {}},
            {{{u"DISPLAY"_s, u":0"_s}}, {u"libxcb.so.1"_s}},
            {{{u"DISPLAY"_s, u":0"_s}, {u"WAYLAND_DISPLAY"_s, QString()}}, {}},
        };
        for (const auto& [env, missing] : cases) {
            const Choice choice = decide(env, debian, missing, false);
            QCOMPARE(choice.backend, Backend::none);
            QVERIFY(choice.error.startsWith(u"Sem X11 e sem Wayland. "_s));
            QVERIFY(choice.error.endsWith(u"Ajuda: "_s + helpUrl));
        }
    }
};

QTEST_GUILESS_MAIN(DisplayTests)
#include "display_tests.moc"
