#include "DisplayMode.h"

#include <QFile>

#include <array>

#ifdef Q_OS_LINUX
#include <dlfcn.h>
#endif

namespace DisplayMode {

namespace {

// X11 libraries of the xcb platform plugin (ldd plugins/platforms/libqxcb.so and lib/libQt6XcbQpa.so.6 of the
// Debian build, Qt 6.8.2, 2026-11-18), with the package of each in Debian/Ubuntu, Fedora/RHEL, Arch and openSUSE.
// The zip/.run carry part of them in lib/ (found through LD_LIBRARY_PATH); libxcb, libX11, libX11-xcb and
// libxcb-randr/shm/sync/xfixes always come from the system, and the .deb takes all of them from the system.
struct Library {
    const char* name;
    std::array<const char*, 4> packages;
};
constexpr Library X11Libraries[] = {
    {"libxcb.so.1", {"libxcb1", "libxcb", "libxcb", "libxcb1"}},
    {"libX11.so.6", {"libx11-6", "libX11", "libx11", "libX11-6"}},
    {"libX11-xcb.so.1", {"libx11-xcb1", "libX11-xcb", "libx11", "libX11-xcb1"}},
    {"libxkbcommon-x11.so.0", {"libxkbcommon-x11-0", "libxkbcommon-x11", "libxkbcommon-x11", "libxkbcommon-x11-0"}},
    {"libxcb-cursor.so.0", {"libxcb-cursor0", "xcb-util-cursor", "xcb-util-cursor", "libxcb-cursor0"}},
    {"libxcb-icccm.so.4", {"libxcb-icccm4", "xcb-util-wm", "xcb-util-wm", "libxcb-icccm4"}},
    {"libxcb-image.so.0", {"libxcb-image0", "xcb-util-image", "xcb-util-image", "libxcb-image0"}},
    {"libxcb-keysyms.so.1", {"libxcb-keysyms1", "xcb-util-keysyms", "xcb-util-keysyms", "libxcb-keysyms1"}},
    {"libxcb-render-util.so.0", {"libxcb-render-util0", "xcb-util-renderutil", "xcb-util-renderutil", "libxcb-render-util0"}},
    {"libxcb-util.so.1", {"libxcb-util1", "xcb-util", "xcb-util", "libxcb-util1"}},
    {"libxcb-randr.so.0", {"libxcb-randr0", "libxcb", "libxcb", "libxcb-randr0"}},
    {"libxcb-render.so.0", {"libxcb-render0", "libxcb", "libxcb", "libxcb-render0"}},
    {"libxcb-shape.so.0", {"libxcb-shape0", "libxcb", "libxcb", "libxcb-shape0"}},
    {"libxcb-shm.so.0", {"libxcb-shm0", "libxcb", "libxcb", "libxcb-shm0"}},
    {"libxcb-sync.so.1", {"libxcb-sync1", "libxcb", "libxcb", "libxcb-sync1"}},
    {"libxcb-xfixes.so.0", {"libxcb-xfixes0", "libxcb", "libxcb", "libxcb-xfixes0"}},
    {"libxcb-xkb.so.1", {"libxcb-xkb1", "libxcb", "libxcb", "libxcb-xkb1"}},
};
// Same family order as the packages above: installer and the X server of a Wayland desktop (XWayland).
constexpr std::array<const char*, 4> Installers = {"sudo apt install", "sudo dnf install", "sudo pacman -S", "sudo zypper install"};
constexpr std::array<const char*, 4> XWayland = {"xwayland", "xorg-x11-server-Xwayland", "xorg-xwayland", "xwayland"};

// Index in the family tables from ID, then ID_LIKE; -1 for any other distro.
int family(const QString& osRelease)
{
    const QString ids = osField(osRelease, QStringLiteral("ID")) + QLatin1Char(' ') + osField(osRelease, QStringLiteral("ID_LIKE"));
    for (const QString& id : ids.split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
        if (id == QStringLiteral("debian") || id == QStringLiteral("ubuntu")) {
            return 0;
        }
        if (id == QStringLiteral("fedora") || id == QStringLiteral("rhel") || id == QStringLiteral("centos")) {
            return 1;
        }
        if (id == QStringLiteral("arch")) {
            return 2;
        }
        if (id.startsWith(QStringLiteral("opensuse")) || id == QStringLiteral("suse") || id == QStringLiteral("sles")) {
            return 3;
        }
    }
    return -1;
}

} // namespace

QStringList Warning::lines() const
{
    QStringList result{QString::fromLatin1(FirstLine), cause};
    if (!command.isEmpty()) {
        result.append(distro + QStringLiteral(": ") + command);
    }
    return result;
}

QString Warning::text() const
{
    return (lines() << QStringLiteral("Ajuda: ") + QString::fromLatin1(HelpUrl)).join(QLatin1Char('\n'));
}

QVariantMap Warning::toMap() const
{
    return {
        {QStringLiteral("title"), QString::fromLatin1(Title)},
        {QStringLiteral("firstLine"), QString::fromLatin1(FirstLine)},
        {QStringLiteral("cause"), cause},
        {QStringLiteral("distro"), distro},
        {QStringLiteral("command"), command},
        {QStringLiteral("helpUrl"), QString::fromLatin1(HelpUrl)},
    };
}

QString osField(const QString& osRelease, const QString& key)
{
    for (const QString& line : osRelease.split(QLatin1Char('\n'))) {
        const qsizetype equal = line.indexOf(QLatin1Char('='));
        if (equal > 0 && line.left(equal).trimmed() == key) {
            QString value = line.mid(equal + 1).trimmed();
            while (!value.isEmpty() && (value.front() == QLatin1Char('"') || value.front() == QLatin1Char('\''))) {
                value.remove(0, 1);
            }
            while (!value.isEmpty() && (value.back() == QLatin1Char('"') || value.back() == QLatin1Char('\''))) {
                value.chop(1);
            }
            return value;
        }
    }
    return {};
}

Choice decide(const QMap<QString, QString>& env, const QString& osRelease, const QStringList& missing, bool xServer)
{
    if (env.contains(QStringLiteral("QT_QPA_PLATFORM"))) {
        return {.backend = Backend::User};
    }
    const QString display = env.value(QStringLiteral("DISPLAY"));
    const QString wayland = env.value(QStringLiteral("WAYLAND_DISPLAY"));
    Warning warning;
    if (display.isEmpty()) {
        warning.cause = QStringLiteral("Servidor X nao definido (DISPLAY)");
    } else if (!missing.isEmpty()) {
        warning.cause = missing.join(QStringLiteral(", ")) + (missing.size() > 1 ? QStringLiteral(" nao instaladas") : QStringLiteral(" nao instalada"));
    } else {
        warning.cause = QStringLiteral("Servidor X sem resposta (DISPLAY=%1)").arg(display);
    }
    const int index = family(osRelease);
    if (index >= 0) {
        QStringList packages;
        if (!display.isEmpty() && !missing.isEmpty()) {
            for (const Library& library : X11Libraries) {
                const QString package = QString::fromLatin1(library.packages[index]);
                if (missing.contains(QString::fromLatin1(library.name)) && !packages.contains(package)) {
                    packages.append(package);
                }
            }
        } else {
            packages.append(QString::fromLatin1(XWayland[index]));
        }
        const QString name = osField(osRelease, QStringLiteral("PRETTY_NAME"));
        warning.distro = name.isEmpty() ? QStringLiteral("Linux") : name;
        warning.command = QString::fromLatin1(Installers[index]) + QLatin1Char(' ') + packages.join(QLatin1Char(' '));
    }
    if (!display.isEmpty() && missing.isEmpty() && xServer) {
        return {.backend = Backend::Xcb, .warning = warning};
    }
    if (wayland.isEmpty()) {
        return {.backend = Backend::None,
            .error = QStringLiteral("Sem X11 e sem Wayland. %1; WAYLAND_DISPLAY nao definido. Ajuda: %2")
                         .arg(warning.cause, QString::fromLatin1(HelpUrl))};
    }
    return {.backend = Backend::Wayland, .warning = warning};
}

Warning previewWarning(const QString& osRelease)
{
    return decide({{QStringLiteral("WAYLAND_DISPLAY"), QStringLiteral("wayland-0")}}, osRelease, {}, false).warning;
}

#ifdef Q_OS_LINUX

namespace {

QStringList missingX11Libraries()
{
    QStringList missing;
    for (const Library& library : X11Libraries) {
        void* handle = dlopen(library.name, RTLD_LAZY | RTLD_LOCAL);
        if (handle) {
            dlclose(handle);
        } else {
            missing.append(QString::fromLatin1(library.name));
        }
    }
    return missing;
}

// xcb_connect on DISPLAY: the X server is there (only called when libxcb loads).
bool xServerAnswers()
{
    void* xcb = dlopen("libxcb.so.1", RTLD_LAZY | RTLD_LOCAL);
    if (!xcb) {
        return false;
    }
    using Connect = void* (*)(const char*, int*);
    using HasError = int (*)(void*);
    using Disconnect = void (*)(void*);
    const auto connect = reinterpret_cast<Connect>(dlsym(xcb, "xcb_connect"));
    const auto hasError = reinterpret_cast<HasError>(dlsym(xcb, "xcb_connection_has_error"));
    const auto disconnect = reinterpret_cast<Disconnect>(dlsym(xcb, "xcb_disconnect"));
    bool answers = false;
    if (connect && hasError && disconnect) {
        void* connection = connect(nullptr, nullptr);
        answers = hasError(connection) == 0;
        disconnect(connection);
    }
    dlclose(xcb);
    return answers;
}

} // namespace

QString readOsRelease()
{
    for (const char* path : {"/etc/os-release", "/usr/lib/os-release"}) {
        QFile file(QString::fromLatin1(path));
        if (file.open(QIODevice::ReadOnly)) {
            return QString::fromUtf8(file.readAll());
        }
    }
    return {};
}

Choice choose()
{
    QMap<QString, QString> env;
    for (const char* name : {"QT_QPA_PLATFORM", "DISPLAY", "WAYLAND_DISPLAY"}) {
        if (qEnvironmentVariableIsSet(name)) {
            env.insert(QString::fromLatin1(name), qEnvironmentVariable(name));
        }
    }
    const bool display = !env.value(QStringLiteral("DISPLAY")).isEmpty();
    const QStringList missing = display ? missingX11Libraries() : QStringList();
    const bool answers = display && missing.isEmpty() && xServerAnswers();
    Choice choice = decide(env, readOsRelease(), missing, answers);
    if (choice.backend == Backend::Xcb || choice.backend == Backend::Wayland) {
        qputenv("QT_QPA_PLATFORM", Platforms);
    }
    return choice;
}

#endif

} // namespace DisplayMode
