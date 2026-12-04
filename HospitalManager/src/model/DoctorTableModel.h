#pragma once

#include <QAbstractTableModel>
#include <QVector>

/** Doctor 表的一行记录。 */
struct DoctorRecord
{
    QString id;
    QString employeeNo;
    QString name;
    QString departmentId;
    QString departmentName;  // 通过 JOIN 得到，仅用于显示

    bool isValid() const { return !id.isEmpty(); }
};

/**
 * 医生列表 Model。通过 LEFT JOIN Department 取得科室名称，
 * 既保留了外键（修改时需要 departmentId），又能直接显示中文科室名。
 */
class DoctorTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column { IdColumn = 0, EmployeeNoColumn, NameColumn, DepartmentColumn, ColumnCount };
    enum Role {
        DepartmentIdRole = Qt::UserRole + 1,
        EmployeeNoRole,
        NameRole,
        RecordIdRole
    };

    explicit DoctorTableModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;

    void setKeyword(const QString& keyword);
    QString keyword() const { return m_keyword; }
    bool reload();

    const DoctorRecord& recordAt(int row) const;
    int rowOfId(const QString& id) const;
    bool contains(int row) const;
    int totalCount() const;

    bool addDoctor(const DoctorRecord& record, QString* error);
    bool updateDoctor(const QString& id, const DoctorRecord& record, QString* error);
    bool removeDoctor(const QString& id, QString* error);

    static bool validate(const DoctorRecord& record, QString* error);

    QString lastError() const { return m_lastError; }

signals:
    void modelError(const QString& message);

private:
    QString m_keyword;
    QVector<DoctorRecord> m_records;
    mutable QString m_lastError;
};
