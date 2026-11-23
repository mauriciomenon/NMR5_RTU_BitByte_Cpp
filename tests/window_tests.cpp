#include "AppBackend.h"
#include "AppIcon.h"
#include "DisplayMode.h"
#include "TableProvider.h"

#include <QtTest/QtTest>

#include <QDir>
#include <QFile>
#include <QFont>
#include <QGuiApplication>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickTextDocument>
#include <QQuickWindow>
#include <QScreen>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextDocument>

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
    void converterTextsOnceAndNoOldNames();
    void chartWindowOpens();
    void guideOpensNonModal();
    void displayWarningDialog();
    void windowHasAppIcon();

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

    // One scope line; the exceptions only in the tooltip of the "?" (a click keeps it open).
    QCOMPARE(fieldText(window, "pointScopeNote"), QStringLiteral("Regra do SDRM Secao 21. Para um ponto especifico, o banco e a referencia."));
    auto* hint = window->findChild<QObject*>(QStringLiteral("scopeHint"));
    QVERIFY(hint);
    QCOMPARE(hint->property("text").toString(), QStringLiteral("?"));
    // About one line of the note text high, not a big icon.
    auto* hintItem = qobject_cast<QQuickItem*>(hint);
    QTRY_VERIFY(hintItem->height() > 0);
    QVERIFY2(hintItem->height() <= 20 && hintItem->width() == hintItem->height(), qPrintable(QString::number(hintItem->height())));
    auto* tip = window->findChild<QObject*>(QStringLiteral("scopeTip"));
    QVERIFY(tip);
    QCOMPARE(tip->property("text").toString(),
        QStringLiteral("Excecoes: SEMD1, SEMD3, SEMD4, CAG60, UTRCLP, UTRs pseudo e 4WAY de CD01, ECCANDE e 765kV. "
                       "Ha pontos divergentes tambem em UTRs padrao (ex.: UTR670-1)."));
    QVERIFY(!tip->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(hint, "clicked"));
    QTRY_VERIFY(tip->property("visible").toBool());
    QCOMPARE(tip->property("width").toReal(), 300.0);
    QVERIFY(QMetaObject::invokeMethod(hint, "clicked"));
    QTRY_VERIFY(!tip->property("visible").toBool());

    QCOMPARE(fieldText(window, "pointLabel"), QStringLiteral("Resultado"));
    QCOMPARE(fieldText(window, "pointResult"), QStringLiteral("--"));
    auto* message = window->findChild<QQuickItem*>(QStringLiteral("pointMessage"));
    QVERIFY(message);
    QVERIFY(!message->isVisible());

    // 36086 was an error up to 1.4.0. Enter = "BITBYT -> PNTNO".
    QVERIFY(type(window, "pointField", QStringLiteral("36086")));
    QTest::keyClick(window, Qt::Key_Return);
    QCOMPARE(fieldText(window, "pointLabel"), QStringLiteral("PNTNO do BITBYT 36086"));
    QCOMPARE(fieldText(window, "pointResult"), QStringLiteral("5798"));
    QVERIFY(!message->isVisible());

    QVERIFY(type(window, "pointField", QStringLiteral("7000")));
    QVERIFY(QMetaObject::invokeMethod(window->findChild<QObject*>(QStringLiteral("toPtnoButton")), "clicked"));
    QCOMPARE(fieldText(window, "pointLabel"), QStringLiteral("BITBYT do PNTNO 7000"));
    QCOMPARE(fieldText(window, "pointResult"), QStringLiteral("0"));
    QVERIFY(message->isVisible());
    QCOMPARE(window->property("pointTitle").toString(), QStringLiteral("Aviso"));
    QCOMPARE(window->property("pointMessage").toString(),
        QStringLiteral("Faixa de pseudo ponto: BITBYT 0 nas UTRs padrao. SEMD1, SEMD3 e SEMD4 tem pontos reais aqui."));
    QCOMPARE(message->property("wrapMode").toInt(), 1); // Text.WordWrap: wraps inside the 320 px column
    QTRY_VERIFY2(message->width() <= 320, qPrintable(QString::number(message->width())));

    // PNTNO 0-2047: 2WAY block, or the same number when the point is analog.
    QVERIFY(type(window, "pointField", QStringLiteral("2")));
    QVERIFY(QMetaObject::invokeMethod(window->findChild<QObject*>(QStringLiteral("toPtnoButton")), "clicked"));
    QCOMPARE(fieldText(window, "pointResult"), QStringLiteral("10001"));
    QCOMPARE(window->property("pointTitle").toString(), QStringLiteral("Resultado"));
    QCOMPARE(window->property("pointMessage").toString(),
        QStringLiteral("Bloco 2WAY sem timestamp (Secao 21). Se for analogico (SOANLG): BITBYT = PNTNO."));

    QVERIFY(type(window, "pointField", QStringLiteral("4104")));
    QVERIFY(QMetaObject::invokeMethod(window->findChild<QObject*>(QStringLiteral("toPtnoButton")), "clicked"));
    QCOMPARE(fieldText(window, "pointLabel"), QStringLiteral("Resultado"));
    QCOMPARE(fieldText(window, "pointResult"), QStringLiteral("--"));
    QCOMPARE(fieldText(window, "pointMessage"), QStringLiteral("<b>Erro:</b> Entrada invalida ou fora das faixas do SDRM."));

    QVERIFY(QMetaObject::invokeMethod(window->findChild<QObject*>(QStringLiteral("pointClear")), "clicked"));
    QCOMPARE(fieldText(window, "pointField"), QString());
    QCOMPARE(fieldText(window, "pointLabel"), QStringLiteral("Resultado"));
    QCOMPARE(fieldText(window, "pointResult"), QStringLiteral("--"));
    QVERIFY(!message->isVisible());
}

