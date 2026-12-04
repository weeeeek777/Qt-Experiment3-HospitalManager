#include "model/DoctorTableModel.h"

#include "db/DatabaseManager.h"

#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

DoctorTableModel::DoctorTableModel(QObject* parent)
        : QAbstractTableModel(parent)
{
}

int DoctorTableModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : m_records.size();
}

int DoctorTableModel::columnCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant DoctorTableModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || !contains(index.row()))
        return QVariant();

    const DoctorRecord& record = m_records.at(index.row());

    switch (role) {
    case RecordIdRole:
        return record.id;
    case DepartmentIdRole:
        return record.departmentId;
    case EmployeeNoRole:
        return record.employeeNo;
    case NameRole:
        return record.name;
    case Qt::TextAlignmentRole:
        return QVariant(index.column() == NameColumn ? (Qt::AlignLeft | Qt::AlignVCenter)
                                                     : Qt::AlignCenter);
    case Qt::ToolTipRole:
        return QStringLiteral("工号：%1\n科室：%2").arg(record.employeeNo, record.departmentName);
    default:
        break;
    }

    if (role != Qt::DisplayRole && role != Qt::EditRole)
        return QVariant();

    switch (index.column()) {
    case IdColumn:
        return record.id;
    case EmployeeNoColumn:
        return record.employeeNo;
    case NameColumn:
        return record.name;
    case DepartmentColumn:
        return role == Qt::EditRole ? record.departmentId : record.departmentName;
    default:
        break;
    }
    return QVariant();
}

QVariant DoctorTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole)
        return QVariant();
    if (orientation == Qt::Vertical)
        return section + 1;

    switch (section) {
    case IdColumn:
        return QStringLiteral("ID");
    case EmployeeNoColumn:
        return QStringLiteral("工号");
    case NameColumn:
        return QStringLiteral("姓名");
    case DepartmentColumn:
        return QStringLiteral("所属科室");
    default:
        break;
    }
    return QVariant();
}

Qt::ItemFlags DoctorTableModel::flags(const QModelIndex& index) const
{
    Qt::ItemFlags base = QAbstractTableModel::flags(index);
    if (!index.isValid())
        return base;
    base |= Qt::ItemIsSelectable | Qt::ItemIsEnabled;
    if (index.column() == NameColumn || index.column() == EmployeeNoColumn)
        base |= Qt::ItemIsEditable;
    return base;
}

bool DoctorTableModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (!index.isValid() || role != Qt::EditRole || !contains(index.row()))
        return false;

    DoctorRecord record = m_records.at(index.row());
    switch (index.column()) {
    case EmployeeNoColumn:
        record.employeeNo = value.toString().trimmed();
        break;
    case NameColumn:
        record.name = value.toString().trimmed();
        break;
    default:
        return false;
    }

    QString error;
    return updateDoctor(record.id, record, &error);
}

void DoctorTableModel::setKeyword(const QString& keyword)
{
    m_keyword = keyword.trimmed();
}

bool DoctorTableModel::reload()
{
    m_lastError.clear();

    QString sql = QStringLiteral(
            "SELECT d.ID, d.EMPLOYEENO, d.NAME, IFNULL(d.DEPARTMENT_ID, ''), IFNULL(p.NAME, '未分配') "
            "FROM Doctor d LEFT JOIN Department p ON p.ID = d.DEPARTMENT_ID");
    if (!m_keyword.isEmpty())
        sql += QStringLiteral(" WHERE d.NAME LIKE ? OR d.EMPLOYEENO LIKE ? OR p.NAME LIKE ?");
    sql += QStringLiteral(" ORDER BY d.EMPLOYEENO ASC");

    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.prepare(sql)) {
        m_lastError = QStringLiteral("查询语句准备失败：%1").arg(query.lastError().text().trimmed());
        emit modelError(m_lastError);
        return false;
    }
    if (!m_keyword.isEmpty()) {
        const QString like = QLatin1Char('%') + m_keyword + QLatin1Char('%');
        query.addBindValue(like);
        query.addBindValue(like);
        query.addBindValue(like);
    }
    if (!query.exec()) {
        m_lastError = QStringLiteral("查询医生失败：%1").arg(query.lastError().text().trimmed());
        emit modelError(m_lastError);
        return false;
    }

    QVector<DoctorRecord> rows;
    while (query.next()) {
        DoctorRecord record;
        record.id = query.value(0).toString();
        record.employeeNo = query.value(1).toString();
        record.name = query.value(2).toString();
        record.departmentId = query.value(3).toString();
        record.departmentName = query.value(4).toString();
        rows.append(record);
    }

    beginResetModel();
    m_records = rows;
    endResetModel();
    return true;
}

bool DoctorTableModel::contains(int row) const
{
    return row >= 0 && row < m_records.size();
}

