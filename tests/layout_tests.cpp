// Table column widths and axis label spacing (src/core/layout.h), the vectors of the Rust layout.rs.
#include "layout.h"

#include <QTest>

using namespace layout;
using namespace Qt::StringLiterals;

class LayoutTests : public QObject {
    Q_OBJECT

private slots:
    // The rule every port copies ("caracteres x 8 + 28, cabecalho x 1,1 + 1"), with the widths of the channel table
    // in the native capture of the Rust 2.0.0 (1060 px window).
    void columnWidthRuleOfEveryPort()
    {
        const data::Rows rows{{u"UTR506-1*"_s, u"201"_s}};
        QCOMPARE(columnWidths({u"UTR"_s, u"Canal alternativo"_s}, rows),
                 (std::vector<Col>{{100., data::Align::left}, {180., data::Align::center}}));
        // The 8 columns in the 1026 px inside the table.
        QCOMPARE(fitWidths({100., 76., 76., 180., 180., 148., 148., 68.}, 1026.),
                 (std::vector<double>{100., 90., 90., 180., 180., 148., 148., 90.}));
    }

    void columnsAreEqualUnlessATextNeedsMore()
    {
        QCOMPARE(fitWidths({50., 80., 60.}, 600.), (std::vector<double>{200., 200., 200.}));
        // The 356 px equation keeps its width; the others share the rest equally.
        QCOMPARE(fitWidths({150., 60., 110., 90., 356.}, 1000.), (std::vector<double>{161., 161., 161., 161., 356.}));
        // 170 > 161: a second pass fixes it too.
        QCOMPARE(fitWidths({170., 60., 110., 90., 356.}, 1000.), (std::vector<double>{170., 158., 158., 158., 356.}));
        // Two columns wider than the first share (250): the rest split what they leave.
        QCOMPARE(fitWidths({300., 400., 50., 50.}, 1000.), (std::vector<double>{300., 400., 150., 150.}));
        // Too narrow for every text: in proportion.
        QCOMPARE(fitWidths({100., 300.}, 200.), (std::vector<double>{50., 150.}));
    }

    void axisLabelsNeverOverlapAndKeepTheEnds()
    {
        QCOMPARE(spaced({0., 10., 30., 100.}, 16.), (std::vector<bool>{true, false, true, true}));
        // Unsorted input, last two too close: the intermediate one goes, the end stays.
        QCOMPARE(spaced({100., 0., 90., 50.}, 16.), (std::vector<bool>{true, true, false, true}));
        QCOMPARE(spaced({5.}, 16.), std::vector<bool>{true});
        QVERIFY(spaced({}, 16.).empty());
    }
};

QTEST_GUILESS_MAIN(LayoutTests)
#include "layout_tests.moc"
