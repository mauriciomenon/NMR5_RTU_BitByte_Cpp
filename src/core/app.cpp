#include "app.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QtGlobal>

#include <cstdio>

namespace app {

namespace {

QString compiler()
{
#if defined(_MSC_FULL_VER)
    return QStringLiteral("MSVC %1.%2.%3")
        .arg(_MSC_FULL_VER / 10000000)
        .arg(_MSC_FULL_VER / 100000 % 100)
        .arg(_MSC_FULL_VER % 100000);
#elif defined(__clang__)
    return QStringLiteral("clang %1.%2.%3").arg(__clang_major__).arg(__clang_minor__).arg(__clang_patchlevel__);
#elif defined(__GNUC__)
    return QStringLiteral("g++ %1.%2.%3").arg(__GNUC__).arg(__GNUC_MINOR__).arg(__GNUC_PATCHLEVEL__);
#else
    return QStringLiteral("?");
#endif
}

} // namespace

QString title()
{
    return QStringLiteral("%1 (%2)").arg(shortName, language);
}

QString windowTitle()
{
    return QStringLiteral("%1 %2 - %3").arg(shortName, version, language);
}

QString subWindowTitle(const QString& name)
{
    return QStringLiteral("%1 - %2").arg(name, shortName);
}

QString buildLabel()
{
    const QString commit = QStringLiteral(NMR5_BUILD_COMMIT);
    const QString date = QStringLiteral(NMR5_BUILD_DATE);
    return commit.isEmpty() || date.isEmpty() ? QStringLiteral("dev")
                                              : QStringLiteral("commit %1 - %2").arg(commit, date);
}

QString runtimeLine()
{
    // MSVC reports a value between C++20 and C++23 for /std:c++latest.
    const QString standard = __cplusplus > 202002L ? QStringLiteral("C++23") : QStringLiteral("C++20");
    return QStringLiteral("%1 (%2), Qt %3").arg(standard, compiler(), QString::fromLatin1(qVersion()));
}

std::optional<QString> logDir()
{
#ifdef Q_OS_WIN
    const QString local = qEnvironmentVariable("LOCALAPPDATA");
    return local.isEmpty() ? std::nullopt : std::optional(local + QStringLiteral("/NMR5"));
#else
    if (const QString state = qEnvironmentVariable("XDG_STATE_HOME"); !state.isEmpty()) {
        return state + QStringLiteral("/nmr5");
    }
    const QString home = qEnvironmentVariable("HOME");
    return home.isEmpty() ? std::nullopt : std::optional(home + QStringLiteral("/.local/state/nmr5"));
#endif
}

void appendLog(const QString& dir, const QString& report)
{
    QDir().mkpath(dir);
    QFile file(dir + QLatin1Char('/') + logFile);
    // One "\n" per report on every system, as the Rust log.
    if (file.open(QIODevice::Append)) {
        file.write(report.toUtf8() + '\n');
    }
}

void logError(const QString& text)
{
    std::fprintf(stderr, "%s\n", text.toLocal8Bit().constData());
    if (const auto dir = logDir()) {
        const QString time = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
        appendLog(*dir, QStringLiteral("---- %1, versao %2\n%3").arg(time, version, text));
    }
}

} // namespace app
