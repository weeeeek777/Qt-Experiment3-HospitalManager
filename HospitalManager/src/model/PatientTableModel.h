#pragma once

#include <QAbstractTableModel>
#include <QDate>
#include <QDateTime>
#include <QVector>

/** Patient 表的一行记录（Model 层的值对象）。 */
struct PatientRecord
{
    QString id;
    QString name;
    QString idCard;
    int sex = 1;          // 1 男，2 女
    QDate dob;
    double height = 0.0;  // cm
    double weight = 0.0;  // kg
    QString mobile;
    int age = 0;          // 由出生日期推导，不手工录入
    QDateTime created;

    bool isValid() const { return !id.isEmpty(); }
};

/**
 * 患者列表 Model（MVC 的 M）。
 *
 * 用 QAbstractTableModel 而不是 QSqlTableModel，原因：
 *   - 需要在 setData() 中做字段校验（姓名/身份证/手机号/出生日期），
 *     QSqlTableModel 的校验钩子较弱且提交时机不可控；
 *   - 需要“修改后立即刷新视图、且不丢失当前选中行”，自己维护一份
 *     内存快照（m_records）最直接；
 *   - 年龄等派生列希望在 Model 内统一计算，视图不需要知道业务规则。
 */
class PatientTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column {
        IdColumn = 0,
        NameColumn,
        IdCardColumn,
        SexColumn,
        DobColumn,
        AgeColumn,
        HeightColumn,
        WeightColumn,
        MobileColumn,
        CreatedColumn,
        ColumnCount
    };

    enum Role {
        RawValueRole = Qt::UserRole + 1,  // 未格式化的原始值，供编辑对话框使用
        RecordIdRole                      // 行对应的主键
    };

    enum Sex { Male = 1, Female = 2 };

    explicit PatientTableModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;

    static QString sexText(int sex);
    static int calculateAge(const QDate& dob);
    /** 校验一条记录；不合法时写 error 并返回 false。 */
    static bool validate(const PatientRecord& record, QString* error);

    // ---- 查询 ----
    void setKeyword(const QString& keyword);
    QString keyword() const { return m_keyword; }
    bool reload();                              // 按当前关键字重新查询
    bool contains(int row) const;
    const PatientRecord& recordAt(int row) const;
    int rowOfId(const QString& id) const;
    int totalCount() const;                     // 忽略关键字的全表行数

    // ---- 增删改（直接落库，成功后同步内存快照与视图） ----
    bool addPatient(const PatientRecord& record, QString* error);
    bool updatePatient(const QString& id, const PatientRecord& record, QString* error);
    bool removePatient(const QString& id, QString* error);

    QString lastError() const { return m_lastError; }

signals:
    /** 数据库错误统一抛出，由视图层决定如何提示用户。 */
    void modelError(const QString& message);

private:
    QString m_keyword;
    QVector<PatientRecord> m_records;
    mutable QString m_lastError;
};
