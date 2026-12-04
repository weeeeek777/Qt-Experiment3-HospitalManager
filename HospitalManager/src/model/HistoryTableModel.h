#pragma once

#include <QAbstractTableModel>
#include <QDateTime>
#include <QVector>

/** History 表的一行记录（操作日志）。 */
struct HistoryRecord
{
    QString id;
    QString userId;
    QString userName;
    QString event;
    QDateTime timestamp;
};

/**
 * 操作日志 Model（只读）。
 *
 * 关联 User 表取出操作人姓名；默认只显示最近 200 条，避免日志表变大后
 * 一次把整表读进内存。该 Model 不含任何写接口，视图层自然不会给出编辑入口。
 */
class HistoryTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column { TimeColumn = 0, UserColumn, EventColumn, ColumnCount };

    explicit HistoryTableModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;

    bool reload();
    void setKeyword(const QString& keyword);
    const HistoryRecord& recordAt(int row) const;
    bool contains(int row) const;
    int totalCount() const;

    /** 最多返回的记录条数，默认 200。 */
    void setLimit(int limit) { m_limit = qMax(1, limit); }
    int limit() const { return m_limit; }

    QString lastError() const { return m_lastError; }

signals:
    void modelError(const QString& message);

private:
    QString m_keyword;
    int m_limit = 200;
    QVector<HistoryRecord> m_records;
    mutable QString m_lastError;
};
