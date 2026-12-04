#include "db/DatabaseManager.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QMetaType>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QUuid>

namespace {

const char* kConnectionName = "hospital_main";

int ageOf(const QDate& dob)
{
    if (!dob.isValid())
        return 0;
    const QDate today = QDate::currentDate();
    int age = today.year() - dob.year();
    if (today.month() < dob.month() || (today.month() == dob.month() && today.day() < dob.day()))
        --age;
    return qBound(0, age, 150);
}

struct SeedPatient
{
    const char* name;
    const char* idCard;
    int sex;          // 1 男 2 女
    const char* dob;  // yyyy-MM-dd
    double height;
    double weight;
    const char* mobile;
};

} // namespace

DatabaseManager& DatabaseManager::instance()
{
    static DatabaseManager manager;
    return manager;
}

QString DatabaseManager::newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces).remove(QLatin1Char('-'));
}

QString DatabaseManager::defaultDatabasePath()
{
    const QByteArray override = qgetenv("HOSPITAL_DB_PATH");
    if (!override.isEmpty())
        return QString::fromLocal8Bit(override);

    QString baseDir;
    if (QCoreApplication::instance() != nullptr)
        baseDir = QCoreApplication::applicationDirPath();
    if (baseDir.isEmpty())
        baseDir = QDir::currentPath();
    return QDir(baseDir).filePath(QStringLiteral("data/hospital.db"));
}

bool DatabaseManager::open(const QString& dbPath, QString* errorOut)
{
    close();
    m_path = dbPath;  // 先记下试图打开的路径，失败时界面/日志能显示到底试了哪个文件

    const QFileInfo info(dbPath);
    const QString dir = info.absolutePath();
    if (!QDir().mkpath(dir)) {
        m_lastError = QStringLiteral("无法创建数据库目录：%1").arg(dir);
        if (errorOut)
            *errorOut = m_lastError;
        return false;
    }

    QSqlDatabase database =
            QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QString::fromLatin1(kConnectionName));
    database.setDatabaseName(dbPath);
    if (!database.open()) {
        m_lastError = QStringLiteral("数据库打开失败：%1").arg(database.lastError().text().trimmed());
        if (errorOut)
            *errorOut = m_lastError;
        close();
        return false;
    }

    {
        QSqlQuery pragma(database);
        pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"));
    }

    if (!ensureSchema(errorOut)) {
        close();
        return false;
    }
    if (!ensureSeedData(errorOut)) {
        close();
        return false;
    }
    m_lastError.clear();
    return true;
}

bool DatabaseManager::openDefault(QString* errorOut)
{
    return open(defaultDatabasePath(), errorOut);
}

void DatabaseManager::close()
{
    const QString name = QString::fromLatin1(kConnectionName);
    if (!QSqlDatabase::contains(name))
        return;
    {
        QSqlDatabase database = QSqlDatabase::database(name, false);
        if (database.isOpen())
            database.close();
    }
    QSqlDatabase::removeDatabase(name);
}

bool DatabaseManager::isOpen() const
{
    return db().isOpen();
}

QSqlDatabase DatabaseManager::db() const
{
    return QSqlDatabase::database(QString::fromLatin1(kConnectionName), false);
}

int DatabaseManager::countRows(const QString& tableName, QString* errorOut)
{
    QSqlQuery query(db());
    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM %1").arg(tableName))) {
        m_lastError = query.lastError().text().trimmed();
        if (errorOut)
            *errorOut = m_lastError;
        return -1;
    }
    if (query.next())
        return query.value(0).toInt();
    return 0;
}

