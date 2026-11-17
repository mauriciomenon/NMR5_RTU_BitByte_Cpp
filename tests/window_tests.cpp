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

#include <memory>

// Loads qml/Main.qml on the offscreen platform, whose screen is 800x600: smaller than a laptop at 125% scale,
// where the window used to run off the screen.
class WindowTests final : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void mainWindowFitsSmallScreen();
    void calculatorFieldsFollowTheEditedOne();
    void pointConverterShowsResultAndNotes();
    void chartWindowOpens();

private:
    QQuickWindow* loadMain();
    QTemporaryDir importDir;
    AppBackend backend;
    TableProvider tables;
    std::unique_ptr<QQmlApplicationEngine> engine;
};

void WindowTests::initTestCase()
{
    // Module folder NMR5/ with the source QML files and a qmldir like the one qt_add_qml_module writes.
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
}

// A fresh Main.qml for each test, with the context properties main.cpp sets.
QQuickWindow* WindowTests::loadMain()
{
    engine = std::make_unique<QQmlApplicationEngine>();
    engine->addImportPath(importDir.path());
    auto* context = engine->rootContext();
    context->setContextProperty(QStringLiteral("backend"), &backend);
    context->setContextProperty(QStringLiteral("tables"), &tables);
    for (const char* name : {"aboutAppName", "aboutRepoUrl", "aboutGitlabUrl", "aboutAuthor", "aboutAppVersion",
             "aboutQtVersion", "aboutCppStandard", "aboutBuild"}) {
        context->setContextProperty(QString::fromLatin1(name), QStringLiteral("x"));
    }
    engine->loadFromModule(QStringLiteral("NMR5"), QStringLiteral("Main"));
    if (engine->rootObjects().size() != 1) {
        return nullptr;
    }
    return qobject_cast<QQuickWindow*>(engine->rootObjects().constFirst());
}

