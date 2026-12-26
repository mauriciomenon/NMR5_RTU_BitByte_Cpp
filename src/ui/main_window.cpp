#include "main_window.h"

#include "app.h"
#include "chart.h"
#include "theme.h"
#include "ui.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QTabWidget>
#include <QVBoxLayout>

namespace {

/// `widget` inside a container: it grows up to its maximum height and the rest of the room stays empty below.
QWidget* capped(QWidget* widget)
{
    auto* box = new QWidget;
    auto* layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(widget, 1000);
    layout->addStretch(1);
    return box;
}

/// `widget` in an area without a frame that scrolls when the window is smaller than it (small screens).
QWidget* scrolled(QWidget* widget)
{
    auto* area = new QScrollArea;
    area->setFrameShape(QFrame::NoFrame);
    area->setWidgetResizable(true);
    area->setWidget(widget);
    // The page keeps the background of the window.
    widget->setAutoFillBackground(false);
    area->viewport()->setAutoFillBackground(false);
    return area;
}

/// First size of the window.
constexpr QSize windowSize{1060, 760};

/// One entry of a menu: its label, its key and what it does; no label is a separator.
struct Entry {
    QString label;
    QKeySequence key;
    std::function<void()> run;
};

} // namespace

QString argument(const QStringList& args, const QString& name)
{
    const qsizetype at = args.indexOf(name);
    return at >= 0 && at + 1 < args.size() ? args[at + 1] : QString();
}

QSize firstSize(QSize available)
{
    return windowSize.boundedTo(available - ui::windowFrame);
}

MainWindow::MainWindow()
    : analogTab(new tabs::AnalogTab)
    , digitalTab(new tabs::DigitalTab)
    , rtuTable(new table::DataTable(data::rtuHeaders, true, ui::row14, true))
    , channelTable(new table::ChannelTable(data::channelHeaders.mid(0, data::channelShown)))
    , cableTable(new table::CableTable(data::cableHeaders))
    , rtuSearch(new table::SearchRow(rtuTable))
    , tabWidget(new QTabWidget)
    , themeMenu(nullptr)
{
    setWindowTitle(app::windowTitle());
    for (const qsizetype column : data::cableColorColumns) {
        cableTable->setItemDelegateForColumn(int(column), new table::SwatchDelegate(cableTable));
    }
    // The tables built into the app (data/*.csv): one source, nothing read from elsewhere.
    rtuTable->setRows(data::rtuRows(), table::Alignment::center);
    channelTable->setRows(data::channelRows(), table::Alignment::center);
    cableTable->setRows(data::cableRows(), table::Alignment::center);
    table::installCopy(rtuTable);
    table::installCopy(cableTable);
    // IP and Porta are not columns: the rows that have them get a copy entry.
    table::installCopy(channelTable, [this](QMenu* menu, int row) {
        const auto address = row >= 0 ? data::channelAddress(channelTable->shown()[row]) : std::nullopt;
        if (address) {
            const QString text = address->first + u':' + address->second;
            menu->addSeparator();
            menu->addAction(data::copyAddress, this, [text] { ui::copyText(text); });
        }
    });
    m_tables = {analogTab->table, digitalTab->table, rtuTable, channelTable, cableTable};
    // Only the UTR table has a search.
    const QList<QWidget*> pages{scrolled(analogTab), scrolled(capped(digitalTab)), new tabs::TableTab(rtuTable, {}, {}, rtuSearch),
                                new tabs::TableTab(channelTable, {}, data::channelNotes, nullptr),
                                new tabs::TableTab(cableTable, data::cableTitle, {}, nullptr)};
    for (qsizetype i = 0; i < pages.size(); ++i) {
        tabWidget->addTab(pages[i], tabs::names[i]);
    }
    // The theme square at the right of the tabs: a click shows the next theme.
    auto* square = new QPushButton;
    square->setObjectName(QStringLiteral("themeCycleButton"));
    square->setToolTip(QStringLiteral("tema"));
    square->setFixedSize(14, 14);
    connect(square, &QPushButton::clicked, this, [this] { setTheme((theme::current() + 1) % theme::themes.size()); });
    auto* corner = new QWidget;
    auto* cornerLayout = new QHBoxLayout(corner);
    cornerLayout->setContentsMargins(8, 0, 4, 6);
    cornerLayout->addWidget(square);
    tabWidget->setCornerWidget(corner, Qt::TopRightCorner);
    setCentralWidget(new ui::Centered(tabWidget));
    setupMenus();
    applyTheme(theme::current());
    resize(firstSize(screen()->availableSize()));
}

