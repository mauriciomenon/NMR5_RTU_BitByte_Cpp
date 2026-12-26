#include "chart.h"

#include "app.h"
#include "layout.h"
#include "theme.h"
#include "ui.h"

#include <QFontMetricsF>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QVBoxLayout>

#include <cmath>

namespace chart {

namespace {

constexpr double left = 90;
constexpr double right = 30;
constexpr double top = 34;
constexpr double bottom = 60;
/// Least distance between two axis labels of 14 px text: closer ones are left out, the ends always stay.
constexpr double yLabelGap = 16;
constexpr double xLabelGap = 48;
/// The red point is caught by a press within this many pixels of it (a visual tool: no surgical precision).
constexpr double grabPx = 14;

/// (INT16, SCADA eng, mA, table eng) of a labeled point.
struct Point {
    double raw;
    double eng;
    double ma;
    double tableEng;
};

/// What a chart of the calculator draws, in a widget of w x h pixels.
struct Geometry {
    double w, h, xmin, xmax, ymin, ymax;
    /// Lowest INT16 of the transducer range (0 unipolar, -32768 bipolar).
    double low;
    std::array<std::pair<double, double>, 2> line;
    std::vector<Point> points;
    /// (INT16, SCADA eng) of the calculator value.
    std::optional<std::pair<double, double>> current;
    analog::Scaling scaling;

    [[nodiscard]] double x(double raw) const { return left + (raw - xmin) / (xmax - xmin) * (w - left - right); }
    [[nodiscard]] double y(double eng) const { return top + (ymax - eng) / (ymax - ymin) * (h - top - bottom); }
    /// INT16 under the horizontal position `px`, inside the transducer range.
    [[nodiscard]] qint64 raw(double px) const
    {
        const double value = xmin + (px - left) / (w - left - right) * (xmax - xmin);
        return qint64(std::clamp(std::round(value), low, double(analog::rawMax)));
    }
};

/// Geometry of the calculator's chart, or nullopt while the scale is invalid.
std::optional<Geometry> plotGeometry(const analog::Calc& calc, double w, double h)
{
    const auto scaling = calc.scaling();
    if (!scaling) {
        return std::nullopt;
    }
    const auto [bias, scale] = scaling->biasScale();
    Geometry g{.w = w, .h = h, .low = double(scaling->rawLow()), .scaling = *scaling};
    if (const auto raw = calc.int16()) {
        g.current = std::pair{double(*raw), analog::engFromInt16(bias, scale, *raw)};
    }
    // A negative INT16 while unipolar (out of scale) widens the axis, so the point stays inside the plot.
    g.xmin = g.current ? std::min(g.current->first, g.low) : g.low;
    g.xmax = double(analog::rawMax);
    for (std::size_t i = 0; i < 2; ++i) {
        const double x = i == 0 ? g.xmin : g.xmax;
        g.line[i] = {x, analog::engFromInt16(bias, scale, qint64(x))};
    }
    for (const analog::TableRow& r : analog::table(calc.transducer, calc.polarity, scaling->min, scaling->max)) {
        if (r.int16 && r.scadaEng) {
            g.points.push_back({double(*r.int16), *r.scadaEng, r.ma, r.eng});
        }
    }
    std::vector<double> ys{g.line[0].second, g.line[1].second};
    for (const Point& p : g.points) {
        ys.push_back(p.eng);
    }
    if (g.current) {
        ys.push_back(g.current->second);
    }
    const auto [lo, hi] = std::ranges::minmax(ys);
    const double pad = std::max(std::abs(hi - lo), 1e-9) * 0.06;
    g.ymin = lo - pad;
    g.ymax = hi + pad;
    return g;
}

/// "label value" in rich text: label in bold; a calculated value in `color` and bold.
QString pair(const QString& label, const QString& value, const QString& color = {})
{
    if (color.isEmpty()) {
        return QStringLiteral("<b>%1</b> %2").arg(label, value);
    }
    return QStringLiteral("<b>%1</b> <b style=\"color: %2;\">%3</b>").arg(label, color, value);
}

} // namespace

ChartWidget::ChartWidget(const analog::Calc& calc, bool full)
    : m_calc(calc)
    , m_full(full)
{
    if (full) {
        setFixedSize(w, h);
    } else {
        setFixedHeight(smallH);
        setMinimumWidth(240);
        setMaximumWidth(w);
    }
}

void ChartWidget::mousePressEvent(QMouseEvent* event)
{
    const auto g = plotGeometry(m_calc, width(), height());
    // Only the left button drags, as the Rust chart.
    if (m_full && event->button() == Qt::LeftButton && g && g->current) {
        const QPointF at = event->position();
        m_dragging = std::abs(at.x() - g->x(g->current->first)) <= grabPx && std::abs(at.y() - g->y(g->current->second)) <= grabPx;
    }
}

void ChartWidget::mouseMoveEvent(QMouseEvent* event)
{
    const auto g = plotGeometry(m_calc, width(), height());
    if (!m_dragging || !g) {
        return;
    }
    const qint64 raw = g->raw(event->position().x());
    if (!g->current || qint64(g->current->first) != raw) {
        emit dragged(raw);
    }
}

void ChartWidget::mouseReleaseEvent(QMouseEvent*)
{
    m_dragging = false;
}

void ChartWidget::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    // Nothing is drawn outside the chart's own area.
    painter.setClipRect(rect());
    // The palette of the theme on screen, read when painting as the Rust chart does (p()).
    const theme::Palette& p = theme::palette();
    const QColor text = ui::color(p.text);
    const QColor muted = ui::color(p.muted);
    const QColor error = ui::color(p.error);
    const auto g = plotGeometry(m_calc, width(), height());
    if (!g) {
        painter.setPen(text);
        painter.drawText(QRectF(0, 0, width(), 24), Qt::AlignLeft, analog::Status::of(analog::Status::Kind::invalidScale).text());
        return;
    }
    const double x0 = left, x1 = g->w - right, y0 = top, y1 = g->h - bottom;
    const auto stroke = [&painter](double width, const QColor& color, QPointF from, QPointF to,
                                   const QList<qreal>& dash = {}) {
        QPen pen(color, width);
        if (!dash.isEmpty()) {
            pen.setDashPattern(dash);
        }
        painter.setPen(pen);
        painter.drawLine(from, to);
    };
    // Three line patterns: solid and light for the frame and the table points, dashed for zero, fine red dots from
    // each axis to the calculator value.
    for (const Point& pt : g->points) {
        stroke(1, ui::color(p.grid), {g->x(pt.raw), y0}, {g->x(pt.raw), y1});
        stroke(1, ui::color(p.grid), {x0, g->y(pt.eng)}, {x1, g->y(pt.eng)});
    }
    stroke(1, ui::color(p.line), {x0, y0}, {x1, y0});
    stroke(1, ui::color(p.line), {x1, y0}, {x1, y1});
    if (g->ymin < 0 && g->ymax > 0) {
        stroke(1, muted, {x0, g->y(0)}, {x1, g->y(0)}, {4, 3});
    }
    if (g->xmin < 0) {
        stroke(1, muted, {g->x(0), y0}, {g->x(0), y1}, {4, 3});
    }
    if (g->current) {
        const double cx = g->x(g->current->first), cy = g->y(g->current->second);
        stroke(1, error, {cx, y1}, {cx, cy}, {1.5, 2.5});
        stroke(1, error, {x0, cy}, {cx, cy}, {1.5, 2.5});
    }
    stroke(1.5, text, {x0, y1}, {x1, y1});
    stroke(1.5, text, {x0, y0}, {x0, y1});
    const auto [a, b] = g->line;
    stroke(2.5, ui::color(p.primary), {g->x(a.first), g->y(a.second)}, {g->x(b.first), g->y(b.second)});
    painter.setPen(Qt::NoPen);
    for (const Point& pt : g->points) {
        painter.fillRect(QRectF(g->x(pt.raw) - 4.5, g->y(pt.eng) - 4.5, 9, 9), ui::color(p.point));
    }
    // Last, so on a table point the calculator value covers it (larger, in front).
    if (g->current) {
        painter.fillRect(QRectF(g->x(g->current->first) - 6, g->y(g->current->second) - 6, 12, 12), error);
    }

