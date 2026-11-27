#include "presentation/TableModel.h"
#include <QColor>
namespace are {
QVariant TableModel::data(const QModelIndex &i, int role) const {
    if (!i.isValid() || i.row() >= rows.size() || i.column() >= rows.at(i.row()).size())
        return {};
    auto v = rows.at(i.row()).at(i.column());
    if (role == Qt::DisplayRole || role == Qt::ToolTipRole)
        return v;
    if (role == Qt::ForegroundRole && (v == "FAILED" || v.startsWith("NO_")))
        return QColor("#b42318");
    return {};
}
QVariant TableModel::headerData(int section, Qt::Orientation o, int role) const {
    if (role != Qt::DisplayRole)
        return {};
    if (o == Qt::Horizontal && section < headers.size())
        return headers.at(section);
    return section + 1;
}
void TableModel::replace(QStringList columns, QVector<QStringList> values) {
    beginResetModel();
    headers = std::move(columns);
    rows = std::move(values);
    endResetModel();
}
QString TableModel::value(int row, int column) const {
    return row >= 0 && row < rows.size() && column < rows[row].size() ? rows[row][column] : QString{};
}
} // namespace are
