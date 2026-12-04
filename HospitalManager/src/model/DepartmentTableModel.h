#pragma once

#include <QAbstractTableModel>
#include <QVector>

/** Department 表的一行记录。 */
struct DepartmentRecord
{
    QString id;
    QString name;

    bool isValid() const { return !id.isEmpty(); }
};

/**
 * 科室列表 Model。
 *
 * 额外提供 doctorCount()，删除科室前先统计该科室下的医生数量：
 * 数据库虽然可以用外键 RESTRICT 挡住删除，但给用户一句中文提示体验更好。
 */
class DepartmentTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column { IdColumn = 0, NameColumn, ColumnCount };
    enum Role { RecordIdRole = Qt::UserRole + 1 };

    explicit DepartmentTableModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;

    bool reload();
    void setKeyword(const QString& keyword);
    const DepartmentRecord& recordAt(int row) const;
    bool contains(int row) const;
    int rowOfId(const QString& id) const;
    int totalCount() const;
    /** 该科室下的医生数量；查询失败返回 -1。 */
    int doctorCount(const QString& departmentId) const;

    bool addDepartment(const DepartmentRecord& record, QString* error);
    bool updateDepartment(const QString& id, const DepartmentRecord& record, QString* error);
    bool removeDepartment(const QString& id, QString* error);

    QString lastError() const { return m_lastError; }

signals:
    void modelError(const QString& message);

private:
    QString m_keyword;
    QVector<DepartmentRecord> m_records;
    mutable QString m_lastError;
};