    // Labels: start of the line (INT16 0 = BIAS when unipolar) and the 5 points with their table values; labels too
    // close to another are left out.
    std::vector<Point> labeled = g->points;
    if (std::ranges::none_of(g->points, [&](const Point& pt) { return pt.raw == g->xmin; })) {
        labeled.insert(labeled.begin(), Point{g->xmin, g->line[0].second, g->scaling.maFromInt16(qint64(g->xmin)),
                                         g->line[0].second});
    }
    const int axisPx = m_full ? 14 : 11;
    const double rowGap = axisPx + 4;
    std::vector<double> xs, ys;
    for (const Point& pt : labeled) {
        xs.push_back(g->x(pt.raw));
        ys.push_back(g->y(pt.eng));
    }
    const auto keepX = layout::spaced(xs, xLabelGap * axisPx / 14);
    const auto keepY = layout::spaced(ys, yLabelGap * axisPx / 14);
    QFont font = this->font();
    font.setPixelSize(14);
    font.setWeight(QFont::DemiBold);
    painter.setFont(font);
    painter.setPen(text);
    painter.drawText(QRectF(left, 6, g->w - left, 20), Qt::AlignLeft, QStringLiteral("Valor no SCADA"));
    font.setPixelSize(axisPx);
    font.setWeight(QFont::Normal);
    painter.setFont(font);
    // "INT16" and "mA" end just left of the first tick label, so they never overlap a long first number (-32768).
    const QFontMetricsF metrics(font);
    const double first = std::max(metrics.horizontalAdvance(QString::number(qint64(labeled[0].raw))),
                                  metrics.horizontalAdvance(analog::fmtAxis(labeled[0].ma)));
    const double namesRight = std::max(left - first / 2 - 12, 0.0);
    const double row = y1 + 6;
    painter.drawText(QRectF(0, row, namesRight, rowGap), Qt::AlignRight, QStringLiteral("INT16"));
    painter.setPen(muted);
    painter.drawText(QRectF(0, row + rowGap, namesRight, rowGap), Qt::AlignRight, QStringLiteral("mA"));
    for (std::size_t i = 0; i < labeled.size(); ++i) {
        const Point& pt = labeled[i];
        if (keepX[i]) {
            painter.setPen(text);
            painter.drawText(QRectF(g->x(pt.raw) - 50, row, 100, rowGap), Qt::AlignHCenter,
                             QString::number(qint64(pt.raw)));
            painter.setPen(muted);
            painter.drawText(QRectF(g->x(pt.raw) - 50, row + rowGap, 100, rowGap), Qt::AlignHCenter,
                             analog::fmtAxis(pt.ma));
        }
        if (keepY[i]) {
            painter.setPen(text);
            const QString number = analog::fmtAxis(pt.tableEng);
            // One wider than its room (-1000000000) takes the gap on the right: its sign is never cut.
            const double room = std::max(left - 8, metrics.horizontalAdvance(number));
            painter.drawText(QRectF(0, g->y(pt.eng) - axisPx * 0.65, room, rowGap), Qt::AlignRight, number);
        }
    }
    const auto caption = m_full ? std::nullopt : analog::caption(m_calc);
    if (caption) {
        // Right under the mA row, bold, centered on the plot (not on the axis labels).
        font.setPixelSize(12);
        font.setWeight(QFont::Bold);
        painter.setFont(font);
        painter.setPen(text);
        // A long one takes the whole width of the chart, cut with "..." only past it.
        const QFontMetricsF captionMetrics(font);
        const bool fits = captionMetrics.horizontalAdvance(*caption) <= x1 - left;
        const QRectF line(fits ? left : 0, g->h - 20, fits ? x1 - left : g->w, 18);
        painter.drawText(line, Qt::AlignHCenter, captionMetrics.elidedText(*caption, Qt::ElideRight, line.width()));
    }
}

