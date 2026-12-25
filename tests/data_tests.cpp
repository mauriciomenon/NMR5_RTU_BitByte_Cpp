// Tables (src/core/data.h): the CSV files built into the app, checked against the SCADA database extract in
// docs/banco_scada and document 6006-DC-7199-E, and the sort and cell rules of the Rust data.rs.
#include "data.h"

#include <QFile>
#include <QHash>
#include <QTest>

using namespace data;
using namespace Qt::StringLiterals;

namespace {

/// A table of the database extract as maps from column name to value.
QList<QHash<QString, QString>> database(const QString& name)
{
    QFile file(QStringLiteral(NMR5_SOURCE_DIR "/docs/banco_scada/") + name);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QString text = QString::fromUtf8(file.readAll());
    const QStringList header = parseCsv(u"x\n"_s + text.section(u'\n', 0, 0)).value(0);
    QList<QHash<QString, QString>> rows;
    for (const QStringList& row : parseCsv(text)) {
        QHash<QString, QString> map;
        for (qsizetype c = 0; c < header.size(); ++c) {
            map.insert(header[c], row.value(c));
        }
        rows.append(map);
    }
    return rows;
}

QHash<QString, QHash<QString, QString>> byKey(const QList<QHash<QString, QString>>& rows, const QString& key)
{
    QHash<QString, QHash<QString, QString>> out;
    for (const auto& row : rows) {
        out.insert(row.value(key), row);
    }
    return out;
}

QStringList column(const Rows& rows, qsizetype c)
{
    QStringList out;
    for (const QStringList& row : rows) {
        out.append(row[c]);
    }
    return out;
}

} // namespace

class DataTests : public QObject {
    Q_OBJECT

private slots:
    void tsvPastesAsCells()
    {
        const Rows rows{{u"UTR501"_s, u"1"_s}, {u"a\tb"_s, u"c\nd"_s}};
        QCOMPARE(tsv(rows), u"UTR501\t1"_s + lineEnd + u"a b\tc d"_s);
    }

    void onlyTheIec104RowsGetAnAddressTip()
    {
        QStringList tips;
        QStringList marked;
        for (const QStringList& row : channelRows()) {
            if (const auto address = channelAddress(row)) {
                tips.append(channelTip(*address));
                marked.append(row[0]);
            }
        }
        QCOMPARE(tips, (QStringList{u"IEC 104 (TCP): IP 172.31.93.14, porta 2404"_s,
                                    u"IEC 104 (TCP): IP 172.31.93.56, porta 2404"_s}));
        // The "*" of the table marks exactly the rows the note is about.
        QCOMPARE(marked, (QStringList{u"UTR506"_s, u"UTR506-1"_s}));
        QCOMPARE(channelHeaders.mid(channelShown), (QStringList{u"IP"_s, u"Porta"_s}));
    }

    void cellKindsGiveTheColumnAlignment()
    {
        const std::pair<const char16_t*, CellKind> cases[] = {
            {u"6553", CellKind::number},  {u"-0.00152593", CellKind::number}, {u"1.23457e+06", CellKind::number},
            {u"0x4ccc", CellKind::code},   {u"0-2047", CellKind::code},        {u"10000-11023", CellKind::code},
            {u"10.0.0.1", CellKind::code}, {u"--", CellKind::empty},           {u"", CellKind::empty},
            {u"UTR501", CellKind::text},   {u"C-D", CellKind::text},           {u"inf", CellKind::text},
            {u"PNTNO = BITBYT", CellKind::text}, {u"127,6", CellKind::text},   {u"+5", CellKind::number},
        };
        for (const auto& [cell, kind] : cases) {
            QVERIFY2(cellKind(QString::fromUtf16(cell)) == kind, qPrintable(QString::fromUtf16(cell)));
        }
        QCOMPARE(align(CellKind::number), Align::center);
        QCOMPARE(align(CellKind::code), Align::center);
        QCOMPARE(align(CellKind::text), Align::left);
        // A column of ranges with one "-" (pseudo point) stays a centered code column.
        QCOMPARE(std::max(cellKind(u"-"_s), cellKind(u"0-2047"_s)), CellKind::code);
        QCOMPARE(cellKind(u"10.000-11.023"_s), CellKind::code);
    }

