#include "AppBackend.h"
#include "TableProvider.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QtGlobal>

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

QString buildToolsLabel()
{
    return QStringLiteral("CMake, Ninja/CTest, macdeployqt/windeployqt");
}

} // namespace

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("NMR5"));
    QGuiApplication::setApplicationName(QStringLiteral("NMR5 RTU"));
    // Organization and application names stay as they are: they name the settings and data folders.
    // Qt appends the display name to a window title that does not end with it, so it carries the version
    // and the title is exactly "<name> <version>".
    QGuiApplication::setApplicationDisplayName(QStringLiteral(NMR5_DISPLAY_NAME " " NMR5_VERSION));
    // Lets Linux desktops match the window to the installed .desktop file (icon, taskbar grouping).
    QGuiApplication::setDesktopFileName(QStringLiteral(NMR5_SLUG));
    QGuiApplication::setApplicationVersion(QStringLiteral(NMR5_VERSION));
    QQuickStyle::setStyle(QStringLiteral("Fusion"));

    AppBackend backend;
    TableProvider tables;
    QQmlApplicationEngine engine;
    auto context = engine.rootContext();
    context->setContextProperty(QStringLiteral("backend"), &backend);
    context->setContextProperty(QStringLiteral("tables"), &tables);
    context->setContextProperty(QStringLiteral("aboutAppName"), QStringLiteral(NMR5_DISPLAY_NAME));
    context->setContextProperty(QStringLiteral("aboutRepoUrl"), QStringLiteral(NMR5_REPO_URL));
    context->setContextProperty(QStringLiteral("aboutAuthor"), QStringLiteral("Mauricio Menon"));
    context->setContextProperty(QStringLiteral("aboutAppVersion"), QGuiApplication::applicationVersion());
    context->setContextProperty(QStringLiteral("aboutQtVersion"), QString::fromLatin1(qVersion()));
    context->setContextProperty(QStringLiteral("aboutCppStandard"), cppStandardLabel());
    context->setContextProperty(QStringLiteral("aboutBuildTools"), buildToolsLabel());
    engine.loadFromModule(QStringLiteral("NMR5"), QStringLiteral("Main"));

    if (engine.rootObjects().isEmpty()) {
        return 1;
    }
    return app.exec();
}
