#pragma once
#include <QAbstractTableModel>
#include <QStringList>
#include <QVector>
namespace are {
class TableModel final : public QAbstractTableModel {
  public:
    explicit TableModel(QObject *parent = nullptr) : QAbstractTableModel(parent) {}
    int rowCount(const QModelIndex &parent = {}) const override {
        return parent.isValid() ? 0 : rows.size();
    }
    int columnCount(const QModelIndex &parent = {}) const override {
        return parent.isValid() ? 0 : headers.size();
    }
    QVariant data(const QModelIndex &i, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
    void replace(QStringList columns, QVector<QStringList> values);
    QString value(int row, int column = 0) const;

  private:
    QStringList headers;
    QVector<QStringList> rows;
};
} // namespace are