void MainWindow::setupMenus()
{
    // Each command in one menu only, with its key; the native menus draw the key and keep the menu on screen.
    std::vector<std::pair<QString, std::vector<Entry>>> menus{
        {QStringLiteral("Arquivo"),
         {{QStringLiteral("Limpar filtros/cálculos"), {}, [this] { resetAll(); }},
          {QStringLiteral("Sair"), QKeySequence(Qt::CTRL | Qt::Key_Q), [this] { close(); }}}},
        {QStringLiteral("Editar"),
         {{data::copy, QKeySequence(Qt::CTRL | Qt::Key_C), [this] { copySelection(); }},
          {data::copyTable, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_C), [this] { ui::copyText(table::tableText(currentTable())); }},
          {QStringLiteral("Selecionar tudo"), QKeySequence(Qt::CTRL | Qt::Key_A), [this] { selectAll(); }}}},
        {QStringLiteral("Exibir"), {}},
        {QStringLiteral("Configurações"), {}},
        {QStringLiteral("Ajuda"),
         {{windows::guideName, QKeySequence(Qt::Key_F1), [this] { showGuide(); }},
          {windows::guideBrowserName, {}, &windows::openGuideInBrowser},
          {windows::aboutName, {}, [this] { showAbout(); }}}},
    };
    for (int i = 0; i < int(tabs::names.size()); ++i) {
        menus[2].second.push_back({tabs::names[i], QKeySequence(Qt::CTRL | Qt::Key(Qt::Key_1 + i)),
                                   [this, i] { tabWidget->setCurrentIndex(i); }});
    }
    menus[2].second.push_back({});
    menus[2].second.push_back({chart::name, QKeySequence(Qt::CTRL | Qt::Key_G), [this] { analogTab->showChart(); }});
    for (const auto& [title, entries] : menus) {
        QMenu* menu = menuBar()->addMenu(title);
        for (const Entry& entry : entries) {
            if (entry.label.isEmpty()) {
                menu->addSeparator();
                continue;
            }
            QAction* action = menu->addAction(entry.label, this, entry.run);
            action->setShortcut(entry.key);
        }
        if (title == u"Configurações") {
            themeMenu = menu->addMenu(QStringLiteral("Tema"));
            auto* group = new QActionGroup(this);
            group->setExclusive(true);
            for (std::size_t t = 0; t < theme::themes.size(); ++t) {
                QAction* action = themeMenu->addAction(QString::fromLatin1(theme::themes[t].name));
                action->setCheckable(true);
                connect(action, &QAction::triggered, this, [this, t] { setTheme(t); });
                group->addAction(action);
                m_themeActions.append(action);
            }
        }
    }
}

table::DataTable* MainWindow::currentTable() const
{
    return m_tables[std::size_t(tabWidget->currentIndex())];
}

void MainWindow::copySelection()
{
    if (auto* field = qobject_cast<QLineEdit*>(QApplication::focusWidget())) {
        ui::copyText(field->selectedText().isEmpty() ? field->text() : field->selectedText());
    } else if (auto* label = qobject_cast<QLabel*>(QApplication::focusWidget()); label && label->hasSelectedText()) {
        // The status line of the calculator: this shortcut comes before the label's own copy.
        ui::copyText(label->selectedText());
    } else {
        table::copySelection(currentTable());
    }
}

void MainWindow::selectAll()
{
    if (auto* field = qobject_cast<QLineEdit*>(QApplication::focusWidget())) {
        field->selectAll();
    } else if (auto* label = qobject_cast<QLabel*>(QApplication::focusWidget())) {
        label->setSelection(0, int(label->text().size()));
    } else {
        // The whole table replaces the "Ir" marks, as a click on a cell does.
        currentTable()->mark({});
        currentTable()->selectAll();
    }
}

