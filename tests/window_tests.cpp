#include "AppBackend.h"
#include "TableProvider.h"

#include <QtTest/QtTest>

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QScreen>
#include <QTemporaryDir>

// Loads qml/Main.qml on the offscreen platform, whose screen is 800x600: smaller than a laptop at 125% scale,
// where the window used to run off the screen.
class WindowTests final : public QObject {
    Q_OBJECT

private slots:
    void mainWindowFitsSmallScreen();
};

void WindowTests::mainWindowFitsSmallScreen()
{
    // Module folder NMR5/ with the source QML files and a qmldir like the one qt_add_qml_module writes.
    QTemporaryDir importDir;
    QVERIFY(importDir.isValid());
    QDir moduleDir(importDir.path());
    QVERIFY(moduleDir.mkdir(QStringLiteral("NMR5")) && moduleDir.cd(QStringLiteral("NMR5")));
    QString qmldir = QStringLiteral("module NMR5\n");
    const QDir sourceDir(QStringLiteral(NMR5_SOURCE_DIR "/qml"));
    for (const QFileInfo& file : sourceDir.entryInfoList({QStringLiteral("*.qml")}, QDir::Files)) {
        QVERIFY(QFile::copy(file.filePath(), moduleDir.filePath(file.fileName())));
        qmldir += (file.baseName() == QStringLiteral("Theme") ? QStringLiteral("singleton ") : QString())
            + QStringLiteral("%1 1.0 %2\n").arg(file.baseName(), file.fileName());
    }
    QFile qmldirFile(moduleDir.filePath(QStringLiteral("qmldir")));
    QVERIFY(qmldirFile.open(QIODevice::WriteOnly));
    qmldirFile.write(qmldir.toUtf8());
    qmldirFile.close();

    AppBackend backend;
    TableProvider tables;
    QQmlApplicationEngine engine;
    engine.addImportPath(importDir.path());
    auto* context = engine.rootContext();
    context->setContextProperty(QStringLiteral("backend"), &backend);
    context->setContextProperty(QStringLiteral("tables"), &tables);
    for (const char* name : {"aboutAppName", "aboutRepoUrl", "aboutAuthor", "aboutAppVersion", "aboutQtVersion",
             "aboutCppStandard", "aboutBuild"}) {
        context->setContextProperty(QString::fromLatin1(name), QString());
    }
    engine.loadFromModule(QStringLiteral("NMR5"), QStringLiteral("Main"));
    QCOMPARE(engine.rootObjects().size(), 1);
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    QVERIFY(window);

    const QRect available = window->screen()->availableGeometry();
    QVERIFY2(window->height() < available.height(),
        qPrintable(QStringLiteral("window %1 px, screen %2 px").arg(window->height()).arg(available.height())));
    QVERIFY(window->minimumHeight() < available.height());
    QVERIFY(window->width() <= available.width());
    QVERIFY(window->minimumWidth() <= available.width());

    // The calculator column is taller than this window, so it must scroll down to its last rows.
    auto* calcScroll = window->findChild<QQuickItem*>(QStringLiteral("calcScroll"));
    QVERIFY(calcScroll);
    QTRY_VERIFY(calcScroll->height() > 0);
    QVERIFY(calcScroll->property("contentHeight").toReal() > calcScroll->height());
    QVERIFY(calcScroll->property("interactive").toBool());
}

int main(int argc, char* argv[])
{
    // No window on the desktop of whoever runs the tests, and a known small screen.
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Fusion"));
    WindowTests tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "window_tests.moc"
