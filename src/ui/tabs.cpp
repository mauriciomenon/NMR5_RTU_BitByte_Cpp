#include "tabs.h"

#include "chart.h"
#include "ui.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

namespace tabs {

namespace {

/// Legend under the calculator table, two entries two tabs apart.
const QStringList analogNote{QStringLiteral("Legenda: Valor de ENG → Valor de Engenharia"),
                             QStringLiteral("SCADA: SCADA (INT16 → ENG)")};
/// Converter line: width of its label and of each of its two fields.
constexpr int labelW = 150;
constexpr int resultW = 170;
/// Calculator fields: how many in each row and the room between them.
constexpr int fieldColumns = 4;
constexpr int fieldGap = 12;

} // namespace

AnalogTab::AnalogTab()
    : table(new table::DataTable(analog::analogHeaders(), false))
    , m_left(new QWidget)
    , m_status(new QLabel)
    , m_chart(new chart::ChartWidget(m_calc, false))
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 24, 0, 0);
    // Escala and Valor are closer to each other (16 px) than to the blocks around them (24 px).
    layout->setSpacing(24);

    auto* top = new QHBoxLayout;
    top->setSpacing(8);
    top->addWidget(new QLabel(QStringLiteral("Transdutor")));
    auto* transducers = new QButtonGroup(this);
    for (const auto t : {analog::Transducer::ma0To20, analog::Transducer::ma4To20}) {
        QPushButton* button = m_transducers[t] = ui::segment(analog::label(t));
        connect(button, &QPushButton::clicked, this, [this, t] {
            m_calc.setTransducer(t);
            sync();
        });
        transducers->addButton(button);
        top->addWidget(button);
    }
    top->addSpacing(16);
    top->addWidget(new QLabel(QStringLiteral("Faixa")));
    auto* polarities = new QButtonGroup(this);
    for (const auto p : {analog::Polarity::unipolar, analog::Polarity::bipolar}) {
        QPushButton* button = m_polarities[p] = ui::segment(analog::label(p));
        connect(button, &QPushButton::clicked, this, [this, p] {
            m_calc.setPolarity(p);
            sync();
        });
        polarities->addButton(button);
        top->addWidget(button);
    }
    top->addStretch(1);
    // Right edge of the row, aligned with the table below; opens the chart in its own window.
    QPushButton* chartButton = ui::segment(QStringLiteral("Gráfico"), false);
    connect(chartButton, &QPushButton::clicked, this, &AnalogTab::showChart);
    top->addWidget(chartButton);
    layout->addLayout(top);

    auto* leftLayout = new QVBoxLayout(m_left);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(8);
    const auto fieldRow = [this](std::initializer_list<analog::Field> fields) {
        auto* row = new QHBoxLayout;
        row->setSpacing(fieldGap);
        for (const analog::Field f : fields) {
            auto* label = new QLabel(analog::label(f));
            label->setObjectName(QStringLiteral("fieldLabel"));
            label->setFixedHeight(ui::line14);
            ui::setEngTip(label, analog::label(f));
            auto* edit = m_fields[std::size_t(f)] = new QLineEdit(m_calc.text(f));
            edit->setAccessibleName(analog::label(f));
            ui::installField(edit);
            edit->setFixedHeight(ui::fieldH);
            // BIAS and SCALE are the result of the scale (what goes to the database): result box.
            if (f == analog::Field::bias || f == analog::Field::scale) {
                edit->setObjectName(QStringLiteral("resultField"));
            }
            connect(edit, &QLineEdit::textEdited, this, [this, f](const QString& text) { this->edit(f, text); });
            label->setBuddy(edit);
            auto* column = new QVBoxLayout;
            column->setSpacing(4);
            column->addWidget(label);
            column->addWidget(edit);
            row->addLayout(column);
        }
        return row;
    };
    leftLayout->addWidget(ui::section(QStringLiteral("Escala (UTR → SCADA)")));
    leftLayout->addLayout(fieldRow({analog::Field::min, analog::Field::max, analog::Field::bias, analog::Field::scale}));
    // Escala and Valor 16 px apart (the Rust app's 22.65 px text lines round up here: 6 + 8 measures the same).
    leftLayout->addSpacing(6);
    leftLayout->addWidget(ui::section(QStringLiteral("Valor")));
    leftLayout->addLayout(fieldRow({analog::Field::eng, analog::Field::ma, analog::Field::int16, analog::Field::hex16}));
    // One line of fixed height: a message coming or going never moves the rest of the tab.
    m_status->setFixedHeight(ui::line14);
    ui::makeSelectable(m_status);
    leftLayout->addWidget(m_status);
    leftLayout->addStretch(1);
    auto* middle = new QHBoxLayout;
    middle->setSpacing(24);
    middle->addWidget(m_left);
    middle->addStretch(1);
    middle->addWidget(m_chart, 1000, Qt::AlignTop);
    layout->addLayout(middle);

    table::installCopy(table);
    auto* block = new QVBoxLayout;
    block->setSpacing(8);
    block->addWidget(ui::section(QStringLiteral("Tabela")));
    block->addWidget(table);
    block->addLayout(ui::legend(analogNote, 2));
    layout->addLayout(block);
    layout->addStretch(1);
    fit();
    sync();
}

void AnalogTab::fit()
{
    int width = ui::fieldW;
    for (const QLabel* label : m_left->findChildren<QLabel*>(QStringLiteral("fieldLabel"))) {
        width = std::max(width, label->sizeHint().width());
    }
    for (QLineEdit* edit : m_fields) {
        edit->setFixedWidth(width);
    }
    m_left->setFixedWidth(fieldColumns * width + (fieldColumns - 1) * fieldGap);
}

