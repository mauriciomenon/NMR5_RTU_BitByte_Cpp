#include "AppBackend.h"
#include "AppIcon.h"
#include "DisplayMode.h"
#include "TableProvider.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QtGlobal>

#include <cstdio>
#include <optional>

namespace
{

QString cppStandardLabel()
{
#if __cplusplus >= 202002L
    return QStringLiteral("C++20");
#else
    return QStringLiteral("C++");
#endif
}

// "build <N> (<AAAA-MM-DD>)" from the official build (CMakeLists.txt), else "build dev".
QString buildLabel()
{
    const QString number = QStringLiteral(NMR5_BUILD_NUMBER);
    return number.isEmpty() ? QStringLiteral("build dev")
                            : QStringLiteral("build %1 (%2)").arg(number, QStringLiteral(NMR5_BUILD_DATE));
}

} // namespace

int main(int argc, char* argv[])
{
#ifdef Q_OS_LINUX
    // X11 first, Wayland as the fallback (REGRA_X11.md); neither: message on stderr and exit code 2.
    const DisplayMode::Choice display = DisplayMode::choose();
    if (display.backend == DisplayMode::Backend::None) {
        std::fprintf(stderr, "%s\n", qPrintable(display.error));
        return 2;
    }
#endif
    // Crisp text on HiDPI screens: the exact screen scale (125%, 150%...) instead of a rounded one, and glyphs
    // rasterized by the platform at that scale instead of scaled distance-field glyphs. Qt 6 makes the process
    // per-monitor DPI aware (v2) on Windows by itself.
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
    QQuickWindow::setTextRenderType(QQuickWindow::NativeTextRendering);
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("NMR5"));
    QGuiApplication::setApplicationName(QStringLiteral("NMR5 RTU"));
    // Organization and application names stay as they are: they name the settings and data folders.
    // Qt appends the display name to a window title that does not end with it, so it carries the version
    // and the title is exactly "NMR5 RTU BitByte <version> - C++" (same form in the Java and Python apps).
    // Install names (NMR5_DISPLAY_NAME) do not change.
    QGuiApplication::setApplicationDisplayName(QStringLiteral("NMR5 RTU BitByte " NMR5_VERSION " - C++"));
    // Lets Linux desktops match the window to the installed .desktop file (icon, taskbar grouping).
    QGuiApplication::setDesktopFileName(QStringLiteral(NMR5_SLUG));
    QGuiApplication::setWindowIcon(appIcon());
    QGuiApplication::setApplicationVersion(QStringLiteral(NMR5_VERSION));
    QQuickStyle::setStyle(QStringLiteral("Fusion"));

    AppBackend backend;
    TableProvider tables;
    // Display warning: Wayland took the place of X11 (repeated at every start while the cause stays), or the
    // preview variable for screenshots. The same text goes to the terminal.
    std::optional<DisplayMode::Warning> warning;
#ifdef Q_OS_LINUX
    if (qEnvironmentVariable(DisplayMode::PreviewVar) == QStringLiteral("1")) {
        warning = DisplayMode::previewWarning(DisplayMode::readOsRelease());
    } else if (display.backend != DisplayMode::Backend::User && QGuiApplication::platformName() != QStringLiteral("xcb")) {
        warning = display.warning;
    }
#endif
    if (warning) {
        std::fprintf(stderr, "%s\n", qPrintable(warning->text()));
        backend.setProperty("displayWarning", warning->toMap());
    }
    QQmlApplicationEngine engine;
    auto context = engine.rootContext();
    context->setContextProperty(QStringLiteral("backend"), &backend);
    context->setContextProperty(QStringLiteral("tables"), &tables);
    context->setContextProperty(QStringLiteral("aboutAppName"), QStringLiteral(NMR5_DISPLAY_NAME));
    context->setContextProperty(QStringLiteral("aboutRepoUrl"), QStringLiteral(NMR5_REPO_URL));
    context->setContextProperty(QStringLiteral("aboutGitlabUrl"), QStringLiteral(NMR5_GITLAB_URL));
    context->setContextProperty(QStringLiteral("aboutAuthor"), QStringLiteral("Mauricio Menon"));
    context->setContextProperty(QStringLiteral("aboutAppVersion"), QGuiApplication::applicationVersion());
    context->setContextProperty(QStringLiteral("aboutQtVersion"), QString::fromLatin1(qVersion()));
    context->setContextProperty(QStringLiteral("aboutCppStandard"), cppStandardLabel());
    context->setContextProperty(QStringLiteral("aboutBuild"), buildLabel());
    engine.loadFromModule(QStringLiteral("NMR5"), QStringLiteral("Main"));

    if (engine.rootObjects().isEmpty()) {
        return 1;
    }
    return app.exec();
}
