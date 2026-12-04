#include "model/HistoryTableModel.h"

#include "db/DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

HistoryTableModel::HistoryTableModel(QObject* parent)
        : QAbstractTableModel(parent)
{
}

int HistoryTableModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : m_records.size();
}

int HistoryTableModel::columnCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant HistoryTableModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || !contains(index.row()))
        return QVariant();

    const HistoryRecord& record = m_records.at(index.row());
    if (role == Qt::TextAlignmentRole)
        return QVariant(index.column() == EventColumn ? (Qt::AlignLeft | Qt::AlignVCenter)
                                                      : Qt::AlignCenter);
    if (role == Qt::ToolTipRole)
        return record.event;

    if (role != Qt::DisplayRole)
        return QVariant();

    switch (index.column()) {
    case TimeColumn:
        return record.timestamp.isValid()
                ? record.timestamp.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))
                : QStringLiteral("—");
    case UserColumn:
        return record.userName.isEmpty() ? QStringLiteral("（未登录）") : record.userName;
    case EventColumn:
        return record.event;
    default:
        break;
    }
    return QVariant();
}

QVariant HistoryTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole)
        return QVariant();
    if (orientation == Qt::Vertical)
        return section + 1;

    switch (section) {
    case TimeColumn:
        return QStringLiteral("时间");
    case UserColumn:
        return QStringLiteral("操作人");
    case EventColumn:
        return QStringLiteral("操作内容");
    default:
        break;
    }
    return QVariant();
}

Qt::ItemFlags HistoryTableModel::flags(const QModelIndex& index) const
{
    // 日志只读：不提供 ItemIsEditable
    return QAbstractTableModel::flags(index) | Qt::ItemIsSelectable | Qt::ItemIsEnabled;
}

bool HistoryTableModel::reload()
{
    m_lastError.clear();

    QString sql = QStringLiteral(
            "SELECT h.ID, IFNULL(h.USER_ID, ''), IFNULL(u.FULLNAME, ''), h.EVENT, h.TIMESTAMP "
            "FROM History h LEFT JOIN User u ON u.ID = h.USER_ID");
    if (!m_keyword.isEmpty())
        sql += QStringLiteral(" WHERE h.EVENT LIKE ? OR IFNULL(u.FULLNAME, '') LIKE ?");
    sql += QStringLiteral(" ORDER BY h.TIMESTAMP DESC LIMIT ?");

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
    }
    query.addBindValue(m_limit);
    if (!query.exec()) {
        m_lastError = QStringLiteral("查询操作日志失败：%1").arg(query.lastError().text().trimmed());
        emit modelError(m_lastError);
        return false;
    }

    QVector<HistoryRecord> rows;
    while (query.next()) {
        HistoryRecord record;
        record.id = query.value(0).toString();
        record.userId = query.value(1).toString();
        record.userName = query.value(2).toString();
        record.event = query.value(3).toString();
        record.timestamp = QDateTime::fromString(query.value(4).toString(),
                                                 QStringLiteral("yyyy-MM-dd HH:mm:ss"));
        rows.append(record);
    }

    beginResetModel();
    m_records = rows;
    endResetModel();
    return true;
}

void HistoryTableModel::setKeyword(const QString& keyword)
{
    m_keyword = keyword.trimmed();
}

bool HistoryTableModel::contains(int row) const
{
    return row >= 0 && row < m_records.size();
}

const HistoryRecord& HistoryTableModel::recordAt(int row) const
{
    static const HistoryRecord empty;
    return contains(row) ? m_records.at(row) : empty;
}

int HistoryTableModel::totalCount() const
{
    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM History")) || !query.next())
        return -1;
    return query.value(0).toInt();
}
