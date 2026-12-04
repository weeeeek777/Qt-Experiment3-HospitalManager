#include "model/PatientTableModel.h"

#include "db/DatabaseManager.h"

#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
const char* kSelectClause =
        "SELECT ID, NAME, ID_CARD, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, CREATEDTIMESTAMP FROM Patient";
}

PatientTableModel::PatientTableModel(QObject* parent)
        : QAbstractTableModel(parent)
{
}

int PatientTableModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : m_records.size();
}

int PatientTableModel::columnCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QString PatientTableModel::sexText(int sex)
{
    switch (sex) {
    case Male:
        return QStringLiteral("男");
    case Female:
        return QStringLiteral("女");
    default:
        return QStringLiteral("未知");
    }
}

int PatientTableModel::calculateAge(const QDate& dob)
{
    if (!dob.isValid())
        return 0;
    const QDate today = QDate::currentDate();
    int age = today.year() - dob.year();
    if (today.month() < dob.month() || (today.month() == dob.month() && today.day() < dob.day()))
        --age;
    return qBound(0, age, 150);
}

bool PatientTableModel::validate(const PatientRecord& record, QString* error)
{
    auto fail = [error](const QString& message) -> bool {
        if (error != nullptr)
            *error = message;
        return false;
    };

    if (record.name.trimmed().isEmpty())
        return fail(QStringLiteral("姓名不能为空"));
    if (record.name.trimmed().size() > 30)
        return fail(QStringLiteral("姓名过长（最多 30 个字符）"));

    if (record.idCard.trimmed().isEmpty())
        return fail(QStringLiteral("身份证号不能为空"));
    static const QRegularExpression idCardRe(QStringLiteral("^(\\d{17}[\\dXx]|\\d{15})$"));
    if (!idCardRe.match(record.idCard.trimmed()).hasMatch())
        return fail(QStringLiteral("身份证号格式不正确（应为 18 位，末位可为 X）"));

    if (record.sex != Male && record.sex != Female)
        return fail(QStringLiteral("性别只能是“男”或“女”"));

    if (!record.dob.isValid())
        return fail(QStringLiteral("出生日期无效"));
    if (record.dob > QDate::currentDate())
        return fail(QStringLiteral("出生日期不能晚于今天"));

    if (record.height < 0.0 || record.height > 300.0)
        return fail(QStringLiteral("身高应在 0 ~ 300 cm 之间"));
    if (record.weight < 0.0 || record.weight > 500.0)
        return fail(QStringLiteral("体重应在 0 ~ 500 kg 之间"));

    if (record.mobile.trimmed().isEmpty())
        return fail(QStringLiteral("手机号不能为空"));
    static const QRegularExpression mobileRe(QStringLiteral("^1[3-9]\\d{9}$"));
    if (!mobileRe.match(record.mobile.trimmed()).hasMatch())
        return fail(QStringLiteral("手机号格式不正确（应为 1 开头的 11 位数字）"));

    return true;
}

QVariant PatientTableModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_records.size())
        return QVariant();

    const PatientRecord& record = m_records.at(index.row());

    if (role == RecordIdRole)
        return record.id;

    if (role == Qt::TextAlignmentRole) {
        switch (index.column()) {
        case NameColumn:
            return QVariant(Qt::AlignLeft | Qt::AlignVCenter);
        case CreatedColumn:
            return QVariant(Qt::AlignLeft | Qt::AlignVCenter);
        default:
            return QVariant(Qt::AlignCenter);
        }
    }

    if (role == Qt::ToolTipRole) {
        return QStringLiteral("身份证：%1\n手机号：%2")
                .arg(record.idCard, record.mobile);
    }

    if (role != Qt::DisplayRole && role != Qt::EditRole && role != RawValueRole)
        return QVariant();

    const bool editLike = (role == Qt::EditRole || role == RawValueRole);

    switch (index.column()) {
    case IdColumn:
        return record.id;
    case NameColumn:
        return record.name;
    case IdCardColumn:
        return record.idCard;
    case SexColumn:
        return editLike ? QVariant(record.sex) : QVariant(sexText(record.sex));
    case DobColumn:
        if (editLike)
            return record.dob;
        return record.dob.isValid() ? record.dob.toString(QStringLiteral("yyyy-MM-dd"))
                                    : QStringLiteral("—");
    case AgeColumn:
        return record.age;
    case HeightColumn:
        return editLike ? QVariant(record.height)
                        : QVariant(QString::number(record.height, 'f', 1));
    case WeightColumn:
        return editLike ? QVariant(record.weight)
                        : QVariant(QString::number(record.weight, 'f', 1));
    case MobileColumn:
        return record.mobile;
    case CreatedColumn:
        return record.created.isValid()
                ? record.created.toString(QStringLiteral("yyyy-MM-dd HH:mm"))
                : QStringLiteral("—");
    default:
        break;
    }
    return QVariant();
}

