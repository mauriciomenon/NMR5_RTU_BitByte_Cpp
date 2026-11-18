#pragma once

#include <QMap>
#include <QString>
#include <QStringList>
#include <QVariantMap>

// Linux display (REGRA_X11.md): X11 first, Wayland only as a fallback with a warning at start.
// Qt 6 tries the platforms of QT_QPA_PLATFORM in order, so "xcb;wayland" gives X11 with Wayland as the fallback.
// The decision is made before QGuiApplication: whether X11 can work (DISPLAY, the X server, the system libraries
// of the xcb plugin) and, when it cannot, the warning text or, with no Wayland either, the error for stderr.
namespace DisplayMode {

inline constexpr char Platforms[] = "xcb;wayland";
inline constexpr char Title[] = "Modo de exibicao";
inline constexpr char FirstLine[] = "X11 indisponivel; usando Wayland.";
inline constexpr char HelpUrl[] = "https://github.com/mauriciomenon/NMR5_RTU_BitByte_Cpp#linux-x11-e-wayland";
// Shows the warning on any platform (as if DISPLAY were missing): screenshots and manual checks only.
inline constexpr char PreviewVar[] = "NMR5_DISPLAY_WARNING_PREVIEW";

struct Warning {
    QString cause;
    // PRETTY_NAME and install command; both empty for a distro family not in the table.
    QString distro;
    QString command;

    [[nodiscard]] QStringList lines() const;
    // Terminal: no link to click there, so the address goes in full.
    [[nodiscard]] QString text() const;
    // For QML: title, firstLine, cause, distro, command, helpUrl.
    [[nodiscard]] QVariantMap toMap() const;
    bool operator==(const Warning&) const = default;
};

enum class Backend {
    User, // QT_QPA_PLATFORM set by the user: kept as is, no warning.
    Xcb,
    Wayland,
    None, // no X11 and no Wayland: error, exit code 2.
};

struct Choice {
    Backend backend = Backend::User;
    // Shown when Qt does not end on xcb: the expected fallback, or the X server failing after all.
    Warning warning;
    QString error;
};

// env: the variables that are set (an empty value counts as set); osRelease: /etc/os-release text;
// missing: X11 libraries that do not load; xServer: the X server answered on DISPLAY.
[[nodiscard]] Choice decide(const QMap<QString, QString>& env, const QString& osRelease, const QStringList& missing,
    bool xServer);
// The warning as shown without DISPLAY, for PreviewVar.
[[nodiscard]] Warning previewWarning(const QString& osRelease);
[[nodiscard]] QString osField(const QString& osRelease, const QString& key);

#ifdef Q_OS_LINUX
// Decision for this machine; sets QT_QPA_PLATFORM when the user did not.
[[nodiscard]] Choice choose();
[[nodiscard]] QString readOsRelease();
#endif

} // namespace DisplayMode