void AnalogTab::edit(analog::Field field, const QString& text)
{
    m_calc.edit(field, text);
    sync();
}

void AnalogTab::reset()
{
    m_calc = analog::Calc();
    sync();
}

void AnalogTab::sync()
{
    // Show the computed texts; the field being typed already holds its own text.
    for (const analog::Field f : analog::fields) {
        if (field(f)->text() != m_calc.text(f)) {
            field(f)->setText(m_calc.text(f));
        }
    }
    for (const auto& [t, button] : m_transducers) {
        button->setChecked(t == m_calc.transducer);
    }
    for (const auto& [p, button] : m_polarities) {
        button->setChecked(p == m_calc.polarity);
    }
    const bool inScale = m_calc.status == analog::Status{};
    m_status->setText(m_calc.status.text());
    m_status->setObjectName(inScale ? QStringLiteral("statusOk") : QStringLiteral("statusBad"));
    m_status->style()->unpolish(m_status);
    m_status->style()->polish(m_status);
    const data::Rows rows = analog::analogRows(m_calc);
    std::optional<qsizetype> current;
    for (qsizetype r = 0; r < rows.size(); ++r) {
        if (rows[r][0].startsWith(analog::currentRow)) {
            current = r;
        }
    }
    table->setRows(rows, table::Alignment::label, current);
    m_chart->update();
    if (m_chartWindow) {
        m_chartWindow->refresh();
    }
}

chart::ChartWindow* AnalogTab::chartWindow() const
{
    return m_chartWindow;
}

void AnalogTab::showChart()
{
    if (!m_chartWindow) {
        m_chartWindow = new chart::ChartWindow(m_calc);
        m_chartWindow->setAttribute(Qt::WA_DeleteOnClose);
        connect(m_chartWindow->chart, &chart::ChartWidget::dragged, this,
                [this](qint64 raw) { edit(analog::Field::int16, QString::number(raw)); });
        ui::place(m_chartWindow, window());
    }
    ui::bringToFront(m_chartWindow);
}

DigitalTab::DigitalTab()
    : table(new table::DataTable(bitbyte::rangeHeaders, false, ui::row13))
{
    setMaximumHeight(ui::maxTabH);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 24, 0, 0);
    layout->setSpacing(8);
    layout->addWidget(ui::section(bitbyte::title));
    for (std::size_t i = 0; i < bitbyte::directions.size(); ++i) {
        const QString& label = bitbyte::directions[i].label;
        auto* line = new QHBoxLayout;
        line->setSpacing(12);
        auto* name = new QLabel(label);
        name->setObjectName(QStringLiteral("converterLabel"));
        name->setFixedWidth(labelW);
        auto* input = new QLineEdit;
        input->setAccessibleName(label);
        ui::installField(input);
        input->setFixedWidth(resultW);
        auto* button = new QPushButton(bitbyte::convert);
        button->setObjectName(QStringLiteral("primaryButton"));
        button->setCursor(Qt::PointingHandCursor);
        auto* output = new QLineEdit;
        output->setObjectName(QStringLiteral("converterResult"));
        output->setAccessibleName(label + QStringLiteral(": resultado"));
        ui::installField(output);
        output->setReadOnly(true);
        output->setFixedWidth(resultW);
        // Right of the result, after a comfortable gap, in a box of fixed height: the message coming or going never
        // moves nor widens the rest of the tab.
        auto* message = new QLabel;
        message->setObjectName(QStringLiteral("converterError"));
        message->setFixedHeight(30);
        message->setMinimumWidth(120);
        message->setWordWrap(true);
        connect(input, &QLineEdit::returnPressed, this, [this, i] { convert(i); });
        connect(button, &QPushButton::clicked, this, [this, i] { convert(i); });
        name->setBuddy(input);
        converters[i] = {input, output, message};
        line->addWidget(name);
        line->addWidget(input);
        line->addWidget(button);
        line->addWidget(output);
        line->addSpacing(12);
        line->addWidget(message, 1);
        layout->addLayout(line);
    }
    // The ranges sit halfway between the converter and the reference, which is at the bottom.
    layout->addStretch(1);
    layout->addWidget(ui::section(bitbyte::rangeTitle));
    table->setObjectName(QStringLiteral("rangesTable"));
    table->setItemDelegateForColumn(bitbyte::equation, new table::EquationDelegate(table));
    table::installCopy(table);
    table->setRows(bitbyte::ranges);
    layout->addWidget(table);
    layout->addLayout(ui::legend(bitbyte::rangeNote, 5, true));
    layout->addStretch(1);
    layout->addWidget(ui::section(bitbyte::referenceTitle));
    layout->addWidget(ui::noteLine(bitbyte::scopeLine, bitbyte::exceptions));
}

void DigitalTab::convert(std::size_t index)
{
    const Converter& c = converters[index];
    const auto value = bitbyte::directions[index].convert(c.input->text());
    c.output->setText(value ? QString::number(*value) : bitbyte::noValue);
    c.message->setText(value ? QString() : bitbyte::invalidInput);
}

void DigitalTab::reset()
{
    for (const Converter& c : converters) {
        c.input->clear();
        c.output->clear();
        c.message->clear();
    }
}

TableTab::TableTab(table::DataTable* table, const QString& title, const QStringList& notes, table::SearchRow* search)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 24, 0, 0);
    layout->setSpacing(8);
    if (!title.isEmpty()) {
        layout->addWidget(ui::section(title));
    }
    if (search) {
        layout->addWidget(search);
    }
    layout->addWidget(table, 1);
    // Without notes, one empty note line keeps the table off the bottom edge of the window.
    layout->addWidget(ui::noteLine(notes.value(0), notes.value(1), true));
}

} // namespace tabs
