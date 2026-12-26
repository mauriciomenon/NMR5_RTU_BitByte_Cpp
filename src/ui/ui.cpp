#include "ui.h"

#include "app.h"
#include "data.h"
#include "theme.h"

#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QClipboard>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QPushButton>
#include <QRegularExpression>
#include <QScreen>
#include <QStyleOptionMenuItem>
#include <QTextDocument>
#include <QVBoxLayout>

namespace ui {

void qtMessage(QtMsgType type, const QMessageLogContext&, const QString& text)
{
    if (type != QtDebugMsg && type != QtInfoMsg) {
        app::logError(QStringLiteral("Qt: ") + text);
    }
}

QColor color(quint32 rgb)
{
    return QColor::fromRgb(QRgb(rgb));
}

void makeSelectable(QLabel* label)
{
    label->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
}

QFrame* rule(QWidget* parent)
{
    auto* line = new QFrame(parent);
    line->setObjectName(QStringLiteral("sectionLine"));
    line->setFixedHeight(1);
    return line;
}

QWidget* section(const QString& title)
{
    auto* box = new QWidget;
    auto* layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 4, 0, 0);
    layout->setSpacing(0);
    auto* label = new QLabel(title);
    label->setObjectName(QStringLiteral("sectionTitle"));
    label->setFixedHeight(line14);
    layout->addWidget(label);
    layout->addWidget(rule());
    return box;
}

QWidget* noteLine(const QString& left, const QString& right, bool muted)
{
    auto* box = new QWidget;
    auto* layout = new QHBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);
    const QString name = muted ? QStringLiteral("noteMuted") : QStringLiteral("note");
    auto* first = new QLabel(left.isEmpty() ? QStringLiteral(" ") : left);
    first->setObjectName(name);
    first->setMinimumHeight(line12);
    auto* second = new QLabel(right);
    second->setObjectName(name);
    second->setMinimumHeight(line12);
    second->setWordWrap(true);
    second->setAlignment(Qt::AlignRight | Qt::AlignTop);
    layout->addWidget(first, 0, Qt::AlignTop);
    layout->addWidget(second, 1);
    return box;
}

QHBoxLayout* legend(const QStringList& texts, int tabs, bool math)
{
    auto* row = new QHBoxLayout;
    row->setSpacing(tabs * tabW);
    for (const QString& text : texts) {
        auto* label = new QLabel(math ? mathHtml(text) : text);
        label->setTextFormat(math ? Qt::RichText : Qt::PlainText);
        label->setObjectName(QStringLiteral("note"));
        label->setMinimumHeight(line12);
        row->addWidget(label);
    }
    row->addStretch(1);
    return row;
}

void setEngTip(QWidget* widget, const QString& text)
{
    if (text.contains(u"ENG")) {
        widget->setToolTip(engTip);
    }
}

