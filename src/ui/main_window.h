#pragma once

// Main window (Rust main.rs MainView): the menu bar, the five tabs, the theme square and the windows it opens.

#include "table.h"
#include "tabs.h"
#include "windows.h"

#include <QMainWindow>
#include <QPointer>

#include <array>

class QAction;
class QMenu;
class QTabWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow();

    tabs::AnalogTab* analogTab;
    tabs::DigitalTab* digitalTab;
    table::DataTable* rtuTable;
    table::ChannelTable* channelTable;
    table::CableTable* cableTable;
    table::SearchRow* rtuSearch;
    QTabWidget* tabWidget;
    QMenu* themeMenu;

    /// Show theme `index` in every window (Rust theme::set); what paints by hand reads theme::palette().
    void applyTheme(std::size_t index);
    /// Configurações > Tema and the theme square (Rust set_theme): show `index` and keep it for the next run.
    void setTheme(std::size_t index);
    /// Table the Editar menu copies from: the one of the tab on screen.
    [[nodiscard]] table::DataTable* currentTable() const;
    /// Editar > Copiar: the focused field's selection (or its whole text) or the text selected in the status line, else
    /// the selected cells of the tab's table (the whole table after Selecionar tudo), else the cells "Ir" marked.
    void copySelection();
    /// Editar > Selecionar tudo: the text of the focused field or status line, else the table of the tab.
    void selectAll();
    /// Arquivo > Limpar filtros/cálculos: converter, calculator, search and selections back to the start.
    void resetAll();
    /// One guide window: opening it again brings it back (also from minimized) to the front.
    void showGuide();
    /// One Sobre window: opening it while it is open brings it to the front.
    void showAbout();
    /// Capture scripts, no clicking, the flags of the Rust app (main.rs): "--bitbyt N" / "--pntno N" convert N,
    /// "--eng X" types X in Valor de ENG, "--search TEXT" searches Localização das UTRs and presses Ir, "--sort 6" /
    /// "--sort 6,6" click header 6 of the tab's table once / twice, "--menu N" opens menu N (0-4) of the bar
    /// ("--menu 3 --themes" with Tema open), "--chart" / "--guide" / "--about" open those windows.
    void applyArguments(const QStringList& args);

private:
    void setupMenus();

    std::array<table::DataTable*, 5> m_tables{};
    QList<QAction*> m_themeActions;
    QPointer<windows::GuideWindow> m_guide;
    QPointer<windows::AboutWindow> m_about;
};

/// Value after `name` in `args`, or empty.
[[nodiscard]] QString argument(const QStringList& args, const QString& name);

/// First size of the window on a screen with `available` room: the size of the Rust app, or what fits.
[[nodiscard]] QSize firstSize(QSize available);