bool DatabaseManager::ensureSchema(QString* errorOut)
{
    // 表结构严格对应实验讲义给出的 ER 图：
    //   Patient(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, CREATEDTIMESTAMP)
    //   User(ID, FULLNAME, USERNAME, PASSWORD)
    //   History(ID, USER_ID, EVENT, TIMESTAMP)
    //   Doctor(ID, EMPLOYEENO, NAME, DEPARTMENT_ID)
    //   Department(ID, NAME)
    const QStringList statements = {
        QStringLiteral("PRAGMA foreign_keys = ON"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS User ("
                       "  ID TEXT(32) PRIMARY KEY NOT NULL,"
                       "  FULLNAME TEXT NOT NULL,"
                       "  USERNAME TEXT NOT NULL UNIQUE,"
                       "  PASSWORD TEXT NOT NULL)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS Patient ("
                       "  ID TEXT(32) PRIMARY KEY NOT NULL,"
                       "  ID_CARD TEXT(20) NOT NULL UNIQUE,"
                       "  NAME TEXT NOT NULL,"
                       "  SEX INTEGER NOT NULL DEFAULT 1,"
                       "  DOB TEXT,"
                       "  HEIGHT REAL DEFAULT 0,"
                       "  WEIGHT REAL DEFAULT 0,"
                       "  MOBILEPHONE TEXT,"
                       "  AGE INTEGER DEFAULT 0,"
                       "  CREATEDTIMESTAMP TEXT)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS Department ("
                       "  ID TEXT(32) PRIMARY KEY NOT NULL,"
                       "  NAME TEXT NOT NULL UNIQUE)"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS Doctor ("
                       "  ID TEXT(32) PRIMARY KEY NOT NULL,"
                       "  EMPLOYEENO TEXT(20) NOT NULL UNIQUE,"
                       "  NAME TEXT NOT NULL,"
                       "  DEPARTMENT_ID TEXT(32),"
                       "  FOREIGN KEY (DEPARTMENT_ID) REFERENCES Department(ID))"),

        QStringLiteral("CREATE TABLE IF NOT EXISTS History ("
                       "  ID TEXT(32) PRIMARY KEY NOT NULL,"
                       "  USER_ID TEXT(32),"
                       "  EVENT TEXT NOT NULL,"
                       "  TIMESTAMP TEXT NOT NULL,"
                       "  FOREIGN KEY (USER_ID) REFERENCES User(ID))"),

        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_patient_name ON Patient(NAME)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_patient_mobile ON Patient(MOBILEPHONE)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_history_time ON History(TIMESTAMP)"),
    };

    QSqlQuery query(db());
    for (const QString& sql : statements) {
        if (!query.exec(sql)) {
            m_lastError = QStringLiteral("建表失败：%1 (%2)")
                                  .arg(query.lastError().text().trimmed(), sql.left(60));
            if (errorOut)
                *errorOut = m_lastError;
            return false;
        }
    }
    return true;
}

bool DatabaseManager::ensureSeedData(QString* errorOut)
{
    QSqlDatabase database = db();
    if (!database.transaction()) {
        m_lastError = QStringLiteral("无法开启事务：%1").arg(database.lastError().text().trimmed());
        if (errorOut)
            *errorOut = m_lastError;
        return false;
    }

    auto fail = [&](const QString& what, const QSqlQuery& query) {
        m_lastError = QStringLiteral("%1：%2").arg(what, query.lastError().text().trimmed());
        database.rollback();
        if (errorOut)
            *errorOut = m_lastError;
        return false;
    };

    // ---------------- 科室 ----------------
    if (countRows(QStringLiteral("Department")) == 0) {
        const QStringList departments = {QStringLiteral("内科"), QStringLiteral("外科"),
                                         QStringLiteral("儿科"), QStringLiteral("骨科"),
                                         QStringLiteral("眼科")};
        QSqlQuery insert(database);
        insert.prepare(QStringLiteral("INSERT INTO Department (ID, NAME) VALUES (?, ?)"));
        for (const QString& name : departments) {
            insert.bindValue(0, newId());
            insert.bindValue(1, name);
            if (!insert.exec())
                return fail(QStringLiteral("写入科室演示数据失败"), insert);
            insert.finish();
        }
    }

    // ---------------- 用户 ----------------
    if (countRows(QStringLiteral("User")) == 0) {
        struct SeedUser
        {
            const char* fullName;
            const char* userName;
            const char* password;
        };
        const SeedUser users[] = {
            {"系统管理员", "admin", "123456"},
            {"罗彬", "luobin", "123456"},
        };
        QSqlQuery insert(database);
        insert.prepare(
                QStringLiteral("INSERT INTO User (ID, FULLNAME, USERNAME, PASSWORD) VALUES (?, ?, ?, ?)"));
        for (const SeedUser& user : users) {
            insert.bindValue(0, newId());
            insert.bindValue(1, QString::fromUtf8(user.fullName));
            insert.bindValue(2, QString::fromUtf8(user.userName));
            insert.bindValue(3, QString::fromUtf8(user.password));
            if (!insert.exec())
                return fail(QStringLiteral("写入用户演示数据失败"), insert);
            insert.finish();
        }
    }

    // ---------------- 医生 ----------------
    if (countRows(QStringLiteral("Doctor")) == 0) {
        const QList<QPair<QString, QString>> doctors = {
            {QStringLiteral("EMP001"), QStringLiteral("赵国强")},
            {QStringLiteral("EMP002"), QStringLiteral("钱丽")},
            {QStringLiteral("EMP003"), QStringLiteral("孙振华")},
            {QStringLiteral("EMP004"), QStringLiteral("李文静")},
            {QStringLiteral("EMP005"), QStringLiteral("周天宇")},
        };
        QSqlQuery dept(database);
        dept.exec(QStringLiteral("SELECT ID FROM Department ORDER BY NAME"));
        QStringList deptIds;
        while (dept.next())
            deptIds << dept.value(0).toString();

        QSqlQuery insert(database);
        insert.prepare(QStringLiteral("INSERT INTO Doctor (ID, EMPLOYEENO, NAME, DEPARTMENT_ID) "
                                      "VALUES (?, ?, ?, ?)"));
        for (int i = 0; i < doctors.size(); ++i) {
            insert.bindValue(0, newId());
            insert.bindValue(1, doctors.at(i).first);
            insert.bindValue(2, doctors.at(i).second);
            insert.bindValue(3, deptIds.isEmpty() ? QVariant(QMetaType(QMetaType::QString))
                                                  : QVariant(deptIds.at(i % deptIds.size())));
            if (!insert.exec())
                return fail(QStringLiteral("写入医生演示数据失败"), insert);
            insert.finish();
        }
    }

    // ---------------- 患者 ----------------
    if (countRows(QStringLiteral("Patient")) == 0) {
        const SeedPatient patients[] = {
            {"陈建国", "440301197803124519", 1, "1978-03-12", 172.0, 70.5, "13800138001"},
            {"李秀兰", "440301198205268842", 2, "1982-05-26", 160.0, 55.0, "13900139002"},
            {"王海涛", "440301199011073312", 1, "1990-11-07", 178.0, 78.2, "13700137003"},
            {"张丽娟", "440301199507214426", 2, "1995-07-21", 165.0, 52.8, "13600136004"},
            {"刘志强", "440301196512309215", 1, "1965-12-30", 170.0, 68.0, "13500135005"},
            {"赵敏", "440301200002185523", 2, "2000-02-18", 168.0, 54.6, "13400134006"},
            {"周文彬", "440301198809307731", 1, "1988-09-30", 175.0, 72.4, "13300133007"},
            {"吴淑芬", "440301195804211624", 2, "1958-04-21", 158.0, 60.2, "13200132008"},
            {"郑浩然", "440301200103065518", 1, "2001-03-06", 182.0, 80.1, "13100131009"},
            {"孙雅静", "440301199310221126", 2, "1993-10-22", 163.0, 50.5, "13000130010"},
            {"黄伟民", "440301197107145839", 1, "1971-07-14", 174.0, 75.9, "15900159011"},
            {"林小雨", "440301200408092245", 2, "2004-08-09", 161.0, 48.3, "15800158012"},
        };

        QSqlQuery insert(database);
        insert.prepare(QStringLiteral(
                "INSERT INTO Patient (ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, "
                "CREATEDTIMESTAMP) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));

        const QDateTime base = QDateTime::currentDateTime();
        int index = 0;
        for (const SeedPatient& patient : patients) {
            const QDate dob = QDate::fromString(QString::fromLatin1(patient.dob), QStringLiteral("yyyy-MM-dd"));
            insert.bindValue(0, newId());
            insert.bindValue(1, QString::fromLatin1(patient.idCard));
            insert.bindValue(2, QString::fromUtf8(patient.name));
            insert.bindValue(3, patient.sex);
            insert.bindValue(4, dob.toString(Qt::ISODate));
            insert.bindValue(5, patient.height);
            insert.bindValue(6, patient.weight);
            insert.bindValue(7, QString::fromLatin1(patient.mobile));
            insert.bindValue(8, ageOf(dob));
            insert.bindValue(9, base.addSecs(-86400 * (index++)).toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
            if (!insert.exec())
                return fail(QStringLiteral("写入患者演示数据失败"), insert);
            insert.finish();
        }
    }

    if (!database.commit()) {
        m_lastError = QStringLiteral("提交演示数据失败：%1").arg(database.lastError().text().trimmed());
        if (errorOut)
            *errorOut = m_lastError;
        return false;
    }
    return true;
}

bool DatabaseManager::logEvent(const QString& userId, const QString& event)
{
    if (!isOpen() || event.trimmed().isEmpty())
        return false;

    QSqlQuery query(db());
    query.prepare(QStringLiteral("INSERT INTO History (ID, USER_ID, EVENT, TIMESTAMP) VALUES (?, ?, ?, ?)"));
    query.addBindValue(newId());
    if (userId.isEmpty())
        query.addBindValue(QVariant(QMetaType(QMetaType::QString))); // 匿名操作 -> NULL
    else
        query.addBindValue(userId);
    query.addBindValue(event.trimmed());
    query.addBindValue(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
    if (!query.exec()) {
        qWarning() << "写入操作日志失败:" << query.lastError().text();
        return false;
    }
    return true;
}

DatabaseManager::AuthResult DatabaseManager::authenticate(const QString& username, const QString& password,
                                                          QString* userIdOut, QString* fullNameOut,
                                                          QString* errorOut)
{
    if (!instance().isOpen()) {
        if (errorOut != nullptr)
            *errorOut = QStringLiteral("数据库未连接");
        return AuthResult::DatabaseError;
    }

    QSqlQuery query(instance().db());
    query.prepare(QStringLiteral("SELECT ID, FULLNAME, PASSWORD FROM User WHERE USERNAME = ?"));
    query.addBindValue(username);
    if (!query.exec()) {
        if (errorOut != nullptr)
            *errorOut = query.lastError().text().trimmed();
        return AuthResult::DatabaseError;
    }
    if (!query.next())
        return AuthResult::UserNotFound;
    if (query.value(2).toString() != password)
        return AuthResult::WrongPassword;

    if (userIdOut != nullptr)
        *userIdOut = query.value(0).toString();
    if (fullNameOut != nullptr)
        *fullNameOut = query.value(1).toString();
    return AuthResult::Ok;
}