ChartWindow::ChartWindow(const analog::Calc& calc)
    : chart(new ChartWidget(calc, true))
    , m_calc(calc)
{
    // Closing the main window still ends the app while the chart is open.
    setAttribute(Qt::WA_QuitOnClose, false);
    setWindowTitle(app::subWindowTitle(name));
    // As chart.rs: 20 px around, 16 px under the title, 8 px between the chart, the line and the two text lines.
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(16);
    auto* heading = new QLabel(title);
    heading->setObjectName(QStringLiteral("chartTitle"));
    heading->setAlignment(Qt::AlignHCenter);
    // 17 px title: a GPUI line of 1.618 x 17 = 28 px.
    heading->setMinimumHeight(28);
    layout->addWidget(heading);
    auto* body = new QVBoxLayout;
    body->setSpacing(8);
    layout->addLayout(body);
    body->addWidget(chart, 0, Qt::AlignHCenter);
    body->addWidget(ui::rule());
    // Three groups a tab apart on each line.
    for (QList<QLabel*>* labels : {&m_summary, &m_value}) {
        auto* row = new QHBoxLayout;
        row->setSpacing(ui::tabW);
        row->addStretch(1);
        for (int i = 0; i < 3; ++i) {
            auto* label = new QLabel;
            label->setTextFormat(Qt::RichText);
            labels->append(label);
            row->addWidget(label);
        }
        row->addStretch(1);
        body->addLayout(row);
    }
    layout->addStretch(1);
    resize(w + 40, h + 190);
    refresh();
}

void ChartWindow::refresh()
{
    chart->update();
    const QString gap = QStringLiteral("&nbsp;&nbsp;&nbsp;");
    const auto range = m_calc.range();
    QStringList texts;
    if (range) {
        texts = {pair(QStringLiteral("Faixa:"), m_calc.faixa()),
                 pair(QStringLiteral("mín:"), analog::fmt4(range->min)) + gap
                     + pair(QStringLiteral("máx:"), analog::fmt4(range->max)),
                 pair(QStringLiteral("BIAS:"), analog::fmt4(range->bias)) + gap
                     + pair(QStringLiteral("SCALE:"), analog::fmt4(range->scale))};
        if (const auto raw = m_calc.int16()) {
            const QString red = theme::hex(theme::palette().error);
            texts.append(QStringLiteral("<b>Valor Calculado:</b>") + gap
                         + pair(QStringLiteral("INT16:"), QString::number(*raw), red));
            texts.append(pair(QStringLiteral("HEX16:"), analog::hex16(*raw), red));
            texts.append(pair(QStringLiteral("SCADA:"),
                              analog::fmt4(analog::engFromInt16(range->bias, range->scale, *raw)), red));
        } else {
            texts += QStringList{QString(), m_calc.status.text(), QString()};
        }
    } else {
        texts = QStringList(6);
    }
    const QList<QLabel*> labels = m_summary + m_value;
    for (qsizetype i = 0; i < labels.size(); ++i) {
        labels[i]->setText(texts[i]);
        labels[i]->setVisible(!texts[i].isEmpty());
    }
}

} // namespace chart
