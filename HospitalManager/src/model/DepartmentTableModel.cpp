#include "model/DepartmentTableModel.h"

#include "db/DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

DepartmentTableModel::DepartmentTableModel(QObject* parent)
        : QAbstractTableModel(parent)
{
}

int DepartmentTableModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : m_records.size();
}

int DepartmentTableModel::columnCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant DepartmentTableModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || !contains(index.row()))
        return QVariant();

    const DepartmentRecord& record = m_records.at(index.row());
    if (role == RecordIdRole)
        return record.id;

    if (role == Qt::TextAlignmentRole)
        return QVariant(index.column() == NameColumn ? (Qt::AlignLeft | Qt::AlignVCenter)
                                                     : Qt::AlignCenter);
    if (role == Qt::ToolTipRole)
        return QStringLiteral("科室ID：%1").arg(record.id);

    if (role != Qt::DisplayRole && role != Qt::EditRole)
        return QVariant();

    switch (index.column()) {
    case IdColumn:
        return record.id;
    case NameColumn:
        return record.name;
    default:
        break;
    }
    return QVariant();
}

QVariant DepartmentTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole)
        return QVariant();
    if (orientation == Qt::Vertical)
        return section + 1;
    return section == IdColumn ? QStringLiteral("ID") : QStringLiteral("科室名称");
}

Qt::ItemFlags DepartmentTableModel::flags(const QModelIndex& index) const
{
    Qt::ItemFlags base = QAbstractTableModel::flags(index);
    if (!index.isValid())
        return base;
    base |= Qt::ItemIsSelectable | Qt::ItemIsEnabled;
    if (index.column() == NameColumn)
        base |= Qt::ItemIsEditable;
    return base;
}

bool DepartmentTableModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (!index.isValid() || role != Qt::EditRole || index.column() != NameColumn || !contains(index.row()))
        return false;

    DepartmentRecord record = m_records.at(index.row());
    record.name = value.toString().trimmed();
    QString error;
    return updateDepartment(record.id, record, &error);
}

void DepartmentTableModel::setKeyword(const QString& keyword)
{
    m_keyword = keyword.trimmed();
}

bool DepartmentTableModel::reload()
{
    m_lastError.clear();

    QString sql = QStringLiteral("SELECT ID, NAME FROM Department");
    if (!m_keyword.isEmpty())
        sql += QStringLiteral(" WHERE NAME LIKE ?");
    sql += QStringLiteral(" ORDER BY NAME ASC");

    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.prepare(sql)) {
        m_lastError = query.lastError().text().trimmed();
        emit modelError(m_lastError);
        return false;
    }
    if (!m_keyword.isEmpty())
        query.addBindValue(QLatin1Char('%') + m_keyword + QLatin1Char('%'));
    if (!query.exec()) {
        m_lastError = QStringLiteral("查询科室失败：%1").arg(query.lastError().text().trimmed());
        emit modelError(m_lastError);
        return false;
    }

    QVector<DepartmentRecord> rows;
    while (query.next()) {
        DepartmentRecord record;
        record.id = query.value(0).toString();
        record.name = query.value(1).toString();
        rows.append(record);
    }

    beginResetModel();
    m_records = rows;
    endResetModel();
    return true;
}

bool DepartmentTableModel::contains(int row) const
{
    return row >= 0 && row < m_records.size();
}

const DepartmentRecord& DepartmentTableModel::recordAt(int row) const
{
    static const DepartmentRecord empty;
    return contains(row) ? m_records.at(row) : empty;
}

int DepartmentTableModel::rowOfId(const QString& id) const
{
    for (int row = 0; row < m_records.size(); ++row) {
        if (m_records.at(row).id == id)
            return row;
    }
    return -1;
}

int DepartmentTableModel::totalCount() const
{
    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM Department")) || !query.next())
        return -1;
    return query.value(0).toInt();
}

int DepartmentTableModel::doctorCount(const QString& departmentId) const
{
    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("SELECT COUNT(*) FROM Doctor WHERE DEPARTMENT_ID = ?"));
    query.addBindValue(departmentId);
    if (!query.exec() || !query.next())
        return -1;
    return query.value(0).toInt();
}

bool DepartmentTableModel::addDepartment(const DepartmentRecord& record, QString* error)
{
    m_lastError.clear();
    if (error != nullptr)
        error->clear();

    DepartmentRecord row = record;
    if (row.id.trimmed().isEmpty())
        row.id = DatabaseManager::newId();
    row.name = row.name.trimmed();

    if (row.name.isEmpty()) {
        m_lastError = QStringLiteral("科室名称不能为空");
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    QSqlQuery duplicate(DatabaseManager::instance().db());
    duplicate.prepare(QStringLiteral("SELECT COUNT(*) FROM Department WHERE NAME = ?"));
    duplicate.addBindValue(row.name);
    if (duplicate.exec() && duplicate.next() && duplicate.value(0).toInt() > 0) {
        m_lastError = QStringLiteral("科室“%1”已存在").arg(row.name);
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("INSERT INTO Department (ID, NAME) VALUES (?, ?)"));
    query.bindValue(0, row.id);
    query.bindValue(1, row.name);
    if (!query.exec()) {
        m_lastError = QStringLiteral("新增科室失败：%1").arg(query.lastError().text().trimmed());
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    reload();
    return true;
}

bool DepartmentTableModel::updateDepartment(const QString& id, const DepartmentRecord& record,
                                            QString* error)
{
    m_lastError.clear();
    if (error != nullptr)
        error->clear();

    DepartmentRecord row = record;
    row.id = id;
    row.name = row.name.trimmed();
    if (row.name.isEmpty()) {
        m_lastError = QStringLiteral("科室名称不能为空");
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    QSqlQuery duplicate(DatabaseManager::instance().db());
    duplicate.prepare(QStringLiteral("SELECT COUNT(*) FROM Department WHERE NAME = ? AND ID <> ?"));
    duplicate.addBindValue(row.name);
    duplicate.addBindValue(id);
    if (duplicate.exec() && duplicate.next() && duplicate.value(0).toInt() > 0) {
        m_lastError = QStringLiteral("科室“%1”已存在").arg(row.name);
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("UPDATE Department SET NAME = ? WHERE ID = ?"));
    query.bindValue(0, row.name);
    query.bindValue(1, id);
    if (!query.exec()) {
        m_lastError = QStringLiteral("修改科室失败：%1").arg(query.lastError().text().trimmed());
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    const int at = rowOfId(id);
    if (at >= 0) {
        m_records[at] = row;
        emit dataChanged(index(at, 0), index(at, ColumnCount - 1));
    }
    return true;
}

bool DepartmentTableModel::removeDepartment(const QString& id, QString* error)
{
    m_lastError.clear();
    if (error != nullptr)
        error->clear();

    const int doctors = doctorCount(id);
    if (doctors > 0) {
        m_lastError = QStringLiteral("该科室下还有 %1 名医生，请先调整医生所属科室再删除").arg(doctors);
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("DELETE FROM Department WHERE ID = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        m_lastError = QStringLiteral("删除科室失败：%1").arg(query.lastError().text().trimmed());
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }
    if (query.numRowsAffected() == 0) {
        m_lastError = QStringLiteral("记录已不存在，可能已被删除");
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    const int row = rowOfId(id);
    if (row >= 0) {
        beginRemoveRows(QModelIndex(), row, row);
        m_records.remove(row);
        endRemoveRows();
    }
    return true;
}