QVariant PatientTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole)
        return QVariant();
    if (orientation == Qt::Vertical)
        return section + 1;

    switch (section) {
    case IdColumn:
        return QStringLiteral("ID");
    case NameColumn:
        return QStringLiteral("姓名");
    case IdCardColumn:
        return QStringLiteral("身份证");
    case SexColumn:
        return QStringLiteral("性别");
    case DobColumn:
        return QStringLiteral("出生日期");
    case AgeColumn:
        return QStringLiteral("年龄");
    case HeightColumn:
        return QStringLiteral("身高(cm)");
    case WeightColumn:
        return QStringLiteral("体重(kg)");
    case MobileColumn:
        return QStringLiteral("手机号");
    case CreatedColumn:
        return QStringLiteral("创建时间");
    default:
        break;
    }
    return QVariant();
}

Qt::ItemFlags PatientTableModel::flags(const QModelIndex& index) const
{
    Qt::ItemFlags base = QAbstractTableModel::flags(index);
    if (!index.isValid())
        return base;

    base |= Qt::ItemIsSelectable | Qt::ItemIsEnabled;
    switch (index.column()) {
    case NameColumn:
    case IdCardColumn:
    case SexColumn:
    case DobColumn:
    case HeightColumn:
    case WeightColumn:
    case MobileColumn:
        base |= Qt::ItemIsEditable;
        break;
    default:
        break;  // ID / 年龄 / 创建时间 不允许直接编辑
    }
    return base;
}

bool PatientTableModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (!index.isValid() || role != Qt::EditRole || !contains(index.row()))
        return false;

    PatientRecord record = m_records.at(index.row());
    switch (index.column()) {
    case NameColumn:
        record.name = value.toString().trimmed();
        break;
    case IdCardColumn:
        record.idCard = value.toString().trimmed();
        break;
    case SexColumn: {
        const int sex = value.toInt();
        if (sex != Male && sex != Female)
            return false;
        record.sex = sex;
        break;
    }
    case DobColumn: {
        const QDate dob = value.toDate();
        if (!dob.isValid())
            return false;
        record.dob = dob;
        record.age = calculateAge(dob);
        break;
    }
    case HeightColumn:
        record.height = value.toDouble();
        break;
    case WeightColumn:
        record.weight = value.toDouble();
        break;
    case MobileColumn:
        record.mobile = value.toString().trimmed();
        break;
    default:
        return false;
    }

    QString error;
    if (!updatePatient(record.id, record, &error))
        return false;
    return true;
}

void PatientTableModel::setKeyword(const QString& keyword)
{
    m_keyword = keyword.trimmed();
}

bool PatientTableModel::reload()
{
    m_lastError.clear();

    QString sql = QString::fromLatin1(kSelectClause);
    if (!m_keyword.isEmpty())
        sql += QStringLiteral(" WHERE NAME LIKE ? OR ID_CARD LIKE ? OR MOBILEPHONE LIKE ?");
    sql += QStringLiteral(" ORDER BY CREATEDTIMESTAMP DESC, NAME ASC");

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
        m_lastError = QStringLiteral("查询失败：%1").arg(query.lastError().text().trimmed());
        emit modelError(m_lastError);
        return false;
    }

    QVector<PatientRecord> rows;
    rows.reserve(64);
    while (query.next()) {
        PatientRecord record;
        record.id = query.value(0).toString();
        record.name = query.value(1).toString();
        record.idCard = query.value(2).toString();
        record.sex = query.value(3).toInt();
        record.dob = QDate::fromString(query.value(4).toString(), Qt::ISODate);
        record.height = query.value(5).toDouble();
        record.weight = query.value(6).toDouble();
        record.mobile = query.value(7).toString();
        record.age = query.value(8).toInt();
        record.created = QDateTime::fromString(query.value(9).toString(),
                                               QStringLiteral("yyyy-MM-dd HH:mm:ss"));
        rows.append(record);
    }

    beginResetModel();
    m_records = rows;
    endResetModel();
    return true;
}

bool PatientTableModel::contains(int row) const
{
    return row >= 0 && row < m_records.size();
}

const PatientRecord& PatientTableModel::recordAt(int row) const
{
    static const PatientRecord empty;
    return contains(row) ? m_records.at(row) : empty;
}

int PatientTableModel::rowOfId(const QString& id) const
{
    for (int row = 0; row < m_records.size(); ++row) {
        if (m_records.at(row).id == id)
            return row;
    }
    return -1;
}

int PatientTableModel::totalCount() const
{
    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM Patient")) || !query.next())
        return -1;
    return query.value(0).toInt();
}

