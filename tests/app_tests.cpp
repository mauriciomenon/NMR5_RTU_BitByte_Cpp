// Names, build label and error log (src/core/app.h), as the Rust lib.rs tests.
#include "app.h"

#include <QFile>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class AppTests : public QObject {
    Q_OBJECT

private slots:
    void titlesAndVersion()
    {
        QCOMPARE(app::windowTitle(), u"NMR5 RTU BitByte "_s + app::version + u" - C++"_s);
        QCOMPARE(app::title(), u"NMR5 RTU BitByte (C++)"_s);
        QCOMPARE(app::subWindowTitle(u"Sobre"_s), u"Sobre - NMR5 RTU BitByte"_s);
        const QString label = app::buildLabel();
        QVERIFY2(label == u"dev" || QRegularExpression(u"^commit [0-9a-f]{40} - \\d{4}-\\d{2}-\\d{2}$"_s).match(label).hasMatch(),
                 qPrintable(label));
        QVERIFY2(app::runtimeLine().startsWith(u"C++23 ("_s), qPrintable(app::runtimeLine()));
        // The Linux menu entry describes the app with the text of Sobre.
        QFile desktop(QStringLiteral(NMR5_SOURCE_DIR "/tools/linux/nmr5-rtu-bitbyte-cpp.desktop"));
        QVERIFY(desktop.open(QIODevice::ReadOnly));
        QVERIFY(QString::fromUtf8(desktop.readAll()).contains(u"Comment="_s + app::function));
    }

    void licenseIsGpl2OrLater()
    {
        // LICENSE is the GPL text byte for byte (CRLF, kept by .gitattributes "LICENSE -text").
        QFile license(QStringLiteral(NMR5_SOURCE_DIR "/LICENSE"));
        QVERIFY(license.open(QIODevice::ReadOnly));
        QCOMPARE(license.readLine().trimmed(), QByteArray("GNU GENERAL PUBLIC LICENSE"));
        QCOMPARE(license.readLine().trimmed(), QByteArray("Version 2, June 1991"));
    }

    void logCreatesTheFolderAndAppends()
    {
        QTemporaryDir root;
        const QString dir = root.path() + u"/a/b"_s;
        app::appendLog(dir, u"primeiro"_s);
        app::appendLog(dir, u"segundo"_s);
        QFile file(dir + u'/' + app::logFile);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(file.readAll()).split(u'\n', Qt::SkipEmptyParts), (QStringList{u"primeiro"_s, u"segundo"_s}));
        // A folder that cannot be created (a file is in the way) is ignored, no crash.
        app::appendLog(dir + u'/' + app::logFile + u"/x"_s, u"nada"_s);
        const auto logDir = app::logDir();
        QVERIFY(logDir && (logDir->endsWith(u"NMR5"_s) || logDir->endsWith(u"nmr5"_s)));
    }
};

QTEST_GUILESS_MAIN(AppTests)
#include "app_tests.moc"