const DoctorRecord& DoctorTableModel::recordAt(int row) const
{
    static const DoctorRecord empty;
    return contains(row) ? m_records.at(row) : empty;
}

int DoctorTableModel::rowOfId(const QString& id) const
{
    for (int row = 0; row < m_records.size(); ++row) {
        if (m_records.at(row).id == id)
            return row;
    }
    return -1;
}

int DoctorTableModel::totalCount() const
{
    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM Doctor")) || !query.next())
        return -1;
    return query.value(0).toInt();
}

bool DoctorTableModel::validate(const DoctorRecord& record, QString* error)
{
    auto fail = [error](const QString& message) -> bool {
        if (error != nullptr)
            *error = message;
        return false;
    };

    if (record.name.trimmed().isEmpty())
        return fail(QStringLiteral("医生姓名不能为空"));
    if (record.employeeNo.trimmed().isEmpty())
        return fail(QStringLiteral("工号不能为空"));
    static const QRegularExpression employeeRe(QStringLiteral("^[A-Za-z0-9-]{2,20}$"));
    if (!employeeRe.match(record.employeeNo.trimmed()).hasMatch())
        return fail(QStringLiteral("工号只能包含字母、数字、短横线，长度 2~20"));
    if (record.departmentId.trimmed().isEmpty())
        return fail(QStringLiteral("请选择所属科室"));
    return true;
}

bool DoctorTableModel::addDoctor(const DoctorRecord& record, QString* error)
{
    m_lastError.clear();
    if (error != nullptr)
        error->clear();

    DoctorRecord row = record;
    if (row.id.trimmed().isEmpty())
        row.id = DatabaseManager::newId();
    row.name = row.name.trimmed();
    row.employeeNo = row.employeeNo.trimmed().toUpper();

    QString why;
    if (!validate(row, &why)) {
        m_lastError = why;
        if (error != nullptr)
            *error = why;
        return false;
    }

    QSqlQuery duplicate(DatabaseManager::instance().db());
    duplicate.prepare(QStringLiteral("SELECT COUNT(*) FROM Doctor WHERE EMPLOYEENO = ?"));
    duplicate.addBindValue(row.employeeNo);
    if (duplicate.exec() && duplicate.next() && duplicate.value(0).toInt() > 0) {
        m_lastError = QStringLiteral("工号 %1 已存在").arg(row.employeeNo);
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("INSERT INTO Doctor (ID, EMPLOYEENO, NAME, DEPARTMENT_ID) "
                                 "VALUES (?, ?, ?, ?)"));
    query.bindValue(0, row.id);
    query.bindValue(1, row.employeeNo);
    query.bindValue(2, row.name);
    query.bindValue(3, row.departmentId);
    if (!query.exec()) {
        m_lastError = QStringLiteral("新增医生失败：%1").arg(query.lastError().text().trimmed());
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    reload();
    return true;
}

bool DoctorTableModel::updateDoctor(const QString& id, const DoctorRecord& record, QString* error)
{
    m_lastError.clear();
    if (error != nullptr)
        error->clear();

    DoctorRecord row = record;
    row.id = id;
    row.name = row.name.trimmed();
    row.employeeNo = row.employeeNo.trimmed().toUpper();

    QString why;
    if (!validate(row, &why)) {
        m_lastError = why;
        if (error != nullptr)
            *error = why;
        return false;
    }

    QSqlQuery duplicate(DatabaseManager::instance().db());
    duplicate.prepare(QStringLiteral("SELECT COUNT(*) FROM Doctor WHERE EMPLOYEENO = ? AND ID <> ?"));
    duplicate.addBindValue(row.employeeNo);
    duplicate.addBindValue(id);
    if (duplicate.exec() && duplicate.next() && duplicate.value(0).toInt() > 0) {
        m_lastError = QStringLiteral("工号 %1 已被其他医生使用").arg(row.employeeNo);
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("UPDATE Doctor SET EMPLOYEENO = ?, NAME = ?, DEPARTMENT_ID = ? "
                                 "WHERE ID = ?"));
    query.bindValue(0, row.employeeNo);
    query.bindValue(1, row.name);
    query.bindValue(2, row.departmentId);
    query.bindValue(3, id);
    if (!query.exec()) {
        m_lastError = QStringLiteral("修改医生失败：%1").arg(query.lastError().text().trimmed());
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    const int at = rowOfId(id);
    if (at >= 0) {
        emit dataChanged(index(at, 0), index(at, ColumnCount - 1));
    }
    reload();  // 科室名称可能变化，重新 JOIN 一次最稳妥
    return true;
}

bool DoctorTableModel::removeDoctor(const QString& id, QString* error)
{
    m_lastError.clear();
    if (error != nullptr)
        error->clear();

    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("DELETE FROM Doctor WHERE ID = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        m_lastError = QStringLiteral("删除医生失败：%1").arg(query.lastError().text().trimmed());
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
