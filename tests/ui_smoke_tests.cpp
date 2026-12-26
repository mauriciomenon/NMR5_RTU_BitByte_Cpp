// The windows on the offscreen platform (src/ui): one action per command, the saved theme, the log of Qt warnings,
// the converter and calculator lines, the chart drag, the tables (search, "Ir", sort, cable groups, copy) and the
// Sobre and guide windows.
#include "app.h"
#include "chart.h"
#include "main_window.h"
#include "theme.h"
#include "ui.h"

#include <QApplication>
#include <QClipboard>
#include <QFile>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QScreen>
#include <QScrollArea>
#include <QScopeGuard>
#include <QScrollBar>
#include <QSettings>
#include <QStyleFactory>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

namespace {

/// Center of the red square of the calculator value in `image`: the pixels that start 8 exact red pixels in a row
/// (the dotted lines to the axes never do).
std::optional<QPointF> redSquare(const QImage& image, QColor red)
{
    double sx = 0, sy = 0;
    int n = 0;
    for (int y = 0; y < image.height(); ++y) {
        int run = 0;
        for (int x = 0; x < image.width(); ++x) {
            run = image.pixelColor(x, y).rgb() == red.rgb() ? run + 1 : 0;
            if (run >= 8) {
                sx += x - 3.5;
                sy += y;
                ++n;
            }
        }
    }
    return n ? std::optional(QPointF(sx / n, sy / n)) : std::nullopt;
}

int countButtons(const QWidget* root, const QString& text)
{
    int n = 0;
    for (const QPushButton* b : root->findChildren<QPushButton*>()) {
        n += b->text() == text ? 1 : 0;
    }
    return n;
}

} // namespace

class UiSmokeTests : public QObject {
    Q_OBJECT

    QTemporaryDir m_dir;
    MainWindow* m_window = nullptr;

