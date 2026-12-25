#pragma once

// Linux display (REGRA_X11.md, Rust display.rs): X11 first, Wayland only as a fallback with a warning at start.
// Qt 6 tries the platforms of QT_QPA_PLATFORM in order, so "xcb;wayland" gives X11 with Wayland as the fallback.
// The decision is made before QApplication: whether X11 can work (DISPLAY, the X server, the system libraries of the
// xcb plugin) and, when it cannot, the warning text or, with no Wayland either, the error for stderr (exit code 2).

#include <QMap>
#include <QString>
#include <QStringList>

namespace display {

inline constexpr char platforms[] = "xcb;wayland";
inline constexpr char waylandFirst[] = "wayland;xcb";
inline const QString title = QStringLiteral("Modo de exibição");
inline const QString firstLine = QStringLiteral("X11 indisponível; usando Wayland.");
inline const QString helpUrl = QStringLiteral("https://github.com/mauriciomenon/NMR5_RTU_BitByte_Cpp#linux-x11-e-wayland");
/// Shows the warning on any platform (as if DISPLAY were missing): screenshots and manual checks only.
inline constexpr char previewVar[] = "NMR5_DISPLAY_WARNING_PREVIEW";

/// Fallback warning: 3 short lines; the dialog adds a clickable "Ajuda" and "Copiar".
struct Warning {
    /// Line 2, the fact itself: "Servidor X não definido (DISPLAY)".
    QString cause;
    /// PRETTY_NAME and the install command; both empty for a distro family not in the table.
    QString distro;
    QString command;

    [[nodiscard]] QStringList lines() const;
    /// Terminal and log (no link to click there, so the address goes in full).
    [[nodiscard]] QString text() const;
    bool operator==(const Warning&) const = default;
};

enum class Backend {
    user, // QT_QPA_PLATFORM set by the user: kept as is, no warning.
    xcb,
    wayland,
    none, // no X11 and no Wayland: error, exit code 2.
};

struct Choice {
    Backend backend = Backend::user;
    /// Shown when Qt does not end on xcb: the expected fallback, or the X server failing after all.
    Warning warning;
    QString error;
};

/// env: the variables that are set; osRelease: /etc/os-release text; missing: X11 libraries that do not load;
/// xServer: the X server answered on DISPLAY.
[[nodiscard]] Choice decide(const QMap<QString, QString>& env, const QString& osRelease, const QStringList& missing,
                            bool xServer);
/// The warning as shown without DISPLAY, for previewVar.
[[nodiscard]] Warning previewWarning(const QString& osRelease);
[[nodiscard]] QString osField(const QString& osRelease, const QString& key);

#ifdef Q_OS_LINUX
/// Decision for this machine; sets QT_QPA_PLATFORM when the user did not.
[[nodiscard]] Choice choose();
[[nodiscard]] QString readOsRelease();
#endif

} // namespace display