QPushButton* segment(const QString& text, bool checkable)
{
    auto* button = new QPushButton(text);
    button->setObjectName(QStringLiteral("segment"));
    button->setCheckable(checkable);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

namespace {

QString accentLink(const QString& url, const QString& text)
{
    return QStringLiteral("<a style=\"color: %1;\" href=\"%2\">%3</a>")
        .arg(theme::hex(theme::palette().accent), url.toHtmlEscaped(), (text.isEmpty() ? url : text).toHtmlEscaped());
}

} // namespace

QLabel* link(const QString& url, const QString& text)
{
    auto* label = new QLabel(accentLink(url, text));
    label->setObjectName(QStringLiteral("link"));
    label->setProperty("url", url);
    label->setProperty("linkText", text);
    label->setTextFormat(Qt::RichText);
    label->setOpenExternalLinks(true);
    label->setTextInteractionFlags(Qt::TextBrowserInteraction);
    return label;
}

void relink()
{
    for (QWidget* widget : QApplication::allWidgets()) {
        auto* label = qobject_cast<QLabel*>(widget);
        if (label && label->objectName() == u"link") {
            label->setText(accentLink(label->property("url").toString(), label->property("linkText").toString()));
        }
    }
}

QDialogButtonBox* okBox(QDialog* dialog)
{
    auto* box = new QDialogButtonBox(QDialogButtonBox::Ok);
    box->button(QDialogButtonBox::Ok)->setObjectName(QStringLiteral("primaryButton"));
    QObject::connect(box, &QDialogButtonBox::accepted, dialog, &QDialog::accept);
    return box;
}

void bringToFront(QWidget* window)
{
    window->setWindowState(window->windowState() & ~Qt::WindowMinimized);
    window->show();
    window->raise();
    window->activateWindow();
}

void place(QWidget* window, QWidget* parent)
{
    const QScreen* screen = parent->screen();
    if (!screen) {
        return;
    }
    // The window has no frame before it is shown: windowFrame stands for it.
    const QRect available = screen->availableGeometry();
    window->resize(window->size().boundedTo(available.size() - windowFrame));
    const QSize room = available.size() - windowFrame - window->size();
    const QPoint at = parent->frameGeometry().center() - window->rect().center();
    window->move(std::max(available.left(), std::min(at.x(), available.left() + room.width())),
                 std::max(available.top(), std::min(at.y(), available.top() + room.height())));
}

void copyText(const QString& text)
{
    if (!text.isEmpty()) {
        QApplication::clipboard()->setText(text);
    }
}

void installField(QLineEdit* field)
{
    field->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(field, &QWidget::customContextMenuRequested, field, [field](const QPoint& pos) {
        QMenu menu(field);
        menu.addAction(data::copyValue, field, [field] {
            copyText(field->selectedText().isEmpty() ? field->text() : field->selectedText());
        });
        menu.exec(field->mapToGlobal(pos));
    });
}

QString mathHtml(const QString& text)
{
    static const QRegularExpression variable(QStringLiteral("\\bd\\b"));
    QString html = text.toHtmlEscaped().replace(QStringLiteral("  "), QStringLiteral("&nbsp; "));
    html.replace(variable, QStringLiteral("<i>d</i>"));
    return html.replace(QStringLiteral("S_F"), QStringLiteral("S<sub>F</sub>"));
}

void drawHtml(QPainter* painter, const QRectF& rect, const QString& html, const QFont& font, const QColor& color,
              bool centered)
{
    QTextDocument document;
    document.setDefaultFont(font);
    document.setDocumentMargin(0);
    document.setHtml(QStringLiteral("<span style=\"color: %1;\">%2</span>").arg(color.name(), html));
    const QSizeF size = document.size();
    const double left = rect.left() + (centered ? (rect.width() - size.width()) / 2 : 0);
    painter->save();
    painter->setClipRect(rect);
    painter->translate(left, rect.top() + (rect.height() - size.height()) / 2);
    document.drawContents(painter);
    painter->restore();
}

// Placed by hand: layout stretches would take 1 px each from a narrow window, and margins that grow with a
// maximized window would become its minimum size.
Centered::Centered(QWidget* child)
    : m_line(rule(this))
    , m_child(child)
{
    child->setParent(this);
}

QSize Centered::minimumSizeHint() const
{
    return m_child->minimumSizeHint() + QSize(32, 33);
}

QSize Centered::sizeHint() const
{
    return m_child->sizeHint() + QSize(32, 33);
}

void Centered::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    const int inner = std::min(width(), maxW) - 32;
    m_line->setGeometry(0, 0, width(), 1);
    m_child->setGeometry((width() - inner) / 2, 17, inner, height() - 33);
}

QSize MenuBarStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size,
                                     const QWidget* widget) const
{
    if (type == CT_MenuBarItem) {
        if (const auto* item = qstyleoption_cast<const QStyleOptionMenuItem*>(option)) {
            const int text = item->fontMetrics.horizontalAdvance(QString(item->text).remove(u'&'));
            return {std::max(menuSlot, text + 24), menuBarH};
        }
    }
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

int MenuBarStyle::pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const
{
    switch (metric) {
    case PM_MenuBarHMargin:
        return 8;
    case PM_MenuBarItemSpacing:
    case PM_MenuBarVMargin:
    case PM_MenuBarPanelWidth:
        return 0;
    default:
        return QProxyStyle::pixelMetric(metric, option, widget);
    }
}

void MenuBarStyle::drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
                               const QWidget* widget) const
{
    const auto* item = qstyleoption_cast<const QStyleOptionMenuItem*>(option);
    if (element != CE_MenuBarItem || !item) {
        QProxyStyle::drawControl(element, option, painter, widget);
        return;
    }
    // Open menu and hover in the theme's selected and hover colors, as the Rust menu bar.
    if (item->state & State_Sunken) {
        painter->fillRect(item->rect, color(theme::palette().selected));
    } else if (item->state & State_Selected) {
        painter->fillRect(item->rect, color(theme::palette().hover));
    }
    painter->setPen(item->palette.color(QPalette::ButtonText));
    painter->drawText(item->rect.adjusted(12, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextShowMnemonic,
                      item->text);
}

} // namespace ui