void WindowTests::mainWindowFitsSmallScreen()
{
    auto* window = loadMain();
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

namespace {

QString fieldText(QQuickWindow* window, const char* name)
{
    QObject* field = window->findChild<QObject*>(QLatin1String(name));
    return field ? field->property("text").toString() : QStringLiteral("<no %1>").arg(QLatin1String(name));
}

// Types like a user (focus, select all, keys): only typing emits textEdited, which drives the recalculation.
bool type(QQuickWindow* window, const char* name, const QString& text)
{
    QObject* field = window->findChild<QObject*>(QLatin1String(name));
    if (!field || !QMetaObject::invokeMethod(field, "forceActiveFocus") || !QMetaObject::invokeMethod(field, "selectAll")) {
        return false;
    }
    for (const QChar character : text) {
        QTest::keyClick(window, character.toLatin1());
    }
    return true;
}

} // namespace

void WindowTests::calculatorFieldsFollowTheEditedOne()
{
    auto* window = loadMain();
    QVERIFY(window);
    QVERIFY(QTest::qWaitForWindowExposed(window));
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));

    // Start: 4-20 mA, unipolar, 0..100, value 50.
    QCOMPARE(fieldText(window, "fieldBias"), QStringLiteral("-25"));
    QCOMPARE(fieldText(window, "fieldScale"), QStringLiteral("100"));
    QCOMPARE(fieldText(window, "fieldCurrent"), QStringLiteral("12"));
    QCOMPARE(fieldText(window, "fieldInt16"), QStringLiteral("19660"));
    QCOMPARE(fieldText(window, "fieldHex16"), QStringLiteral("0x4ccc"));

    // A value typed in "Medido": the other three follow.
    QVERIFY(type(window, "fieldMeasured", QStringLiteral("75")));
    QCOMPARE(fieldText(window, "fieldMeasured"), QStringLiteral("75"));
    QCOMPARE(fieldText(window, "fieldCurrent"), QStringLiteral("16"));
    QCOMPARE(fieldText(window, "fieldInt16"), QStringLiteral("26213"));
    QCOMPARE(fieldText(window, "fieldHex16"), QStringLiteral("0x6665"));

    // BIAS typed: the range follows (4-20: min = (4*BIAS + SCALE)/5); BIAS, SCALE and the value keep their text.
    QVERIFY(type(window, "fieldBias", QStringLiteral("-20")));
    QCOMPARE(fieldText(window, "fieldBias"), QStringLiteral("-20"));
    QCOMPARE(fieldText(window, "fieldScale"), QStringLiteral("100"));
    QCOMPARE(fieldText(window, "fieldRangeInf"), QStringLiteral("4"));
    QCOMPARE(fieldText(window, "fieldRangeSup"), QStringLiteral("100"));
    QCOMPARE(fieldText(window, "fieldMeasured"), QStringLiteral("75"));
    QCOMPARE(fieldText(window, "fieldCurrent"), QStringLiteral("15.8333"));

    // Bipolar forces 0-20 mA (-20..20); the range stays and BIAS/SCALE follow it (BIAS = center).
    QVERIFY(QMetaObject::invokeMethod(window, "setPolarity", Q_ARG(QVariant, QStringLiteral("bipolar"))));
    QCOMPARE(window->property("transducer").toString(), QStringLiteral("0-20"));
    QCOMPARE(fieldText(window, "fieldLimInf"), QStringLiteral("-20"));
    QCOMPARE(fieldText(window, "fieldRangeInf"), QStringLiteral("4"));
    QCOMPARE(fieldText(window, "fieldBias"), QStringLiteral("52"));
    QCOMPARE(fieldText(window, "fieldScale"), QStringLiteral("100"));
    QCOMPARE(fieldText(window, "fieldCurrent"), QStringLiteral("9.58333"));
    // 4-20 mA goes back to unipolar.
    QVERIFY(QMetaObject::invokeMethod(window, "setTransducer", Q_ARG(QVariant, QStringLiteral("4-20"))));
    QCOMPARE(window->property("polarity").toString(), QStringLiteral("unipolar"));
    QCOMPARE(fieldText(window, "fieldLimInf"), QStringLiteral("4"));
    QCOMPARE(fieldText(window, "fieldRangeInf"), QStringLiteral("4"));
    QCOMPARE(fieldText(window, "fieldBias"), QStringLiteral("-20"));

    // Half-typed value: the error goes to the status line and no field is cleared.
    QVERIFY(type(window, "fieldInt16", QStringLiteral("-")));
    QCOMPARE(fieldText(window, "fieldInt16"), QStringLiteral("-"));
    QVERIFY(fieldText(window, "analogStatus").contains(QStringLiteral("INT16 deve ser")));
    QCOMPARE(fieldText(window, "fieldMeasured"), QStringLiteral("75"));
    QCOMPARE(fieldText(window, "fieldBias"), QStringLiteral("-20"));
    QCOMPARE(fieldText(window, "fieldRangeInf"), QStringLiteral("4"));

    // A count typed, then the range: BIAS/SCALE follow the range again and the typed count stays.
    QVERIFY(type(window, "fieldInt16", QStringLiteral("26213")));
    QVERIFY(type(window, "fieldRangeInf", QStringLiteral("0")));
    QCOMPARE(fieldText(window, "fieldRangeInf"), QStringLiteral("0"));
    QCOMPARE(fieldText(window, "fieldBias"), QStringLiteral("-25"));
    QCOMPARE(fieldText(window, "fieldScale"), QStringLiteral("100"));
    QCOMPARE(fieldText(window, "fieldInt16"), QStringLiteral("26213"));
    QCOMPARE(fieldText(window, "fieldMeasured"), QStringLiteral("74.9977"));
    QCOMPARE(fieldText(window, "fieldHex16"), QStringLiteral("0x6665"));

    // Typed limits that match no transducer: "outro", and BIAS/SCALE give no range (not unique).
    QVERIFY(type(window, "fieldLimInf", QStringLiteral("2")));
    QCOMPARE(window->property("transducer").toString(), QStringLiteral("outro"));
    QVERIFY(type(window, "fieldBias", QStringLiteral("-5")));
    QVERIFY(fieldText(window, "analogStatus").contains(QStringLiteral("so com transdutor")));
    QCOMPARE(fieldText(window, "fieldBias"), QStringLiteral("-5"));
    QCOMPARE(fieldText(window, "fieldRangeInf"), QStringLiteral("0"));
    // Limits 4 and 20 typed again: back to 4-20 mA, and BIAS/SCALE follow the range.
    QVERIFY(type(window, "fieldLimInf", QStringLiteral("4")));
    QCOMPARE(window->property("transducer").toString(), QStringLiteral("4-20"));
    QCOMPARE(fieldText(window, "fieldBias"), QStringLiteral("-25"));
}

