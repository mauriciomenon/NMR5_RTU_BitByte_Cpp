// NMR5 RTU BitByte (C++): the Qt Widgets app (Rust main.rs main()).
#include "app.h"
#include "app_icon.h"
#include "display.h"
#include "main_window.h"
#include "theme.h"
#include "ui.h"

#include <QApplication>
#include <QTabWidget>
#include <QTimer>

#include <cstdlib>
#include <exception>
#include <new>
#include <optional>

namespace {

/// Every event goes through notify: an exception a handler lets out goes to the log and the app goes on (owner rule:
/// close only on a critical event); out of memory ends it with exit code 1. Qt does not carry exceptions through the
/// event loop, so this is the one place that catches them.
class Application : public QApplication {
public:
    using QApplication::QApplication;

    bool notify(QObject* receiver, QEvent* event) override
    {
        try {
            return QApplication::notify(receiver, event);
        } catch (const std::bad_alloc&) {
            app::logError(QStringLiteral("memoria esgotada"));
            QCoreApplication::exit(1);
        } catch (const std::exception& error) {
            app::logError(QStringLiteral("erro: %1").arg(QString::fromLocal8Bit(error.what())));
        } catch (...) {
            app::logError(QStringLiteral("erro desconhecido"));
        }
        return false;
    }
};

} // namespace

int main(int argc, char* argv[])
{
    // A crash outside the event loop (an exception nothing caught) is logged before the process ends.
    std::set_terminate([] {
        app::logError(QStringLiteral("encerrado por erro fatal (std::terminate)"));
        std::abort();
    });
    qInstallMessageHandler(ui::qtMessage);
#ifdef Q_OS_LINUX
    // X11 first, Wayland as the fallback (REGRA_X11.md); neither: message on stderr and in the log, exit code 2.
    const display::Choice choice = display::choose();
    if (choice.backend == display::Backend::none) {
        app::logError(choice.error);
        return 2;
    }
#endif
    // Exact scale factors (125%, 150%): Qt draws text and widgets at the real DPI, no rounding nor bitmap stretch.
    QApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
    Application application(argc, argv);
    // The application's style (it only changes menu bar items), so the theme style sheet on the QApplication wraps it
    // as every other widget.
    QApplication::setStyle(new ui::MenuBarStyle);
    // No application display name: Qt would append it to every window title; each title is set in full instead.
    QApplication::setApplicationName(app::id);
    QApplication::setApplicationVersion(QStringLiteral(NMR5_VERSION));
    // Linux desktops match the window to the installed .desktop file (icon, taskbar grouping).
    QApplication::setDesktopFileName(app::id);
    QApplication::setWindowIcon(appIcon());
    const QStringList args = QApplication::arguments();
    // The theme of the last run; "--theme KEY" (capture scripts) shows another one for this run only, not saved.
    theme::set(theme::load());
    if (const auto index = theme::indexOf(argument(args, QStringLiteral("--theme")))) {
        theme::set(*index);
    }
    MainWindow window;
    // "--tab N" opens tab N (0-4): a capture script shows a tab without clicking.
    bool ok = false;
    const int tab = argument(args, QStringLiteral("--tab")).toInt(&ok);
    if (ok && tab >= 0 && tab < window.tabWidget->count()) {
        window.tabWidget->setCurrentIndex(tab);
    }
    window.show();
    // From the event loop, as any other action: an error there goes to the log and the open window stays.
    QTimer::singleShot(0, &window, [&window, args] { window.applyArguments(args); });
    std::optional<display::Warning> warning;
    if (args.contains(QStringLiteral("--display-warning")) || qEnvironmentVariable(display::previewVar) == u"1") {
#ifdef Q_OS_LINUX
        warning = display::previewWarning(display::readOsRelease());
#else
        warning = display::previewWarning({});
#endif
    }
#ifdef Q_OS_LINUX
    else if (choice.backend != display::Backend::user && QApplication::platformName() != u"xcb") {
        warning = choice.warning;
    }
#endif
    if (warning) {
        // Terminal, log file and the dialog: the same text, repeated at every start while the cause stays.
        app::logError(warning->text());
        QTimer::singleShot(0, &window, [&window, w = *warning] {
            auto* notice = new windows::NoticeDialog(&window, w);
            notice->setAttribute(Qt::WA_DeleteOnClose);
            notice->open();
        });
    }
    return QApplication::exec();
}