    QString logText() const
    {
        QFile file(*app::logDir() + u'/' + app::logFile);
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    }

private slots:
    void initTestCase()
    {
        // Never the user's own settings or log.
        QVERIFY(m_dir.isValid());
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_dir.path());
        qputenv("LOCALAPPDATA", m_dir.path().toLocal8Bit());
        qputenv("XDG_STATE_HOME", m_dir.path().toLocal8Bit());
        qInstallMessageHandler(ui::qtMessage);
        QApplication::setStyle(new ui::MenuBarStyle);
        theme::set(theme::defaultTheme);
        m_window = new MainWindow;
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window));
    }

    void cleanupTestCase()
    {
        delete m_window;
    }

    // REGRA_VISUAL "nada duplicado": one action per command, the keys of the Rust app, the separators of the Python
    // app (before "Gráfico da escala" and "Copiar IP e porta").
    void menusHoldEachCommandOnce()
    {
        QCOMPARE(m_window->windowTitle(), u"NMR5 RTU BitByte "_s + app::version + u" - C++"_s);
        QStringList titles;
        QStringList entries;
        for (QAction* menu : m_window->menuBar()->actions()) {
            titles.append(menu->text());
            for (QAction* a : menu->menu()->actions()) {
                if (!a->isSeparator()) {
                    entries.append(a->text());
                }
            }
        }
        QCOMPARE(titles, (QStringList{u"Arquivo"_s, u"Editar"_s, u"Exibir"_s, u"Configurações"_s, u"Ajuda"_s}));
        QCOMPARE(QSet<QString>(entries.begin(), entries.end()).size(), entries.size());
        const QList<QAction*> edit = m_window->menuBar()->actions()[1]->menu()->actions();
        QCOMPARE(edit[0]->shortcut(), QKeySequence(u"Ctrl+C"_s));
        QCOMPARE(edit[1]->shortcut(), QKeySequence(u"Ctrl+Shift+C"_s));
        QCOMPARE(edit[2]->shortcut(), QKeySequence(u"Ctrl+A"_s));
        const QList<QAction*> view = m_window->menuBar()->actions()[2]->menu()->actions();
        QCOMPARE(view.size(), 7);
        QVERIFY(view[5]->isSeparator());
        QCOMPARE(view[6]->text(), chart::name);
        QCOMPARE(view[6]->shortcut(), QKeySequence(u"Ctrl+G"_s));
        const QList<QAction*> themes = m_window->themeMenu->actions();
        QCOMPARE(themes.size(), qsizetype(theme::themes.size()));
        QVERIFY(themes[qsizetype(theme::defaultTheme)]->isChecked());
        QCOMPARE(countButtons(m_window, u"Gráfico"_s), 1);
        QCOMPARE(countButtons(m_window, u"Converter"_s), 2);
        QCOMPARE(countButtons(m_window, u"Ir"_s), 1);
    }

    void themeChoiceIsSavedAndPainted()
    {
        m_window->setTheme(5);
        QCOMPARE(theme::load(), std::size_t(5));
        QVERIFY(qApp->styleSheet().contains(theme::hex(theme::themes[5].palette.menu)));
        QVERIFY(m_window->themeMenu->actions()[5]->isChecked());
        m_window->setTheme(theme::defaultTheme);
        QCOMPARE(theme::load(), theme::defaultTheme);
    }

    void qtWarningsGoToTheLog()
    {
        qWarning("aviso de teste");
        QVERIFY(logText().contains(u"Qt: aviso de teste"_s));
        QVERIFY(logText().contains(u"---- "_s + QDate::currentDate().toString(Qt::ISODate)));
    }

    void converterLinesAndTheirMessage()
    {
        m_window->tabWidget->setCurrentIndex(1);
        tabs::DigitalTab* tab = m_window->digitalTab;
        m_window->applyArguments({u"--bitbyt"_s, u"36086"_s, u"--pntno"_s, u"4869"_s});
        QCOMPARE(tab->converters[0].output->text(), u"5798"_s);
        QCOMPARE(tab->converters[1].output->text(), u"25133"_s);
        QVERIFY(tab->converters[0].message->text().isEmpty());
        // An error shows "--" and the message beside the result, and moves nothing.
        const QRect field = tab->converters[1].input->geometry();
        const QRect ranges = tab->table->geometry();
        tab->converters[0].input->setText(u"abc"_s);
        tab->convert(0);
        QCOMPARE(tab->converters[0].output->text(), u"--"_s);
        QCOMPARE(tab->converters[0].message->text(), u"Entrada inválida."_s);
        QCoreApplication::processEvents();
        QCOMPARE(tab->converters[1].input->geometry(), field);
        QCOMPARE(tab->table->geometry(), ranges);
    }

    void currentRowOfTheCalculatorIsBold()
    {
        m_window->tabWidget->setCurrentIndex(0);
        m_window->applyArguments({u"--eng"_s, u"37.5"_s});
        tabs::AnalogTab* tab = m_window->analogTab;
        QCOMPARE(tab->status()->text(), u"Dentro da escala"_s);
        const auto& rows = tab->table->shown();
        QCOMPARE(rows.size(), 6);
        for (int r = 0; r < tab->table->rowCount(); ++r) {
            const bool current = rows[r][0] == analog::currentRow;
            QCOMPARE(tab->table->item(r, 0)->font().bold(), current);
            QCOMPARE(tab->table->item(r, 3)->font().bold(), current);
        }
    }

    // The chart window's red point dragged left lowers the INT16, and the field, table and small chart follow.
    void chartPointDragsTheInt16()
    {
        tabs::AnalogTab* tab = m_window->analogTab;
        tab->edit(analog::Field::eng, u"50"_s);
        tab->showChart();
        chart::ChartWindow* window = tab->chartWindow();
        QVERIFY(window && QTest::qWaitForWindowExposed(window));
        QCOMPARE(window->windowTitle(), u"Gráfico da escala - NMR5 RTU BitByte"_s);
        const QColor red = ui::color(theme::palette().error);
        const auto point = redSquare(window->chart->grab().toImage(), red);
        QVERIFY(point);
        const QString before = tab->field(analog::Field::int16)->text();
        QTest::mousePress(window->chart, Qt::LeftButton, {}, point->toPoint());
        QTest::mouseMove(window->chart, (*point - QPointF(100, 0)).toPoint());
        QTest::mouseRelease(window->chart, Qt::LeftButton, {}, (*point - QPointF(100, 0)).toPoint());
        const qint64 after = tab->field(analog::Field::int16)->text().toLongLong();
        QVERIFY2(after < before.toLongLong(), qPrintable(before + u" -> "_s + QString::number(after)));
        QVERIFY(window->findChildren<QLabel*>().size() >= 7);
        window->close();
    }

    // INT16 -1000 in 4-20 mA Unipolar is out of scale and widens the axis: the red point stays inside the plot.
    void negativeInt16WidensTheAxis()
    {
        tabs::AnalogTab* tab = m_window->analogTab;
        tab->edit(analog::Field::int16, u"-1000"_s);
        QCOMPARE(tab->status()->text(), u"Fora da escala (4-20 mA Unipolar)"_s);
        auto* small = tab->findChild<chart::ChartWidget*>();
        const auto point = redSquare(small->grab().toImage(), ui::color(theme::palette().error));
        QVERIFY(point && point->x() >= 88);
        tab->reset();
    }

    void searchMarksSortAndCopy()
    {
        m_window->tabWidget->setCurrentIndex(2);
        m_window->applyArguments({u"--search"_s, u"forca"_s, u"--sort"_s, u"6"_s});
        table::DataTable* rtu = m_window->rtuTable;
        QVERIFY(rtu->shown().size() > 0 && rtu->shown().size() < 66);
        QVERIFY(!rtu->found().empty());
        // Sorted by Cota [m] with the search on: the marks are found again in the new order.
        QStringList cotas;
        for (const QStringList& row : rtu->shown()) {
            cotas.append(row[6]);
        }
        QVERIFY(std::ranges::is_sorted(cotas, [](const QString& a, const QString& b) { return data::compareCells(a, b) < 0; }));
        // Editar > Copiar without a selected cell copies the marks, one line per row.
        rtu->clearSelection();
        const QString marks = table::valueText(rtu);
        QCOMPARE(marks.split(data::lineEnd).size(), rtu->shown().size());
        QVERIFY(marks.split(data::lineEnd).first().contains(u"Força"_s));
        // Copiar tabela: header and the filtered rows.
        const QStringList lines = table::tableText(rtu).split(data::lineEnd);
        QCOMPARE(lines.size(), rtu->shown().size() + 1);
        QCOMPARE(lines.first(), data::rtuHeaders.join(u'\t'));
        m_window->resetAll();
        QCOMPARE(rtu->shown().size(), 66);
        QVERIFY(rtu->found().empty());
    }

    // 1.3.1: on a small screen the window fits, shrinks and the calculator scrolls (1920x1080 at 150%, 1366x768).
    void windowFitsASmallScreen()
    {
        QCOMPARE(firstSize({1920, 1032}), QSize(1060, 760));
        QCOMPARE(firstSize({1280, 672}), QSize(1060, 632));
        QVERIFY(m_window->minimumSizeHint().height() < 632);
        const QSize before = m_window->size();
        m_window->tabWidget->setCurrentIndex(0);
        m_window->resize(firstSize({1280, 672}));
        auto* area = m_window->tabWidget->currentWidget();
        QVERIFY(area->isAncestorOf(m_window->analogTab));
        QTRY_VERIFY(qobject_cast<QScrollArea*>(area)->verticalScrollBar()->maximum() > 0);
        m_window->resize(before);
        QTRY_COMPARE(qobject_cast<QScrollArea*>(area)->verticalScrollBar()->maximum(), 0);
    }

    // The user's way in: typing in a field recalculates the others.
    void typingInAFieldRecalculates()
    {
        QLineEdit* eng = nullptr;
        QLineEdit* int16 = nullptr;
        for (QLineEdit* edit : m_window->analogTab->findChildren<QLineEdit*>()) {
            eng = edit->accessibleName() == u"Valor de ENG" ? edit : eng;
            int16 = edit->accessibleName() == u"INT16" ? edit : int16;
        }
        QVERIFY(eng && int16);
        eng->selectAll();
        QTest::keyClicks(eng, u"50"_s);
        QCOMPARE(int16->text(), u"19660"_s);
        m_window->analogTab->reset();
    }

    // The theme's selected color fills the cell: the Windows 11 style alone only frames it.
    void selectedCellIsFilled()
    {
        m_window->tabWidget->setCurrentIndex(2);
        table::DataTable* rtu = m_window->rtuTable;
        // The style of the real window: the offscreen platform would use another one, which does fill the cell.
        const std::unique_ptr<QStyle> windows11(QStyleFactory::create(u"windows11"_s));
        if (windows11) {
            rtu->setStyle(windows11.get());
        }
        const auto restore = qScopeGuard([rtu] { rtu->setStyle(nullptr); });
        const QRect cell = rtu->visualRect(rtu->model()->index(1, 1));
        const auto background = [&] {
            return rtu->viewport()->grab().toImage().pixelColor(cell.left() + 4, cell.center().y());
        };
        QTest::mouseClick(rtu->viewport(), Qt::LeftButton, {}, cell.center());
        QCOMPARE(background(), ui::color(theme::palette().selected));
        rtu->clearSelection();
        QVERIFY(background() != ui::color(theme::palette().selected));
    }

    void channelMarkAndTipStayOnScreen()
    {
        table::ChannelTable* channels = m_window->channelTable;
        const auto row = std::ranges::find_if(channels->shown(), [](const QStringList& r) { return r[0] == u"UTR506"; })
                         - channels->shown().begin();
        QCOMPARE(channels->item(int(row), 0)->text(), u"UTR506*"_s);
        QCOMPARE(channels->item(int(row), 3)->toolTip(), u"IEC 104 (TCP): IP 172.31.93.14, porta 2404"_s);
        channels->setCurrentCell(int(row), 0);
        QCOMPARE(table::valueText(channels), u"UTR506"_s);
        QVERIFY(!table::tableText(channels).contains(u'*'));
    }

    void cableGroupsOpenByClickEnterAndSpace()
    {
        m_window->tabWidget->setCurrentIndex(4);
        table::CableTable* cables = m_window->cableTable;
        QCOMPARE(cables->rowCount(), 42);
        const auto groupRow = [cables](const QString& wires) {
            const auto it = std::ranges::find_if(cables->shown(), [&](const QStringList& r) { return r[3] == wires; });
            return int(it - cables->shown().begin());
        };
        const auto click = [cables, groupRow](const QString& wires) {
            const QModelIndex cell = cables->model()->index(groupRow(wires), 0);
            cables->scrollTo(cell);
            QTest::mouseClick(cables->viewport(), Qt::LeftButton, {}, cables->visualRect(cell).center());
        };
        click(u"51-59"_s);
        QCOMPARE(cables->rowCount(), 42 + 9);
        cables->setCurrentCell(groupRow(u"91-99"_s), 0);
        QTest::keyClick(cables, Qt::Key_Space);
        cables->setCurrentCell(groupRow(u"01-09"_s), 0);
        QTest::keyClick(cables, Qt::Key_Return);
        QCOMPARE(cables->rowCount(), 42 + 27);
        const int open = groupRow(u"51-59"_s);
        QCOMPARE(cables->item(open, int(data::cablePair))->text(), data::cableGroupOpen + u" 17-20"_s);
        QCOMPARE(cables->shown()[open + 1][3], u"51"_s);
        // The marks are on screen only.
        QVERIFY(!table::tableText(cables).contains(data::cableGroupOpen));
        click(u"51-59"_s);
        QCOMPARE(cables->rowCount(), 42 + 18);
        // Sorting moves the rows: Enter then opens or closes no other group than one chosen again.
        cables->setCurrentCell(groupRow(u"01-09"_s), 0);
        QHeaderView* header = cables->horizontalHeader();
        for (int clicks = 0; clicks < 2; ++clicks) {
            QTest::mouseClick(header->viewport(), Qt::LeftButton, {},
                              QPoint(header->sectionViewportPosition(3) + header->sectionSize(3) / 2, header->height() / 2));
            QCOMPARE(header->sortIndicatorSection(), 3);
            QCOMPARE(cables->currentRow(), -1);
            QTest::keyClick(cables, Qt::Key_Return);
            QCOMPARE(cables->rowCount(), 42 + 18);
        }
        cables->setCurrentCell(groupRow(u"01-09"_s), 0);
        QTest::keyClick(cables, Qt::Key_Return);
        QCOMPARE(cables->rowCount(), 42 + 9);
        header->setSortIndicator(-1, Qt::AscendingOrder);
    }

    // Ctrl+C with text of the status line selected copies it, not the table; an empty cell or field copies nothing.
    void statusLineAndEmptyTextsCopy()
    {
        m_window->tabWidget->setCurrentIndex(0);
        m_window->activateWindow();
        tabs::AnalogTab* tab = m_window->analogTab;
        QLabel* status = tab->status();
        status->setFocus();
        QTRY_COMPARE(QApplication::focusWidget(), status);
        m_window->selectAll();
        m_window->copySelection();
        QCOMPARE(QApplication::clipboard()->text(), u"Dentro da escala"_s);
        tab->field(analog::Field::eng)->clear();
        tab->field(analog::Field::eng)->setFocus();
        m_window->copySelection();
        QCOMPARE(QApplication::clipboard()->text(), u"Dentro da escala"_s);
        tab->reset();
    }

    // The "Atual" row coming or going moves the rows: the selection would point at another one.
    void selectionEndsWhenTheCalculatorRowsChange()
    {
        tabs::AnalogTab* tab = m_window->analogTab;
        tab->table->setCurrentCell(2, 1);
        QCOMPARE(table::valueText(tab->table), u"50"_s);
        tab->edit(analog::Field::eng, u"10"_s);
        QCOMPARE(tab->table->rowCount(), 6);
        QVERIFY(table::valueText(tab->table).isEmpty());
        // An invalid scale: no table, no chart, and the chart window without its texts.
        tab->edit(analog::Field::scale, u"x"_s);
        QCOMPARE(tab->table->rowCount(), 0);
        tab->edit(analog::Field::max, u"100"_s);
        // An invalid value: no red point, and its message in the chart window.
        tab->edit(analog::Field::eng, u"abc"_s);
        tab->showChart();
        chart::ChartWindow* window = tab->chartWindow();
        QVERIFY(!redSquare(window->chart->grab().toImage(), ui::color(theme::palette().error)));
        const auto labels = window->findChildren<QLabel*>();
        QVERIFY(std::ranges::any_of(labels, [](const QLabel* l) { return l->text() == u"Valor de ENG inválido."; }));
        window->close();
        tab->reset();
    }

    // Wider fonts (Linux, FreeBSD) widen every field column by the same measure: no label is cut.
    void fieldColumnsFitTheirLabels()
    {
        tabs::AnalogTab* tab = m_window->analogTab;
        const auto labels = tab->findChildren<QLabel*>(u"fieldLabel"_s);
        QCOMPARE(labels.size(), 8);
        const auto check = [&] {
            tab->fit();
            QCoreApplication::processEvents();
            for (const QLabel* label : labels) {
                QVERIFY2(label->width() >= label->sizeHint().width(), qPrintable(label->text()));
                QCOMPARE(label->width(), labels.first()->width());
            }
            for (const analog::Field f : analog::fields) {
                QCOMPARE(tab->field(f)->width(), labels.first()->width());
            }
        };
        check();
        const int normal = labels.first()->width();
        QVERIFY(normal >= ui::fieldW);
        tab->setStyleSheet(u"QLabel#fieldLabel { font-size: 24px; }"_s);
        check();
        QVERIFY(labels.first()->width() > normal);
        tab->setStyleSheet({});
        check();
        QCOMPARE(labels.first()->width(), normal);
    }

    void aboutClosesWithEnterAndEsc()
    {
        for (const Qt::Key key : {Qt::Key_Escape, Qt::Key_Return}) {
            m_window->showAbout();
            auto* about = m_window->findChild<windows::AboutWindow*>();
            QVERIFY(about && QTest::qWaitForWindowExposed(about));
            QCOMPARE(about->windowTitle(), u"Sobre - NMR5 RTU BitByte"_s);
            QCOMPARE(about->size(), QSize(600, 412));
            QTest::keyClick(about, key);
            QTRY_VERIFY(!m_window->findChild<windows::AboutWindow*>());
        }
    }

    void guideLoadsAndIsWrittenWithItsFigures()
    {
        const QString logBefore = logText();
        m_window->showGuide();
        auto* guide = qobject_cast<windows::GuideWindow*>(QApplication::topLevelWidgets().last());
        for (QWidget* w : QApplication::topLevelWidgets()) {
            if (auto* g = qobject_cast<windows::GuideWindow*>(w)) {
                guide = g;
            }
        }
        QVERIFY(guide && QTest::qWaitForWindowExposed(guide));
        // 840x760 on a larger screen; never past the free area of this one.
        QVERIFY(guide->screen()->availableGeometry().contains(guide->geometry()));
        QCOMPARE(guide->windowTitle(), u"Guia NMR5 - NMR5 RTU BitByte"_s);
        QVERIFY(guide->browser->toPlainText().contains(u"Guia NMR5"_s));
        // No Qt warning (a missing figure, a style sheet that does not parse) while it loads; the offscreen platform
        // only says it cannot raise a window.
        QStringList faults;
        for (const QString& line : logText().mid(logBefore.size()).split(u'\n', Qt::SkipEmptyParts)) {
            if (line.startsWith(u"Qt: ") && !line.contains(u"This plugin does not support")) {
                faults.append(line);
            }
        }
        QVERIFY2(faults.isEmpty(), qPrintable(faults.join(u'\n')));
        const QString page = windows::writeGuide(m_dir.path() + u"/guia"_s);
        QFile file(page);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QString html = QString::fromUtf8(file.readAll());
        static const QRegularExpression image(u"src=\"(img/[^\"]+)\""_s);
        int figures = 0;
        for (const auto& match : image.globalMatch(html)) {
            QVERIFY2(QFile::exists(m_dir.path() + u"/guia/"_s + match.captured(1)), qPrintable(match.captured(1)));
            ++figures;
        }
        QVERIFY(figures >= 11);
        guide->close();
    }
};

QTEST_MAIN(UiSmokeTests)
#include "ui_smoke_tests.moc"
