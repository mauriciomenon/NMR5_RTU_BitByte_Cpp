#pragma once

// Widget helpers shared by the main window and the other windows (Sobre, Guia, the Linux notice, the chart): in the
// Rust app they live in main.rs (section, note_line, legend, button, link, window_options).

#include <QColor>
#include <QProxyStyle>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QWidget>

class QDialog;
class QDialogButtonBox;
class QFont;
class QFrame;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QPainter;
class QPushButton;
class QRectF;

namespace ui {

// Heights of the Rust app (GPUI lays a line of text out 1.618 times its font size high: 22.65 px for 14 px text).
inline constexpr int line14 = 23;
inline constexpr int line12 = 19;
/// Widest content of a tab (a maximized window keeps the layout, the rest stays empty) and the height where the
/// Pontos Digitais tab, which spreads its blocks over the height, stops growing.
inline constexpr int maxW = 1240;
inline constexpr int maxTabH = 680;
/// Room the frame and title bar of a window take of the screen.
inline constexpr QSize windowFrame{16, 40};
/// One tab of a legend line.
inline constexpr int tabW = 32;
/// Calculator field: width, and the text line with 4 px above and below it and the border.
inline constexpr int fieldW = 140;
inline constexpr int fieldH = 33;
/// Table rows: the text line, 4 px above and below it and the line under the row (14 px and 13 px text).
inline constexpr int row14 = 32;
inline constexpr int row13 = 30;
/// Room before and after the text of a table cell, the same as "QTableWidget::item" in style.qss.
inline constexpr int cellPadding = 12;
/// Menu bar of the Rust app: 28 px and the line under it; every menu in an 80 px slot, its name 12 px in.
inline constexpr int menuBarH = 28;
inline constexpr int menuSlot = 80;
/// Hover text of every "ENG" (engineering units) label.
inline const QString engTip = QStringLiteral("Unidades de Engenharia");

/// Message handler: Qt's own warnings (a style sheet that does not parse, a missing resource) go to the log too, as
/// the exe has no console to show them.
void qtMessage(QtMsgType type, const QMessageLogContext& context, const QString& text);
/// A palette color (0xRRGGBB).
[[nodiscard]] QColor color(quint32 rgb);
/// Text that can be selected with the mouse or keyboard and copied.
void makeSelectable(QLabel* label);
/// The 1 px line in the theme's line color (under the menu bar and the block titles, in Sobre and the chart).
[[nodiscard]] QFrame* rule(QWidget* parent = nullptr);
/// Title of a block: bold, with a line under it.
[[nodiscard]] QWidget* section(const QString& title);
/// One note line under a block: `left` at the left edge, `right` on the same line ending at the right edge (it wraps
/// inside its own space when the window is too narrow). No texts: one empty line, which keeps a table off the bottom
/// edge of the window.
[[nodiscard]] QWidget* noteLine(const QString& left = {}, const QString& right = {}, bool muted = false);
/// One legend line under a table, 12 px: `texts` `tabs` tabs apart; `math`: rich text of mathHtml (S_F, d).
[[nodiscard]] QHBoxLayout* legend(const QStringList& texts, int tabs, bool math = false);
/// "Unidades de Engenharia" as the hover text of a label holding "ENG".
void setEngTip(QWidget* widget, const QString& text);
/// Option button: the chosen one of a group is filled with the theme's primary color.
[[nodiscard]] QPushButton* segment(const QString& text, bool checkable = true);
/// A label with a clickable link to `url` (shown as `text`, else the address) in the theme accent.
[[nodiscard]] QLabel* link(const QString& url, const QString& text = {});
/// Every open link in the accent of the theme on screen (the link palette role does not reach a polished label).
void relink();
/// Qt's own OK of a dialog (default button, Enter; Esc closes the dialog), at the right, in the primary color.
[[nodiscard]] QDialogButtonBox* okBox(QDialog* dialog);
/// Show `window`, also when minimized, in front of the other windows.
void bringToFront(QWidget* window);
/// A new window centered on `parent`, no larger than the free area of its screen and moved to be all inside it.
void place(QWidget* window, QWidget* parent);
/// Text to the clipboard; nothing to copy keeps what the clipboard has.
void copyText(const QString& text);
/// Right click on a text field: only "Copiar valor" (its selection, or all of its text).
void installField(QLineEdit* field);

/// Rich text of the math of the ranges table: S_F (TeX notation) as S with a subscript F and the variable d (not the
/// d of "mod") in italics; a run of two spaces stays two spaces.
[[nodiscard]] QString mathHtml(const QString& text);
/// One line of rich text in `rect`, vertically centered.
void drawHtml(QPainter* painter, const QRectF& rect, const QString& html, const QFont& font, const QColor& color,
              bool centered = false);

/// Central area of the window: the line under the menu bar, then `child` with 16 px around it, at most maxW wide
/// (with that margin) and centered, as the Rust app: a maximized window keeps the layout.
class Centered : public QWidget {
public:
    explicit Centered(QWidget* child);
    [[nodiscard]] QSize minimumSizeHint() const override;
    [[nodiscard]] QSize sizeHint() const override;

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    QFrame* m_line;
    QWidget* m_child;
};

/// Menu bar of the Rust app: each menu in a menuSlot px slot (wider for a longer name), its name 12 px in, the bar
/// menuBarH px high with 8 px before the first menu. The application's style, so the theme style sheet wraps it.
class MenuBarStyle : public QProxyStyle {
public:
    [[nodiscard]] QSize sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size,
                                         const QWidget* widget) const override;
    [[nodiscard]] int pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const override;
    void drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
                     const QWidget* widget) const override;
};

} // namespace ui
