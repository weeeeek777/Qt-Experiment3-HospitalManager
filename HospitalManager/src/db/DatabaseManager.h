#pragma once

#include <QString>
#include <QSqlDatabase>

/**
 * 数据库访问层（MVC 中的 M 的数据源部分）。
 *
 * 采用单例 + 具名连接管理 QtSQL 连接，负责：
 *   1. 打开/关闭 SQLite 数据库；
 *   2. 首次运行时建表（严格对应实验给出的 ER 图）并写入演示数据；
 *   3. 提供操作日志写入（History 表）。
 *
 * 所有上层 Model 只通过这里拿到 QSqlDatabase，不直接调用 addDatabase，
 * 避免出现“连接被覆盖 / removeDatabase: connection still in use”一类问题。
 */
class DatabaseManager
{
public:
    static DatabaseManager& instance();

    /** 打开指定路径的数据库（自动建目录、建表、灌种子数据）。 */
    bool open(const QString& dbPath, QString* errorOut = nullptr);
    /** 打开默认路径（可用环境变量 HOSPITAL_DB_PATH 覆盖）。 */
    bool openDefault(QString* errorOut = nullptr);
    void close();

    bool isOpen() const;
    QSqlDatabase db() const;

    QString databasePath() const { return m_path; }
    QString lastError() const { return m_lastError; }

    /** 默认数据库文件：<程序目录>/data/hospital.db，可用 HOSPITAL_DB_PATH 覆盖。 */
    static QString defaultDatabasePath();

    /** 按 ER 图建表；表已存在时直接返回 true。 */
    bool ensureSchema(QString* errorOut = nullptr);
    /** 空库时写入演示数据。 */
    bool ensureSeedData(QString* errorOut = nullptr);

    /** 写入一条操作日志；userId 为空表示匿名（登录失败等场景）。 */
    bool logEvent(const QString& userId, const QString& event);

    /** 登录校验结果。 */
    enum class AuthResult { Ok, UserNotFound, WrongPassword, DatabaseError };

    /**
     * 校验用户名/密码。
     * 放在数据访问层是为了让登录页和数据层自测程序走同一份判定逻辑，
     * 避免“界面一套规则、测试另一套规则”。
     */
    static AuthResult authenticate(const QString& username, const QString& password,
                                   QString* userIdOut, QString* fullNameOut,
                                   QString* errorOut = nullptr);

    /** 32 位无连字符的 UUID，用作各表主键（ER 图中 ID 为 text(32)）。 */
    static QString newId();

private:
    DatabaseManager() = default;
    Q_DISABLE_COPY(DatabaseManager)

    int countRows(const QString& tableName, QString* errorOut = nullptr);

    QString m_path;
    QString m_lastError;
};
