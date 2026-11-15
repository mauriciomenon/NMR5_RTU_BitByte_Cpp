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
};
