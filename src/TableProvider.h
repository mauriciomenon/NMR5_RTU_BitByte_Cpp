#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

class TableProvider final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList rtuRows READ rtuRows NOTIFY rowsChanged)
    Q_PROPERTY(QVariantList cableRows READ cableRows NOTIFY rowsChanged)
    Q_PROPERTY(QVariantList channelRows READ channelRows NOTIFY rowsChanged)
    Q_PROPERTY(QVariantList filteredRtuRows READ filteredRtuRows NOTIFY rowsChanged)
    Q_PROPERTY(QVariantList filteredCableRows READ filteredCableRows NOTIFY rowsChanged)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)

public:
    explicit TableProvider(QObject* parent = nullptr);

    [[nodiscard]] QVariantList rtuRows() const;
    [[nodiscard]] QVariantList cableRows() const;
    [[nodiscard]] QVariantList channelRows() const;
    [[nodiscard]] QVariantList filteredRtuRows() const;
    [[nodiscard]] QVariantList filteredCableRows() const;
    [[nodiscard]] QString searchText() const;
    void setSearchText(const QString& value);
    Q_INVOKABLE void clearSearch();
    Q_INVOKABLE void copyText(const QString& value) const;
    Q_INVOKABLE QVariantList expandedRows(const QVariantList& rows, const QVariantMap& openGroups) const;
    Q_INVOKABLE QVariantList filteredRows(const QVariantList& rows, const QString& search) const;
    Q_INVOKABLE QString rowsText(const QVariantList& rows, const QStringList& keys, const QStringList& headers) const;
    Q_INVOKABLE QVariantList columnAlignments(const QVariantList& rows, const QStringList& keys) const;

signals:
    void rowsChanged();
    void searchTextChanged();

private:
    QVariantList rtuRows_;
    QVariantList cableRows_;
    QVariantList channelRows_;
    QVariantList filteredRtuRows_;
    QVariantList filteredCableRows_;
    QString searchText_;

    void loadExternalRows();
    void refreshFilteredRows();
};