void MainWindow::applyTheme(std::size_t index)
{
    theme::set(index);
    // The whole app, as the Rust palette: every window (main, chart, dialogs) takes the theme and repaints.
    qApp->setStyleSheet(theme::styleSheet());
    for (qsizetype t = 0; t < m_themeActions.size(); ++t) {
        m_themeActions[t]->setChecked(std::size_t(t) == theme::current());
    }
    // The links of an open Sobre or Linux notice in the new accent.
    ui::relink();
    // The new font metrics change what each column needs; the chart window's values are rich text in its colors.
    for (table::DataTable* t : m_tables) {
        t->fit();
    }
    analogTab->fit();
    if (analogTab->chartWindow()) {
        analogTab->chartWindow()->refresh();
    }
}

void MainWindow::setTheme(std::size_t index)
{
    applyTheme(index);
    // A settings file that cannot be written only loses the choice, as the Rust app, which logs it.
    if (!theme::save(theme::current())) {
        app::logError(QStringLiteral("tema: nao gravado"));
    }
}

void MainWindow::resetAll()
{
    digitalTab->reset();
    analogTab->reset();
    rtuSearch->input->clear();
    // Every table, as the Rust app: nothing selected is left to copy.
    for (table::DataTable* t : m_tables) {
        t->clearSelection();
    }
}

void MainWindow::showGuide()
{
    if (!m_guide) {
        m_guide = new windows::GuideWindow;
        m_guide->setAttribute(Qt::WA_DeleteOnClose);
        ui::place(m_guide, this);
    }
    ui::bringToFront(m_guide);
}

void MainWindow::showAbout()
{
    if (!m_about) {
        m_about = new windows::AboutWindow(this);
    }
    ui::bringToFront(m_about);
}

void MainWindow::applyArguments(const QStringList& args)
{
    const QStringList converters{QStringLiteral("--bitbyt"), QStringLiteral("--pntno")};
    for (std::size_t i = 0; i < 2; ++i) {
        if (const QString number = argument(args, converters[qsizetype(i)]); !number.isEmpty()) {
            digitalTab->converters[i].input->setText(number);
            digitalTab->convert(i);
        }
    }
    if (const QString eng = argument(args, QStringLiteral("--eng")); !eng.isEmpty()) {
        analogTab->edit(analog::Field::eng, eng);
    }
    if (const QString query = argument(args, QStringLiteral("--search")); !query.isEmpty()) {
        rtuSearch->input->setText(query);
        rtuSearch->select();
    }
    QHeaderView* header = currentTable()->horizontalHeader();
    for (const QString& column : argument(args, QStringLiteral("--sort")).split(u',', Qt::SkipEmptyParts)) {
        bool ok = false;
        const int c = column.toInt(&ok);
        if (ok && c >= 0 && c < currentTable()->columnCount()) {
            // A second click on the same header sorts descending, as a click on the header does.
            const bool down = header->sortIndicatorSection() == c && header->sortIndicatorOrder() == Qt::AscendingOrder;
            header->setSortIndicator(c, down ? Qt::DescendingOrder : Qt::AscendingOrder);
        }
    }
    const QList<QAction*> menus = menuBar()->actions();
    bool ok = false;
    const int menu = argument(args, QStringLiteral("--menu")).toInt(&ok);
    if (ok && menu >= 0 && menu < menus.size()) {
        menuBar()->setActiveAction(menus[menu]);
        QMenu* opened = menus[menu]->menu();
        if (args.contains(QStringLiteral("--themes")) && opened->actions().contains(themeMenu->menuAction())) {
            opened->setActiveAction(themeMenu->menuAction());
            themeMenu->popup(opened->mapToGlobal(opened->actionGeometry(themeMenu->menuAction()).topRight()));
        }
    }
    if (args.contains(QStringLiteral("--chart"))) {
        analogTab->showChart();
    }
    if (args.contains(QStringLiteral("--guide"))) {
        showGuide();
    }
    if (args.contains(QStringLiteral("--about"))) {
        showAbout();
    }
}
