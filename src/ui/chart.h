#pragma once

// Scale chart of the Pontos Analógicos tab (Rust chart.rs): SCADA engineering value against INT16 (and mA), with the
// 5 table points and the calculator value. Small beside the calculator fields, large in its own window, where the red
// point can be dragged along the line.

#include "analog.h"

#include <QWidget>

class QLabel;

namespace chart {

/// Name of the window and of its Exibir entry.
inline const QString name = QStringLiteral("Gráfico da escala");
inline const QString title = QStringLiteral("Pontos Analógicos: BIAS, SCALE e Valores de Engenharia");
/// Plot size in the chart window; height of the small chart beside the fields.
inline constexpr int w = 760;
inline constexpr int h = 400;
inline constexpr int smallH = 210;

/// The plot. `full`: the large one of the chart window (14 px axis numbers, red point draggable); else the small one
/// beside the fields (11 px numbers and the caption line under the plot).
class ChartWidget : public QWidget {
    Q_OBJECT

public:
    ChartWidget(const analog::Calc& calc, bool full);

signals:
    /// INT16 under the mouse while the red point is dragged.
    void dragged(qint64 raw);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    const analog::Calc& m_calc;
    bool m_full;
    bool m_dragging = false;
};

/// Title, large chart and, under a separator, the range line and the calculated value line, all centered. It always
/// follows the calculator of the main window. Its own window: minimize, maximize, behind or in front of the main one.
class ChartWindow : public QWidget {
    Q_OBJECT

public:
    explicit ChartWindow(const analog::Calc& calc);
    ChartWidget* chart;
    /// Show the calculator as it is now.
    void refresh();

private:
    const analog::Calc& m_calc;
    QList<QLabel*> m_summary;
    QList<QLabel*> m_value;
};

} // namespace chart
