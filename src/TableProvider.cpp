#include "TableProvider.h"

#include "TableData.h"

#include <QCoreApplication>
#include <QClipboard>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QTimer>

#include <functional>

namespace {

QStringList dataFileCandidates(const QString& fileName)
{
    const QDir appDir(QCoreApplication::applicationDirPath());
    const QDir currentDir(QDir::currentPath());
    // External files override the embedded copy, which stays as the fallback.
    return {
        appDir.filePath(QStringLiteral("data/%1").arg(fileName)),
        appDir.filePath(QStringLiteral("../data/%1").arg(fileName)),
        appDir.filePath(QStringLiteral("../share/nmr5-rtu/data/%1").arg(fileName)),
        currentDir.filePath(QStringLiteral("data/%1").arg(fileName)),
        QStringLiteral(":/data/%1").arg(fileName),
    };
}

QVariantList loadRows(
    const QString& fileName,
    const std::function<QVariantList(const QString&, QString*)>& loadCsv,
    const std::function<QVariantList()>& fallback)
{
    for (const QString& candidate : dataFileCandidates(fileName)) {
        if (!QFileInfo::exists(candidate)) {
            continue;
        }

        QString error;
        const QVariantList rows = loadCsv(candidate, &error);
        if (!rows.isEmpty()) {
            return rows;
        }
        qWarning() << "Invalid table data file" << candidate << error << "- using compiled fallback";
        return fallback();
    }
    return fallback();
}

} // namespace

TableProvider::TableProvider(QObject* parent)
    : QObject(parent)
    , rtuRows_(TableData::rtuRows())
    , cableRows_(TableData::cableRows())
    , channelRows_(TableData::channelRows())
{
    refreshFilteredRows();
    QTimer::singleShot(0, this, &TableProvider::loadExternalRows);
}

QVariantList TableProvider::rtuRows() const
{
    return rtuRows_;
}

QVariantList TableProvider::cableRows() const
{
    return cableRows_;
}

QVariantList TableProvider::channelRows() const
{
    return channelRows_;
}

QVariantList TableProvider::filteredRtuRows() const
{
    return filteredRtuRows_;
}

QVariantList TableProvider::filteredCableRows() const
{
    return filteredCableRows_;
}

QString TableProvider::searchText() const
{
    return searchText_;
}

void TableProvider::setSearchText(const QString& value)
{
    const QString nextSearch = value.trimmed().toLower();
    if (nextSearch == searchText_) {
        return;
    }
    searchText_ = nextSearch;
    refreshFilteredRows();
    emit searchTextChanged();
    emit rowsChanged();
}

void TableProvider::clearSearch()
{
    setSearchText(QString());
}

void TableProvider::copyText(const QString& value) const
{
    if (auto* clipboard = QGuiApplication::clipboard()) {
        clipboard->setText(value);
    }
}

void TableProvider::refreshFilteredRows()
{
    filteredRtuRows_ = TableData::filteredRows(rtuRows_, searchText_);
    filteredCableRows_ = TableData::filteredRows(cableRows_, searchText_);
}

void TableProvider::loadExternalRows()
{
    rtuRows_ = loadRows(
        QStringLiteral("rtu_rows.csv"),
        TableData::rtuRowsFromCsv,
        TableData::rtuRows);
    cableRows_ = loadRows(
        QStringLiteral("cable_rows.csv"),
        TableData::cableRowsFromCsv,
        TableData::cableRows);
    channelRows_ = loadRows(
        QStringLiteral("rtu_channel_rows.csv"),
        TableData::channelRowsFromCsv,
        TableData::channelRows);
    refreshFilteredRows();
    emit rowsChanged();
}

QVariantList TableProvider::expandedRows(const QVariantList& rows, const QVariantMap& openGroups) const
{
    return TableData::expandedRows(rows, openGroups);
}

QVariantList TableProvider::filteredRows(const QVariantList& rows, const QString& search) const
{
    return TableData::filteredRows(rows, search);
}

QString TableProvider::rowsText(const QVariantList& rows, const QStringList& keys, const QStringList& headers) const
{
    return TableData::rowsText(rows, keys, headers);
}

QVariantList TableProvider::columnAlignments(const QVariantList& rows, const QStringList& keys) const
{
    return TableData::columnAlignments(rows, keys);
}
