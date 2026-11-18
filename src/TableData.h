#pragma once

#include <QString>
#include <QVariantList>

class TableData final {
public:
    [[nodiscard]] static QVariantList rtuRows();
    [[nodiscard]] static QVariantList cableRows();
    [[nodiscard]] static QVariantList channelRows();
    [[nodiscard]] static QVariantList rtuRowsFromCsv(const QString& filePath, QString* error = nullptr);
    [[nodiscard]] static QVariantList cableRowsFromCsv(const QString& filePath, QString* error = nullptr);
    [[nodiscard]] static QVariantList channelRowsFromCsv(const QString& filePath, QString* error = nullptr);
    // Inserts the "children" of each group row whose "text" is true in openGroups right below that row.
    [[nodiscard]] static QVariantList expandedRows(const QVariantList& rows, const QVariantMap& openGroups);
    // Text as the search compares it: lower case and without accents ("Forca" finds "Força").
    [[nodiscard]] static QString searchKey(const QString& text);
    // Rows with the search text in any column, ignoring case and accents. A group row also stays when one of its
    // "children" has the text. An empty search keeps every row.
    [[nodiscard]] static QVariantList filteredRows(const QVariantList& rows, const QString& search);
    // Clipboard text of the rows: one line per row, the cells of "keys" joined by TAB (pastes into
    // spreadsheet columns). "headers", when not empty, is the first line. TAB and line breaks inside a
    // value become one space.
    [[nodiscard]] static QString rowsText(
        const QVariantList& rows, const QStringList& keys, const QStringList& headers = {});

    // REGRA_VISUAL: kind of a cell; a column takes the highest kind of its cells ("", "-" and "--" do not count).
    enum CellKind { EmptyCell, NumberCell, CodeCell, TextCell };
    [[nodiscard]] static CellKind cellKind(const QString& text);
    // Qt::Alignment of each column of "keys" (group "children" included): numbers right, ranges and short codes
    // (0-2047, 0x4ccc, IP) centered, text left.
    [[nodiscard]] static QVariantList columnAlignments(const QVariantList& rows, const QStringList& keys);
};
