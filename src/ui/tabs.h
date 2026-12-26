#pragma once

// The tabs of the main window (Rust main.rs render_analog, render_bitbyte, render_plain).

#include "analog.h"
#include "bitbyte.h"
#include "table.h"

#include <QPointer>
#include <QWidget>

#include <array>
#include <map>

class QLabel;
class QLineEdit;
class QPushButton;

namespace chart {
class ChartWidget;
class ChartWindow;
} // namespace chart

namespace tabs {

/// Tab names, in order (Exibir menu, Ctrl+1 to Ctrl+5).
inline const QStringList names{QStringLiteral("Pontos Analógicos"), bitbyte::tab,
                               QStringLiteral("Localização das UTRs"), QStringLiteral("Canais e Protocolos"),
                               QStringLiteral("Cabos")};

/// Pontos Analógicos: transducer and range choice, the 8 fields of the scale and of the value (any of them
/// recalculates the others), the small chart that follows them and the table.
class AnalogTab : public QWidget {
    Q_OBJECT

public:
    AnalogTab();
    table::DataTable* table;
    /// The user typed `text` in `field` (also the drag of the chart, as INT16).
    void edit(analog::Field field, const QString& text);
    /// Arquivo > Limpar filtros/cálculos: the calculator of a first start.
    void reset();
    /// The chart window, opened once and brought to the front after.
    void showChart();
    /// The columns of the fields, all equal, as wide as the widest label in the font on screen (ui::fieldW at least).
    void fit();
    [[nodiscard]] chart::ChartWindow* chartWindow() const;
    [[nodiscard]] QLineEdit* field(analog::Field f) const { return m_fields[std::size_t(f)]; }
    [[nodiscard]] QLabel* status() const { return m_status; }

private:
    void sync();

    analog::Calc m_calc;
    /// Holds the two rows of fields.
    QWidget* m_left;
    std::array<QLineEdit*, 8> m_fields{};
    std::map<analog::Transducer, QPushButton*> m_transducers;
    std::map<analog::Polarity, QPushButton*> m_polarities;
    QLabel* m_status;
    chart::ChartWidget* m_chart;
    QPointer<chart::ChartWindow> m_chartWindow;
};

/// One direction of the converter: typed number, read-only result and the message of the last conversion.
struct Converter {
    QLineEdit* input;
    QLineEdit* output;
    QLabel* message;
};

/// Pontos Digitais: one converter line per direction, the ranges of the rule and its reference.
class DigitalTab : public QWidget {
    Q_OBJECT

public:
    DigitalTab();
    table::DataTable* table;
    std::array<Converter, 2> converters{};
    void convert(std::size_t index);
    void reset();
};

/// A tab with one table: optional title, optional search field of the table, the table and one note line.
class TableTab : public QWidget {
    Q_OBJECT

public:
    TableTab(table::DataTable* table, const QString& title, const QStringList& notes, table::SearchRow* search);
};

} // namespace tabs