// Each converter button exists once, and no visible text uses the old field names "PTNO" or "BitByte" (the app
// name "NMR5 RTU BitByte" stays).
void WindowTests::converterTextsOnceAndNoOldNames()
{
    auto* window = loadMain();
    QVERIFY(window);

    QStringList texts{window->title()};
    for (QObject* object : window->findChildren<QObject*>()) {
        for (const char* name : {"text", "title", "placeholderText", "note"}) {
            const QVariant value = object->property(name);
            if (value.typeId() == QMetaType::QString && !value.toString().isEmpty()) {
                texts << value.toString();
            }
        }
    }
    QVERIFY(texts.size() > 50);
    for (QString text : texts) {
        text.remove(QStringLiteral("NMR5 RTU BitByte"));
        QVERIFY2(!text.contains(QStringLiteral("PTNO")) && !text.contains(QStringLiteral("BitByte")), qPrintable(text));
        // REGRA_VISUAL: the arrow on screen is U+2192, never "->".
        QVERIFY2(!text.contains(QStringLiteral("->")), qPrintable(text));
    }

    auto* calcColumn = window->findChild<QQuickItem*>(QStringLiteral("calcScroll"));
    QVERIFY(calcColumn);
    const auto buttonCount = [](QObject* scope, const QString& text) {
        int count = 0;
        for (QObject* object : scope->findChildren<QObject*>()) {
            if (object->inherits("QQuickAbstractButton") && object->property("text").toString() == text) {
                ++count;
            }
        }
        return count;
    };
    QCOMPARE(buttonCount(window, QStringLiteral("BITBYT → PNTNO")), 1);
    QCOMPARE(buttonCount(window, QStringLiteral("PNTNO → BITBYT")), 1);
    QCOMPARE(buttonCount(calcColumn, QStringLiteral("Limpar")), 1);
    QCOMPARE(buttonCount(calcColumn, QStringLiteral("?")), 1);
    QCOMPARE(buttonCount(calcColumn, QStringLiteral("x")), 0);

    // Calculator labels, values and status use the base font of the app, like the converter note.
    const auto fontOf = [window](const char* name) {
        QObject* item = window->findChild<QObject*>(QLatin1String(name));
        return item ? item->property("font").value<QFont>() : QFont();
    };
    const QFont base = fontOf("pointScopeNote");
    for (const char* name : {"pointLabel", "analogStatus", "fieldMeasured", "pointResult"}) {
        const QFont font = fontOf(name);
        QVERIFY2(font.pointSizeF() == base.pointSizeF() && font.pixelSize() == base.pixelSize(), name);
    }
}