void WindowTests::pointConverterShowsResultAndNotes()
{
    auto* window = loadMain();
    QVERIFY(window);
    QVERIFY(QTest::qWaitForWindowExposed(window));
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));

    // The fixed notes say which column is which and where the rule holds, and wrap inside the 300 px column.
    QVERIFY(fieldText(window, "pointLegend").contains(QStringLiteral("PTNO (endereco IEC = BITBYT no banco)")));
    QVERIFY(fieldText(window, "pointLegend").contains(QStringLiteral("BitByte (ponto NM = PNTNO no banco)")));
    const QString scope = fieldText(window, "pointScopeNote");
    QVERIFY(scope.startsWith(QStringLiteral("Regra da Secao 21 do SDRM (IEC-870-5 nao balanceado). Vale para as UTRs padrao.")));
    QVERIFY(scope.endsWith(QStringLiteral("os pontos 4WAY usam PNTNO = 4096 + 2 x (BITBYT - 25000).")));
    auto* scopeItem = window->findChild<QQuickItem*>(QStringLiteral("pointScopeNote"));
    QTRY_VERIFY(scopeItem->width() > 0);
    QVERIFY(scopeItem->width() <= 300);
    QVERIFY(scopeItem->property("lineCount").toInt() > 1);

    // 36086 was "Entrada fora dos intervalos validos" up to 1.4.0.
    QVERIFY(type(window, "pointField", QStringLiteral("36086")));
    QVERIFY(QMetaObject::invokeMethod(window->findChild<QObject*>(QStringLiteral("toBitbyteButton")), "clicked"));
    QCOMPARE(fieldText(window, "pointResult"), QStringLiteral("5798"));
    QCOMPARE(fieldText(window, "pointNote"), QString());

    QVERIFY(type(window, "pointField", QStringLiteral("7000")));
    QVERIFY(QMetaObject::invokeMethod(window->findChild<QObject*>(QStringLiteral("toPtnoButton")), "clicked"));
    QCOMPARE(fieldText(window, "pointResult"), QStringLiteral("0"));
    QVERIFY(fieldText(window, "pointNote").startsWith(QStringLiteral("Faixa de pseudo ponto (7000-8192)")));

    QVERIFY(type(window, "pointField", QStringLiteral("4104")));
    QVERIFY(QMetaObject::invokeMethod(window->findChild<QObject*>(QStringLiteral("toPtnoButton")), "clicked"));
    QCOMPARE(fieldText(window, "pointResult"), QStringLiteral("Entrada fora dos intervalos validos"));
    QCOMPARE(fieldText(window, "pointNote"), QString());
}

void WindowTests::chartWindowOpens()
{
    auto* window = loadMain();
    QVERIFY(window);
    QVERIFY(QMetaObject::invokeMethod(window, "showChart"));
    auto* chart = window->findChild<QQuickWindow*>(QStringLiteral("chartWindow"));
    QVERIFY(chart);
    QTRY_VERIFY(chart->isVisible());
    QCOMPARE(chart->property("points").toList().size(), 5);
    QVERIFY(chart->findChild<QQuickItem*>(QStringLiteral("scaleCanvas")));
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
