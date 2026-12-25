// Search of the Localização das UTRs table (src/core/search.h), the vectors of the Rust search.rs.
#include "search.h"

#include <QTest>

using namespace search;
using namespace Qt::StringLiterals;

class SearchTests : public QObject {
    Q_OBJECT

private slots:
    void searchIgnoresCaseAndAccentsBothWays()
    {
        QCOMPARE(fold(u"Força Ação"_s), u"forca acao"_s);
        const data::Rows rows{{u"UTR501"_s, u"Casa de Força"_s}, {u"UTR520"_s, u"GIS"_s}, {u"SEMD1"_s, u"Usina Itaipú"_s}};
        using Found = std::vector<qsizetype>;
        QCOMPARE(matchingRows(rows, u"forca"_s), Found{0});
        QCOMPARE(matchingRows(rows, u" FORÇA "_s), Found{0});
        QCOMPARE(matchingRows(rows, u"itaipu"_s), Found{2});
        QCOMPARE(matchingRows(rows, u"utr5"_s), (Found{0, 1}));
        QCOMPARE(matchingRows(rows, QString()), (Found{0, 1, 2}));
        QVERIFY(matchingRows(rows, u"forte"_s).empty());
        QVERIFY(matchingCells(rows, u" "_s).empty());
    }

    // The real UTR table: "Ir" marks only the cells that hold the text, and the copy of the marks keeps the rows.
    void marksAndTheirCopyOnTheUtrTable()
    {
        const data::Rows rtu = data::rtuRows();
        const qsizetype location = data::rtuHeaders.indexOf(u"Localização"_s);
        const data::Cells marks = matchingCells(rtu, u"forca"_s);
        QVERIFY(!marks.empty());
        QVERIFY(std::ranges::all_of(marks, [location](const auto& cell) { return cell.second == location; }));
        // Two marks in one row are one line, tab-separated.
        const data::Rows rows{{u"UTR501"_s, u"a"_s, u"x"_s, u"b"_s}, {u"UTR502"_s, u"a"_s, u"y"_s, u"z"_s}};
        QCOMPARE(matchingCells(rows, u"a"_s).size(), std::size_t(2));
        const data::Cells both{{0, 1}, {0, 3}, {1, 1}};
        QCOMPARE(data::cellsTsv(rows, both), u"a\tb"_s + data::lineEnd + u"a"_s);
    }
};

QTEST_GUILESS_MAIN(SearchTests)
#include "search_tests.moc"