// Ajuda > Guia NMR5: a non-modal window, one instance, with guia.html and its 11 figures from the resources.
void WindowTests::guideOpensNonModal()
{
    auto* window = loadMain();
    QVERIFY(window);
    QVERIFY(QTest::qWaitForWindowExposed(window));
    auto* guide = window->findChild<QQuickWindow*>(QStringLiteral("guideWindow"));
    QVERIFY(guide);
    QVERIFY(!guide->isVisible());

    QVERIFY(QMetaObject::invokeMethod(window, "showGuide"));
    QTRY_VERIFY(guide->isVisible());
    QCOMPARE(guide->modality(), Qt::NonModal);
    QCOMPARE(guide->title(), QStringLiteral("Guia NMR5"));
    QCOMPARE(guide->flags() & Qt::WindowType_Mask, Qt::Window);
    QVERIFY(!guide->transientParent());
    QVERIFY(window->isVisible());
    // Opening again raises the same window.
    QVERIFY(QMetaObject::invokeMethod(window, "showGuide"));
    QCOMPARE(window->findChildren<QQuickWindow*>(QStringLiteral("guideWindow")).size(), 1);

    QFile file(QStringLiteral(":/guia/guia.html"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QString html = QString::fromUtf8(file.readAll());
    auto* text = guide->findChild<QQuickItem*>(QStringLiteral("guideText"));
    QVERIFY(text);
    QVERIFY(text->property("length").toInt() > 10000);
    // A new guide opens at the top.
    auto* guideScroll = guide->findChild<QQuickItem*>(QStringLiteral("guideScroll"));
    QVERIFY(guideScroll);
    QTest::qWait(300);
    QCOMPARE(guideScroll->property("contentY").toReal(), 0.0);

    // Every figure is in the resources at 1x (the size the page asks for) and at 2x.
    const QRegularExpression imagePattern(QStringLiteral("<img src=\"([^\"]+)\" width=\"(\\d+)\" height=\"(\\d+)\""));
    int images = 0;
    for (const QRegularExpressionMatch& match : imagePattern.globalMatch(html)) {
        const QString path = QStringLiteral(":/guia/") + match.captured(1);
        const QImage image(path);
        QVERIFY2(!image.isNull(), qPrintable(path));
        QCOMPARE(image.size(), QSize(match.captured(2).toInt(), match.captured(3).toInt()));
        const QImage image2x(QString(path).replace(QStringLiteral(".png"), QStringLiteral("@2x.png")));
        QCOMPARE(image2x.size(), image.size() * 2);
        ++images;
    }
    QCOMPARE(images, 11);
    // The loaded document holds the 11 images.
    auto* document = text->property("textDocument").value<QQuickTextDocument*>();
    QVERIFY(document && document->textDocument());
    int documentImages = 0;
    for (QTextBlock block = document->textDocument()->begin(); block.isValid(); block = block.next()) {
        for (auto fragment = block.begin(); !fragment.atEnd(); ++fragment) {
            documentImages += fragment.fragment().charFormat().isImageFormat() ? 1 : 0;
        }
    }
    QCOMPARE(documentImages, 11);

    // The five contents links scroll down the page, in order.
    auto* scroll = guide->findChild<QQuickItem*>(QStringLiteral("guideScroll"));
    QVERIFY(scroll);
    QTRY_VERIFY(scroll->property("contentHeight").toReal() > scroll->height());
    qreal previous = -1;
    for (const char* anchor : {"visao", "analogicos", "digitais", "exemplos", "glossario"}) {
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(window, "scrollGuideTo", Q_RETURN_ARG(QVariant, ok),
            Q_ARG(QVariant, QString::fromLatin1(anchor))));
        QVERIFY2(ok.toBool(), anchor);
        const qreal y = scroll->property("contentY").toReal();
        QVERIFY2(y > previous, anchor);
        previous = y;
    }
    guide->close();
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

// Linux display warning (REGRA_X11.md): opens at start with the 3 lines, Copiar, Ajuda and OK; Enter and Esc close.
void WindowTests::displayWarningDialog()
{
    QVERIFY(loadMain());
    QVERIFY(!engine->rootObjects().constFirst()->findChild<QObject*>(QStringLiteral("displayWarningDialog"))->property("opened").toBool());

    const DisplayMode::Warning warning
        = DisplayMode::previewWarning(QStringLiteral("PRETTY_NAME=\"Debian GNU/Linux 13 (trixie)\"\nID=debian\n"));
    backend.setProperty("displayWarning", warning.toMap());
    auto* window = loadMain();
    QVERIFY(window);
    QVERIFY(QTest::qWaitForWindowExposed(window));
    auto* dialog = window->findChild<QObject*>(QStringLiteral("displayWarningDialog"));
    QVERIFY(dialog);
    QTRY_VERIFY(dialog->property("opened").toBool());
    QCOMPARE(dialog->property("title").toString(), QStringLiteral("Modo de exibicao"));
    QCOMPARE(fieldText(window, "warningFirstLine"), QStringLiteral("X11 indisponivel; usando Wayland."));
    QCOMPARE(fieldText(window, "warningCause"), QStringLiteral("Servidor X nao definido (DISPLAY)"));
    QCOMPARE(fieldText(window, "warningCommand"), QStringLiteral("sudo apt install xwayland"));
    QVERIFY(fieldText(window, "warningHelp").contains(QStringLiteral("#linux-x11-e-wayland\">Ajuda</a>")));
    auto* ok = window->findChild<QQuickItem*>(QStringLiteral("warningOk"));
    QVERIFY(ok);
    QTRY_VERIFY(ok->hasActiveFocus());
    QTest::keyClick(window, Qt::Key_Return);
    QTRY_VERIFY(!dialog->property("visible").toBool());

    QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
    QTRY_VERIFY(dialog->property("opened").toBool());
    QTest::keyClick(window, Qt::Key_Escape);
    QTRY_VERIFY(!dialog->property("visible").toBool());
    backend.setProperty("displayWarning", QVariantMap());
}

// Title bar and taskbar icon, set as in main.cpp: the PNGs of the resource, small (16 px) to large (256 px).
void WindowTests::windowHasAppIcon()
{
    QGuiApplication::setWindowIcon(appIcon());
    auto* window = loadMain();
    QVERIFY(window);
    const QIcon icon = window->icon();
    QVERIFY(!icon.isNull());
    const QList<QSize> sizes = icon.availableSizes();
    QVERIFY2(sizes.contains(QSize(16, 16)) && sizes.contains(QSize(256, 256)),
        qPrintable(QStringLiteral("%1 sizes").arg(sizes.size())));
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
