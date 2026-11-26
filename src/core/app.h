#pragma once

// Name, version, links, build label and error log of the app (Rust lib.rs).

#include <QString>

#include <optional>

namespace app {

/// The language of this version, in its names ("NMR5 RTU BitByte (C++)", "NMR5 RTU BitByte 2.0.0 - C++").
inline const QString language = QStringLiteral("C++");
inline const QString version = QStringLiteral(NMR5_VERSION);
inline const QString function =
    QStringLiteral("Conversão BITBYTE/PNTNO, calculadora analógica, UTRs e cabos do SCADA NMR5.");
inline const QString author = QStringLiteral("Mauricio Menon");
inline const QString licenseLine = QStringLiteral("Licença: GPL v2 ou posterior");
// Repositories (same names as the other NMR5 RTU BitByte versions).
inline const QString githubUrl = QStringLiteral("https://github.com/mauriciomenon/NMR5_RTU_BitByte_Cpp");
inline const QString gitlabUrl = QStringLiteral("https://gitlab.com/mauricio.menon/nmr5_rtu_bitbyte_cpp");
/// Slug of every binary and package; names the settings file and the installed .desktop file.
inline const QString id = QStringLiteral("nmr5-rtu-bitbyte-cpp");
/// Organization of the settings (%APPDATA%\NMR5) and of the error log (%LOCALAPPDATA%\NMR5).
inline const QString organization = QStringLiteral("NMR5");
/// After the name of every other window ("Sobre - NMR5 RTU BitByte").
inline const QString shortName = QStringLiteral("NMR5 RTU BitByte");
inline const QString logFile = QStringLiteral("nmr5-rtu-bitbyte-cpp-erro.log");

/// Name of the app in Sobre: "NMR5 RTU BitByte (C++)".
[[nodiscard]] QString title();
[[nodiscard]] QString windowTitle();
/// Title of a window other than the main one: "<name> - NMR5 RTU BitByte".
[[nodiscard]] QString subWindowTitle(const QString& name);
/// "commit <full hash> - AAAA-MM-DD" from the official build (the build scripts set the variables), else "dev".
[[nodiscard]] QString buildLabel();
/// Language, compiler and Qt of this build, for Sobre: "C++23 (MSVC 19.52.37029), Qt 6.12.1".
[[nodiscard]] QString runtimeLine();

/// Folder of the error log: Windows %LOCALAPPDATA%\NMR5, else $XDG_STATE_HOME/nmr5 or ~/.local/state/nmr5.
[[nodiscard]] std::optional<QString> logDir();
/// Appends one report to the log in `dir` (created if missing); a log that cannot be written is ignored.
void appendLog(const QString& dir, const QString& report);
/// A problem a run without a terminal would lose: on stderr and in the log, after a line with the time and the
/// version ("---- 2026-11-26 10:00:00, versao 2.0.0").
void logError(const QString& text);

} // namespace app