    void csvHeadersAreTheOnesOfEveryApp()
    {
        const auto firstLine = [](const QString& name) {
            QFile file(u":/data/"_s + name);
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readLine()).trimmed() : QString();
        };
        QCOMPARE(firstLine(u"rtu_rows.csv"_s), u"utr,som,logic,link,localizacao,unidade,cota,eixo"_s);
        QCOMPARE(firstLine(u"cable_rows.csv"_s), u"cor,pb,par,fio,anilha,corAnilha"_s);
        QCOMPARE(firstLine(u"rtu_channel_rows.csv"_s),
                 u"utr,logic,canal,canal_alternativo,endereco,protocolo,tipo_canal,baud,ip,porta"_s);
    }

    void rtuTableHas66RowsEndingWithSemd()
    {
        const Rows rtu = rtuRows();
        QCOMPARE(rtu.size(), 66);
        QVERIFY(std::ranges::all_of(rtu, [](const QStringList& r) { return r.size() == 8; }));
        QCOMPARE(rtu[64], (QStringList{u"SEMD1"_s, u"-"_s, u"102"_s, u"68"_s, u"-"_s, u"-"_s, u"-"_s, u"-"_s}));
        QCOMPARE(rtu[65], (QStringList{u"SEMD3"_s, u"-"_s, u"105"_s, u"72"_s, u"-"_s, u"-"_s, u"-"_s, u"-"_s}));
        const QStringList names = column(rtu, 0);
        QCOMPARE(QSet<QString>(names.begin(), names.end()).size(), 66);
        // SOM with 3 digits in each number, as in the SSA; a quoted decimal comma stays one field.
        QCOMPARE(rtu[0][1], u"A001R001"_s);
        QCOMPARE(std::ranges::find_if(rtu, [](const QStringList& r) { return r[0] == u"UTR532"; })->at(6), u"127,6"_s);
    }

    // External reference: the database extract in docs/banco_scada, joined as tools/gen_rtu_channel_table.py does.
    void channelTableIsTheDatabaseJoin()
    {
        const auto rtus = byKey(database(u"RANGER_SORTU.csv"_s), u"RTUNAM"_s);
        const auto channels = byKey(database(u"RANGER_SOPCP.csv"_s), u"CHANUM"_s);
        QVERIFY(!rtus.isEmpty() && !channels.isEmpty());
        const Rows rows = channelRows();
        QCOMPARE(rows.size(), 66);
        QCOMPARE(column(rows, 0), column(rtuRows(), 0));
        for (const QStringList& row : rows) {
            QCOMPARE(row.size(), channelHeaders.size());
            const auto rtu = rtus.value(row[0]);
            const auto channel = channels.value(rtu.value(u"CHANUM"_s));
            const bool tcp = channel.value(u"CHWTYP"_s) == u"TCP";
            const QString proto = rtu.value(u"SPROTO"_s);
            const QStringList want{
                row[0],
                rtu.value(u"RTUNUM"_s),
                rtu.value(u"CHANUM"_s),
                channel.value(u"ALTCHN"_s),
                rtu.value(u"PHYADD"_s),
                proto == u"101" || proto == u"104" ? u"IEC 60870-5-"_s + proto : proto,
                channel.value(u"CHWTYP"_s),
                tcp ? QString() : channel.value(u"BAUD"_s),
                tcp ? channel.value(u"UDPIPA"_s) : QString(),
                tcp ? channel.value(u"UDPRSK"_s) : QString(),
            };
            QCOMPARE(row, want);
        }
    }

    void logicAndLinkAreTheDatabaseRtunumAndPhyadd()
    {
        const auto rtus = byKey(database(u"RANGER_SORTU.csv"_s), u"RTUNAM"_s);
        for (const QStringList& row : rtuRows()) {
            QVERIFY2(rtus.contains(row[0]), qPrintable(row[0]));
            // UTR506-1 (IEC 104) keeps its historic Link 48 (owner decision); its database address is 1.
            const QString link = row[0] == u"UTR506-1" ? u"48"_s : rtus[row[0]].value(u"PHYADD"_s);
            QCOMPARE(row[2], rtus[row[0]].value(u"RTUNUM"_s));
            QCOMPARE(row[3], link);
        }
    }

    // Document 6006-DC-7199-E: the group rows and the conductors they stand for.
    void cableGroupsExpandToTheDocumentRows()
    {
        const Rows cables = cableRows();
        QCOMPARE(cables.size(), 42);
        Rows groups;
        for (const QStringList& r : cables) {
            if (isCableGroup(r)) {
                groups.append(r);
            }
        }
        const Rows doc{{u"17-20"_s, u"51-59"_s, u"I"_s, u"Laranja"_s},   {u"21-24"_s, u"61-69"_s, u"II"_s, u"Laranja"_s},
                       {u"25-28"_s, u"71-79"_s, u"III"_s, u"Laranja"_s}, {u"29-32"_s, u"81-89"_s, u"IV"_s, u"Laranja"_s},
                       {u"33-36"_s, u"91-99"_s, u"I"_s, u"Violeta"_s},   {u"37-40"_s, u"01-09"_s, u"II"_s, u"Violeta"_s}};
        QCOMPARE(groups.size(), doc.size());
        for (qsizetype g = 0; g < groups.size(); ++g) {
            QCOMPARE(groups[g].mid(2, 4), doc[g]);
        }
        QList<uint> rosa;
        for (const QStringList& r : cables) {
            if (r[5] == u"Rosa") {
                rosa.append(r[3].toUInt());
            }
        }
        QList<uint> expected;
        for (uint n = 11; n < 50; ++n) {
            if (n % 10 != 0) {
                expected.append(n);
            }
        }
        QCOMPARE(rosa, expected);
        QHash<QString, QStringList> wires;
        for (const QStringList& g : groups) {
            const Rows rows = cableGroupRows(cables, g);
            QCOMPARE(rows.size(), 9);
            QCOMPARE(rows[0][3] + u'-' + rows[8][3], g[3]);
            for (const QStringList& r : rows) {
                wires.insert(r[3], r);
            }
        }
        QCOMPARE(wires.size(), 54);
        QCOMPARE(wires[u"95"_s], (QStringList{u"Verde"_s, u"Preto"_s, u"35"_s, u"95"_s, u"I"_s, u"Violeta"_s}));
        QCOMPARE(wires[u"09"_s], (QStringList{u"Ciano"_s, u"-"_s, u"-"_s, u"09"_s, u"II"_s, u"Violeta"_s}));
        QCOMPARE(wires[u"51"_s], (QStringList{u"Azul"_s, u"Preto"_s, u"17"_s, u"51"_s, u"I"_s, u"Laranja"_s}));
        // Same rule gives the Rosa rows the document prints one by one.
        const QStringList rosaGroup{u"-"_s, u"-"_s, u"1-4"_s, u"11-19"_s, u"I"_s, u"Rosa"_s};
        QCOMPARE(cableGroupRows(cables, rosaGroup), cables.mid(0, 9));
        QVERIFY(colorSwatch(u"Laranja"_s) && !colorSwatch(u"-"_s));
    }

    void sortPutsNumbersFirstByValueThenTextIgnoringCase()
    {
        Rows rows;
        for (const char16_t* c : {u"b", u"127,6", u"-", u"A", u"124", u"10.5", u"utr5", u"132"}) {
            rows.append(QStringList{QString::fromUtf16(c)});
        }
        const auto texts = [&rows](const std::vector<qsizetype>& order) {
            QStringList out;
            for (const qsizetype i : order) {
                out.append(rows[i][0]);
            }
            return out;
        };
        const QStringList ascending{u"10.5"_s, u"124"_s, u"127,6"_s, u"132"_s, u"-"_s, u"A"_s, u"b"_s, u"utr5"_s};
        QCOMPARE(texts(sorted(rows, Sort{0, false})), ascending);
        QStringList descending = ascending;
        std::ranges::reverse(descending);
        QCOMPARE(texts(sorted(rows, Sort{0, true})), descending);
        QCOMPARE(sorted(rows, std::nullopt), (std::vector<qsizetype>{0, 1, 2, 3, 4, 5, 6, 7}));
        // Stable both ways: "1,0" = "1" and "x" = "X" keep their data order.
        const Rows ties{{u"x"_s}, {u"1,0"_s}, {u"X"_s}, {u"1"_s}};
        QCOMPARE(sorted(ties, Sort{0, false}), (std::vector<qsizetype>{1, 3, 0, 2}));
        QCOMPARE(sorted(ties, Sort{0, true}), (std::vector<qsizetype>{0, 2, 1, 3}));
        // Cota [m] of the UTR table: by value (127,6 between 124 and 132), then "-".
        const Rows rtu = rtuRows();
        QList<double> values;
        qsizetype dashes = 0;
        for (const qsizetype i : sorted(rtu, Sort{6, false})) {
            if (rtu[i][6] == u"-") {
                ++dashes;
            } else {
                QCOMPARE(dashes, 0);
                values.append(QString(rtu[i][6]).replace(u',', u'.').toDouble());
            }
        }
        QVERIFY(std::ranges::is_sorted(values) && values.contains(127.6));
    }

    void openCableGroupsStayTogetherWhenSorted()
    {
        const Rows cables = cableRows();
        const std::pair<const char16_t*, int> groups[] = {{u"51-59", 51}, {u"91-99", 91}, {u"01-09", 1}};
        std::set<qsizetype> open;
        for (qsizetype i = 0; i < cables.size(); ++i) {
            for (const auto& [wires, first] : groups) {
                if (cables[i][3] == QStringView(wires)) {
                    open.insert(i);
                }
            }
        }
        for (const qsizetype col : {0, 2, 3, 5}) {
            for (const bool descending : {false, true}) {
                const auto shown = cableShown(cables, Sort{col, descending}, open);
                QCOMPARE(shown.size(), std::size_t(42 + 27));
                QStringList wires;
                for (const ShownCable& s : shown) {
                    wires.append(s.row[3]);
                }
                for (const auto& [group, first] : groups) {
                    const qsizetype start = wires.indexOf(QString::fromUtf16(group));
                    for (int k = 0; k < 9; ++k) {
                        QCOMPARE(wires[start + 1 + k], u"%1"_s.arg(first + k, 2, 10, QLatin1Char('0')));
                    }
                }
                // Group rows sort by their own values among the other rows (conductors aside).
                QStringList tops;
                for (const ShownCable& s : shown) {
                    if (s.group || !isCableGroup(s.row)) {
                        tops.append(s.row[col]);
                    }
                }
                QVERIFY(std::ranges::is_sorted(tops, [descending](const QString& a, const QString& b) {
                    const auto o = compareCells(a, b);
                    return descending ? o > 0 : o < 0;
                }));
            }
        }
    }

    void csvParserHandlesBomQuotesSpacesAndBlankLines()
    {
        const QString text = u"﻿a,b,c\nUTR9, X1 ,\"127,6\"\n\n\"say \"\"hi\"\"\",2,3\r\n"_s;
        QCOMPARE(parseCsv(text), (Rows{{u"UTR9"_s, u"X1"_s, u"127,6"_s}, {u"say \"hi\""_s, u"2"_s, u"3"_s}}));
    }
};

QTEST_GUILESS_MAIN(DataTests)
#include "data_tests.moc"