bool PatientTableModel::addPatient(const PatientRecord& record, QString* error)
{
    m_lastError.clear();
    if (error != nullptr)
        error->clear();

    PatientRecord row = record;
    if (row.id.trimmed().isEmpty())
        row.id = DatabaseManager::newId();
    row.name = row.name.trimmed();
    row.idCard = row.idCard.trimmed().toUpper();
    row.mobile = row.mobile.trimmed();
    row.age = calculateAge(row.dob);
    if (!row.created.isValid())
        row.created = QDateTime::currentDateTime();

    QString why;
    if (!validate(row, &why)) {
        m_lastError = why;
        if (error != nullptr)
            *error = why;
        return false;
    }

    // 先做一次友好查重，避免用户只看到 SQLite 的 UNIQUE constraint 报错
    QSqlQuery duplicate(DatabaseManager::instance().db());
    duplicate.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID_CARD = ?"));
    duplicate.addBindValue(row.idCard);
    if (duplicate.exec() && duplicate.next() && duplicate.value(0).toInt() > 0) {
        m_lastError = QStringLiteral("身份证号 %1 已存在，不能重复登记").arg(row.idCard);
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    // 记录 ID 同样要查重（ID 是主键，自带 UNIQUE，但提前检查可以给出中文提示）
    QSqlQuery duplicateId(DatabaseManager::instance().db());
    duplicateId.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID = ?"));
    duplicateId.addBindValue(row.id);
    if (duplicateId.exec() && duplicateId.next() && duplicateId.value(0).toInt() > 0) {
        m_lastError = QStringLiteral("记录 ID %1 已存在，请换一个").arg(row.id);
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral(
            "INSERT INTO Patient (ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, "
            "CREATEDTIMESTAMP) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    query.bindValue(0, row.id);
    query.bindValue(1, row.idCard);
    query.bindValue(2, row.name);
    query.bindValue(3, row.sex);
    query.bindValue(4, row.dob.toString(Qt::ISODate));
    query.bindValue(5, row.height);
    query.bindValue(6, row.weight);
    query.bindValue(7, row.mobile);
    query.bindValue(8, row.age);
    query.bindValue(9, row.created.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));

    if (!query.exec()) {
        m_lastError = QStringLiteral("新增患者失败：%1").arg(query.lastError().text().trimmed());
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    reload();
    return true;
}

bool PatientTableModel::updatePatient(const QString& id, const PatientRecord& record, QString* error)
{
    m_lastError.clear();
    if (error != nullptr)
        error->clear();

    if (id.trimmed().isEmpty()) {
        m_lastError = QStringLiteral("缺少主键，无法更新记录");
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    PatientRecord row = record;
    row.id = id;
    row.name = row.name.trimmed();
    row.idCard = row.idCard.trimmed().toUpper();
    row.mobile = row.mobile.trimmed();
    row.age = calculateAge(row.dob);

    QString why;
    if (!validate(row, &why)) {
        m_lastError = why;
        if (error != nullptr)
            *error = why;
        return false;
    }

    // 先确认这条记录还在，再检查身份证是否与别人冲突，
    // 这样“记录已被别人删掉”和“身份证被占用”能给出不同提示
    QSqlQuery exists(DatabaseManager::instance().db());
    exists.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID = ?"));
    exists.addBindValue(id);
    if (exists.exec() && exists.next() && exists.value(0).toInt() == 0) {
        m_lastError = QStringLiteral("记录已不存在（可能已被删除），请刷新后重试");
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    QSqlQuery duplicate(DatabaseManager::instance().db());
    duplicate.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID_CARD = ? AND ID <> ?"));
    duplicate.addBindValue(row.idCard);
    duplicate.addBindValue(id);
    if (duplicate.exec() && duplicate.next() && duplicate.value(0).toInt() > 0) {
        m_lastError = QStringLiteral("身份证号 %1 已被其他患者使用").arg(row.idCard);
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("UPDATE Patient SET ID_CARD = ?, NAME = ?, SEX = ?, DOB = ?, "
                                 "HEIGHT = ?, WEIGHT = ?, MOBILEPHONE = ?, AGE = ? WHERE ID = ?"));
    query.bindValue(0, row.idCard);
    query.bindValue(1, row.name);
    query.bindValue(2, row.sex);
    query.bindValue(3, row.dob.toString(Qt::ISODate));
    query.bindValue(4, row.height);
    query.bindValue(5, row.weight);
    query.bindValue(6, row.mobile);
    query.bindValue(7, row.age);
    query.bindValue(8, id);

    if (!query.exec()) {
        m_lastError = QStringLiteral("修改患者失败：%1").arg(query.lastError().text().trimmed());
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }
    if (query.numRowsAffected() == 0) {
        m_lastError = QStringLiteral("记录已不存在（可能已被删除），请刷新后重试");
        if (error != nullptr)
            *error = m_lastError;
        return false;
    }

    // 同步内存快照：行仍在结果集里就地刷新，避免整表 reset 导致选中状态丢失
    const int row2 = rowOfId(id);
    if (row2 >= 0) {
        row.created = m_records.at(row2).created;
        m_records[row2] = row;
        emit dataChanged(index(row2, 0), index(row2, ColumnCount - 1));
    } else {
        reload();
    }
    return true;
}

bool PatientTableModel::removePatient(const QString& id, QString* error)
{
    m_lastError.clear();
    if (error != nullptr)
        error->clear();

    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("DELETE FROM Patient WHERE ID = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        m_lastError = QStringLiteral("删除患者失败：%1").arg(query.lastError().text().trimmed());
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
