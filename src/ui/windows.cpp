#include "windows.h"

#include "app.h"
#include "data.h"
#include "theme.h"
#include "ui.h"

#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTextDocument>
#include <QVBoxLayout>

namespace windows {

namespace {

const QString guideDir = QStringLiteral(":/guia");

QLabel* aboutLine(QVBoxLayout* layout, const QString& text, const QString& name = {})
{
    auto* label = new QLabel(text);
    label->setObjectName(name);
    label->setMinimumHeight(ui::line14);
    // Every text can be selected and copied.
    ui::makeSelectable(label);
    layout->addWidget(label);
    return label;
}

} // namespace

AboutWindow::AboutWindow(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(app::subWindowTitle(aboutName));
    // 600 px as about.rs: the official build line fits the 560 px inside on one line.
    setFixedSize(600, 412);
    setAttribute(Qt::WA_DeleteOnClose);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(8);
    // 20 px title: a GPUI line of 1.618 x 20 = 32 px, as about.rs.
    aboutLine(layout, app::title(), QStringLiteral("aboutTitle"))->setMinimumHeight(32);
    // A hash of only wide digits would not fit: the line wraps instead of cutting the date.
    aboutLine(layout, QStringLiteral("Versão %1 - %2").arg(app::version, app::buildLabel()), QStringLiteral("aboutVersion"))
        ->setWordWrap(true);
    aboutLine(layout, app::function, QStringLiteral("aboutMuted"));
    layout->addSpacing(8);
    aboutLine(layout, app::runtimeLine());
    aboutLine(layout, QStringLiteral("Autor: %1").arg(app::author));
    aboutLine(layout, app::licenseLine);
    layout->addSpacing(8);
    layout->addWidget(ui::rule());
    aboutLine(layout, QStringLiteral("Código"));
    for (const auto& [name, url] : {std::pair{QStringLiteral("GitHub"), app::githubUrl},
                                    std::pair{QStringLiteral("GitLab"), app::gitlabUrl}}) {
        auto* row = new QHBoxLayout;
        row->setSpacing(8);
        auto* label = new QLabel(name);
        label->setObjectName(QStringLiteral("aboutMuted"));
        label->setFixedWidth(60);
        label->setMinimumHeight(ui::line14);
        row->addWidget(label);
        row->addWidget(ui::link(url), 1);
        layout->addLayout(row);
    }
    // OK 12 px under the links (about.rs mt_3), not pushed to the bottom.
    layout->addSpacing(4);
    layout->addWidget(ui::okBox(this));
    layout->addStretch(1);
}

QVariant GuideBrowser::loadResource(int type, const QUrl& name)
{
    // Sharp figures on HiDPI screens: the <img> tags give the logical size, the @2x file has twice the pixels.
    if (type == QTextDocument::ImageResource && devicePixelRatioF() > 1) {
        const QString hidpi = guideDir + QStringLiteral("/img/") + name.fileName().replace(QStringLiteral(".png"), QStringLiteral("@2x.png"));
        if (QFile::exists(hidpi)) {
            return QImage(hidpi);
        }
    }
    return QTextBrowser::loadResource(type, name);
}

GuideWindow::GuideWindow()
    : browser(new GuideBrowser)
{
    setWindowTitle(app::subWindowTitle(guideName));
    // Closing the main window still ends the app while the guide is open.
    setAttribute(Qt::WA_QuitOnClose, false);
    browser->setObjectName(QStringLiteral("guideBrowser"));
    // The guide is a light page in every theme, in the colors of the default theme, also its scroll bars.
    const theme::Palette& p = theme::themes[theme::defaultTheme].palette;
    setStyleSheet(QStringLiteral("QMainWindow, QWidget, QTextBrowser { background: %1; color: %2; border: 0; font-size: 14px; }"
                                 "QPushButton { border: 1px solid %3; border-radius: 4px; padding: 6px 12px; }"
                                 "QPushButton:hover { background: %4; }"
                                 "QScrollBar:vertical, QScrollBar:horizontal { background: %5; width: 12px; height: 12px; }"
                                 "QScrollBar::handle { background: %6; border-radius: 4px; min-height: 24px; min-width: 24px; }"
                                 "QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }"
                                 "QScrollBar::add-page, QScrollBar::sub-page { background: none; }")
                      .arg(theme::hex(p.dialog), theme::hex(p.text), theme::hex(p.buttonBorder), theme::hex(p.hover),
                           theme::hex(p.bg), theme::hex(p.fieldBorder)));
    browser->setSource(QUrl(QStringLiteral("qrc:/guia/guia.html")));
    // As the Rust app: "Abrir no navegador" at the top right of the guide.
    auto* open = new QPushButton(QStringLiteral("Abrir no navegador"));
    open->setCursor(Qt::PointingHandCursor);
    connect(open, &QPushButton::clicked, this, &openGuideInBrowser);
    auto* bar = new QHBoxLayout;
    bar->setContentsMargins(24, 16, 24, 0);
    bar->addStretch(1);
    bar->addWidget(open);
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addLayout(bar);
    layout->addWidget(browser, 1);
    setCentralWidget(page);
    resize(840, 760);
}

QString writeGuide(const QString& dir)
{
    if (!QDir().mkpath(dir + QStringLiteral("/img"))) {
        return {};
    }
    QStringList files{QStringLiteral("guia.html")};
    for (const QString& image : QDir(guideDir + QStringLiteral("/img")).entryList(QDir::Files)) {
        files.append(QStringLiteral("img/") + image);
    }
    for (const QString& name : files) {
        QFile source(guideDir + u'/' + name);
        QFile target(dir + u'/' + name);
        // Written, not copied: a copy of a resource is read-only and the next version could not replace it.
        if (!source.open(QIODevice::ReadOnly) || !target.open(QIODevice::WriteOnly | QIODevice::Truncate)
            || target.write(source.readAll()) != source.size()) {
            return {};
        }
    }
    return dir + QStringLiteral("/guia.html");
}

void openGuideInBrowser()
{
    const auto logDir = app::logDir();
    const QString dir = logDir ? *logDir + QStringLiteral("/guia") : QDir::tempPath() + QStringLiteral("/nmr5-rtu-bitbyte-guia");
    const QString page = writeGuide(dir);
    // Rare (folder not writable): the guide window still works, so only the log records it.
    if (page.isEmpty()) {
        app::logError(QStringLiteral("guia no navegador: %1: nao gravado").arg(dir));
    } else if (!QDesktopServices::openUrl(QUrl::fromLocalFile(page))) {
        app::logError(QStringLiteral("guia no navegador: %1: nenhum navegador abriu").arg(page));
    }
}

NoticeDialog::NoticeDialog(QWidget* parent, const display::Warning& warning)
    : QDialog(parent)
{
    setWindowTitle(app::subWindowTitle(display::title));
    // Room for the usual command (xwayland); a long package list scrolls inside its field.
    setMinimumWidth(620);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 16, 18, 14);
    layout->setSpacing(10);
    auto* first = new QLabel(display::firstLine);
    // Bold, in the theme's "outside the scale" color (style.qss), as the Rust notice.
    first->setObjectName(QStringLiteral("noticeTitle"));
    auto* cause = new QLabel(warning.cause);
    ui::makeSelectable(cause);
    layout->addWidget(first);
    layout->addWidget(cause);
    if (!warning.command.isEmpty()) {
        auto* row = new QHBoxLayout;
        auto* distro = new QLabel(warning.distro + u':');
        distro->setObjectName(QStringLiteral("fieldLabel"));
        row->addWidget(distro);
        command = new QLineEdit(warning.command);
        // No right-click menu, as the Rust notice: the "Copiar" button copies it.
        command->setContextMenuPolicy(Qt::NoContextMenu);
        command->setReadOnly(true);
        command->setCursorPosition(0);
        row->addWidget(command, 1);
        auto* copy = new QPushButton(data::copy);
        const QString text = warning.command;
        connect(copy, &QPushButton::clicked, this, [text] { ui::copyText(text); });
        row->addWidget(copy);
        layout->addLayout(row);
    }
    auto* bottom = new QHBoxLayout;
    bottom->addWidget(ui::link(display::helpUrl, QStringLiteral("Ajuda")));
    bottom->addStretch(1);
    bottom->addWidget(ui::okBox(this));
    layout->addSpacing(4);
    layout->addLayout(bottom);
}

} // namespace windows
