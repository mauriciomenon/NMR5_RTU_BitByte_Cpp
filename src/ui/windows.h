#pragma once

// The windows besides the main one (Rust about.rs, guide_window.rs, notice.rs): Sobre, Guia NMR5 and the Linux
// display warning.

#include "display.h"

#include <QDialog>
#include <QMainWindow>
#include <QTextBrowser>

class QLineEdit;

namespace windows {

/// Name of the Sobre window and of its Ajuda entry.
inline const QString aboutName = QStringLiteral("Sobre");
/// Name of the guide window and of its Ajuda entry.
inline const QString guideName = QStringLiteral("Guia NMR5");
inline const QString guideBrowserName = QStringLiteral("Guia no navegador");

/// Ajuda > Sobre, laid out as about.rs: name, version, function, versions, author, license, the code links and OK,
/// which closes it. Not modal: the main window goes on working while it is open.
class AboutWindow : public QDialog {
    Q_OBJECT

public:
    explicit AboutWindow(QWidget* parent);
};

/// The guide's HTML, with the @2x figures on a HiDPI screen.
class GuideBrowser : public QTextBrowser {
    Q_OBJECT

public:
    using QTextBrowser::QTextBrowser;

protected:
    QVariant loadResource(int type, const QUrl& name) override;
};

/// Guia NMR5 in its own window (not modal, minimize, maximize), the light page in every theme.
class GuideWindow : public QMainWindow {
    Q_OBJECT

public:
    GuideWindow();
    GuideBrowser* browser;
};

/// Ajuda > Guia no navegador (and the button of the guide window): the guide written to the user's own app folder
/// (a fixed name in a shared temp folder could be a link planted by another user), opened in the default browser.
void openGuideInBrowser();
/// Writes guia.html and its figures into `dir` (rewritten every time, so a newer app version replaces them) and
/// returns the page path; empty when a file could not be written.
[[nodiscard]] QString writeGuide(const QString& dir);

/// Warning at start (Linux, Wayland used as fallback): 3 short lines, the install command in a selectable field with
/// "Copiar", a clickable "Ajuda" and OK.
class NoticeDialog : public QDialog {
    Q_OBJECT

public:
    NoticeDialog(QWidget* parent, const display::Warning& warning);
    QLineEdit* command = nullptr;
};

} // namespace windows
