// ---------------------------------------------------------------------------
// HospitalSelfTest —— 数据层自测程序（控制台，无界面）
//
// 目的：把实验报告里“测试结果”一节的场景变成可重复执行的代码，
//       每次运行都在一个全新的 selftest.db 上跑，结论可复现。
//
// 覆盖场景：
//   1. 数据库连接与建表
//   2. 登录检测（正确 / 密码错误 / 用户不存在）
//   3. 新增记录的必要字段校验与重复数据校验
//   4. 查询命中与查询无结果
//   5. 修改后 Model 是否立即反映新值（对应“修改后 TableView 应正确刷新”）
//   6. 删除后 Model 与数据库是否同步
//   7. 外键完整性（科室下有医生时不能删除）
//   8. 操作日志是否落库
//   9. 连续增删改查之后，Model 行数与数据库行数是否始终一致
// ---------------------------------------------------------------------------

#include "db/DatabaseManager.h"
#include "model/DepartmentTableModel.h"
#include "model/DoctorTableModel.h"
#include "model/HistoryTableModel.h"
#include "model/PatientTableModel.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlQuery>
#include <QStringList>
#include <QTextStream>

namespace {

int g_checks = 0;
int g_failures = 0;
QStringList g_lines;

const QString kGreen = QStringLiteral("[PASS]");
const QString kRed = QStringLiteral("[FAIL]");

void emitLine(const QString& line)
{
    g_lines << line;
    QTextStream(stdout) << line << Qt::endl;
}

void check(bool ok, const QString& name, const QString& detail = QString())
{
    ++g_checks;
    if (!ok)
        ++g_failures;
    QString line = QStringLiteral("%1 %2").arg(ok ? kGreen : kRed, name);
    if (!detail.isEmpty())
        line += QStringLiteral("   -> %1").arg(detail);
    emitLine(line);
}

void section(const QString& title)
{
    emitLine(QString());
    emitLine(QStringLiteral("=== %1 ===").arg(title));
}

int scalar(const QString& sql)
{
    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.exec(sql) || !query.next())
        return -1;
    return query.value(0).toInt();
}

QString textValue(const QString& sql)
{
    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.exec(sql) || !query.next())
        return QStringLiteral("<查询失败>");
    return query.value(0).toString();
}

PatientRecord makePatient(const QString& name, const QString& idCard, const QString& mobile)
{
    PatientRecord record;
    record.name = name;
    record.idCard = idCard;
    record.sex = PatientTableModel::Male;
    record.dob = QDate(2000, 1, 1);
    record.height = 175.5;
    record.weight = 66.6;
    record.mobile = mobile;
    return record;
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);

    const QString dbPath = QDir(QCoreApplication::applicationDirPath())
                                   .filePath(QStringLiteral("data/selftest.db"));
    QFile::remove(dbPath);
    QFile::remove(dbPath + QStringLiteral("-journal"));

    emitLine(QStringLiteral("HospitalSelfTest —— 实验三 数据层与异常场景自测"));
    emitLine(QStringLiteral("执行时间：%1")
                     .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))));
    emitLine(QStringLiteral("测试数据库：%1").arg(dbPath));

    // -----------------------------------------------------------------
    section(QStringLiteral("场景 1：数据库连接与建表"));
    QString error;
    const bool opened = DatabaseManager::instance().open(dbPath, &error);
    check(opened, QStringLiteral("打开 SQLite 数据库并自动建表"), opened ? dbPath : error);
    if (!opened)
        return 1;

    check(QFileInfo::exists(dbPath), QStringLiteral("数据库文件已创建"));

    const QStringList expectedTables = {QStringLiteral("Patient"), QStringLiteral("User"),
                                        QStringLiteral("Doctor"), QStringLiteral("Department"),
                                        QStringLiteral("History")};
    for (const QString& table : expectedTables) {
        const int count = scalar(QStringLiteral(
                "SELECT COUNT(*) FROM sqlite_master WHERE type='table' AND name='%1'").arg(table));
        check(count == 1, QStringLiteral("数据表 %1 存在（对应 ER 图）").arg(table));
    }

    check(scalar(QStringLiteral("SELECT COUNT(*) FROM Patient")) == 12,
          QStringLiteral("初始患者演示数据 12 条"),
          QStringLiteral("实际 %1 条").arg(scalar(QStringLiteral("SELECT COUNT(*) FROM Patient"))));
    check(scalar(QStringLiteral("SELECT COUNT(*) FROM Department")) == 5,
          QStringLiteral("初始科室演示数据 5 条"));
    check(scalar(QStringLiteral("SELECT COUNT(*) FROM Doctor")) == 5,
          QStringLiteral("初始医生演示数据 5 条"));
    check(scalar(QStringLiteral("SELECT COUNT(*) FROM User")) == 2,
          QStringLiteral("初始用户 2 个（admin / luobin）"));

    // -----------------------------------------------------------------
    section(QStringLiteral("场景 2：登录检测（正确 / 错误凭据）"));
    QString userId;
    QString fullName;
    auto result = DatabaseManager::authenticate(QStringLiteral("admin"), QStringLiteral("123456"),
                                                &userId, &fullName, &error);
    check(result == DatabaseManager::AuthResult::Ok && !userId.isEmpty(),
          QStringLiteral("正确凭据 admin/123456 登录成功"),
          QStringLiteral("fullName=%1").arg(fullName));

    result = DatabaseManager::authenticate(QStringLiteral("admin"), QStringLiteral("654321"),
                                           &userId, &fullName, &error);
    check(result == DatabaseManager::AuthResult::WrongPassword,
          QStringLiteral("错误密码被识别为“密码不正确”"));

    result = DatabaseManager::authenticate(QStringLiteral("nobody"), QStringLiteral("123456"),
                                           &userId, &fullName, &error);
    check(result == DatabaseManager::AuthResult::UserNotFound,
          QStringLiteral("不存在的用户被识别为“用户名不存在”"));

    result = DatabaseManager::authenticate(QStringLiteral("admin"), QStringLiteral(""),
                                           &userId, &fullName, &error);
    check(result == DatabaseManager::AuthResult::WrongPassword,
          QStringLiteral("空密码不会误判为登录成功"));

    // -----------------------------------------------------------------
    section(QStringLiteral("场景 3：新增患者——必要字段与重复数据校验"));
    PatientTableModel patientModel;
    patientModel.reload();
    const int before = patientModel.rowCount();

    PatientRecord good = makePatient(QStringLiteral("测试患者甲"), QStringLiteral("440301200001011234"),
                                     QStringLiteral("13800000000"));
    QString why;
    const bool added = patientModel.addPatient(good, &why);
    check(added, QStringLiteral("合法记录新增成功"), why);
    check(patientModel.rowCount() == before + 1, QStringLiteral("新增后 Model 行数 +1"),
          QStringLiteral("%1 -> %2").arg(before).arg(patientModel.rowCount()));
    check(scalar(QStringLiteral("SELECT COUNT(*) FROM Patient")) == patientModel.rowCount(),
          QStringLiteral("新增后数据库行数与 Model 行数一致"));

    PatientRecord missingName = makePatient(QString(), QStringLiteral("440301200001011235"),
                                            QStringLiteral("13800000001"));
    check(!patientModel.addPatient(missingName, &why) && why.contains(QStringLiteral("姓名")),
          QStringLiteral("缺姓名被拒绝"), why);

    PatientRecord badMobile = makePatient(QStringLiteral("测试患者乙"),
                                          QStringLiteral("440301200001011236"), QStringLiteral("123"));
    check(!patientModel.addPatient(badMobile, &why) && why.contains(QStringLiteral("手机号")),
          QStringLiteral("手机号格式错误被拒绝"), why);

    PatientRecord badIdCard = makePatient(QStringLiteral("测试患者丙"), QStringLiteral("1234567890"),
                                          QStringLiteral("13800000002"));
    check(!patientModel.addPatient(badIdCard, &why) && why.contains(QStringLiteral("身份证")),
          QStringLiteral("身份证格式错误被拒绝"), why);

    PatientRecord futureDob = makePatient(QStringLiteral("测试患者丁"),
                                          QStringLiteral("440301200001011237"),
                                          QStringLiteral("13800000003"));
    futureDob.dob = QDate::currentDate().addYears(1);
    check(!patientModel.addPatient(futureDob, &why) && why.contains(QStringLiteral("出生日期")),
          QStringLiteral("出生日期晚于今天被拒绝"), why);

    PatientRecord duplicateCard = makePatient(QStringLiteral("重复身份证"), QStringLiteral("440301200001011234"),
                                              QStringLiteral("13800000004"));
    check(!patientModel.addPatient(duplicateCard, &why)
                  && why.contains(QStringLiteral("已存在"), Qt::CaseInsensitive),
          QStringLiteral("重复身份证号被拒绝（数据库保持唯一）"), why);
    check(scalar(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID_CARD='440301200001011234'")) == 1,
          QStringLiteral("重复提交后身份证号仍只有 1 条"));

    // -----------------------------------------------------------------
    section(QStringLiteral("场景 4：查询命中与查询无结果"));
    patientModel.setKeyword(QStringLiteral("测试患者甲"));
    patientModel.reload();
    check(patientModel.rowCount() == 1, QStringLiteral("按姓名查询命中 1 条"),
          QStringLiteral("实际 %1 条").arg(patientModel.rowCount()));

    patientModel.setKeyword(QStringLiteral("440301200001011234"));
    patientModel.reload();
    check(patientModel.rowCount() == 1, QStringLiteral("按身份证查询命中 1 条"));

    patientModel.setKeyword(QStringLiteral("这个人不存在"));
    patientModel.reload();
    check(patientModel.rowCount() == 0, QStringLiteral("查询无结果时返回 0 行且不报错"),
          QStringLiteral("lastError=%1")
                  .arg(patientModel.lastError().isEmpty() ? QStringLiteral("(空)")
                                                          : patientModel.lastError()));

    patientModel.setKeyword(QString());
    patientModel.reload();
    check(patientModel.rowCount() == before + 1, QStringLiteral("清空关键字后恢复全量列表"));

    // -----------------------------------------------------------------
    section(QStringLiteral("场景 5：修改记录——校验与视图刷新"));
    patientModel.setKeyword(QStringLiteral("测试患者甲"));
    patientModel.reload();
    const int row = 0;
    const PatientRecord original = patientModel.recordAt(row);
    PatientRecord edited = original;
    edited.name = QStringLiteral("测试患者甲改名");
    edited.sex = PatientTableModel::Female;
    edited.height = 168.0;

    const bool updated = patientModel.updatePatient(original.id, edited, &why);
    check(updated, QStringLiteral("合法修改已保存"), why);
    // 关键点：不重新 reload，直接读 Model，验证 dataChanged 之后视图拿到的就是新值
    check(patientModel.data(patientModel.index(row, PatientTableModel::NameColumn)).toString()
                  == QStringLiteral("测试患者甲改名"),
          QStringLiteral("修改后 Model 立即返回新姓名（视图无需手动刷新）"));
    check(patientModel.data(patientModel.index(row, PatientTableModel::SexColumn)).toString()
                  == QStringLiteral("女"),
          QStringLiteral("修改后性别列显示为“女”"));
    check(textValue(QStringLiteral("SELECT NAME FROM Patient WHERE ID='%1'").arg(original.id))
                  == QStringLiteral("测试患者甲改名"),
          QStringLiteral("数据库中的姓名同步更新"));

    PatientRecord conflict = edited;
    conflict.idCard = QStringLiteral("440301199011073312");  // 与种子数据中的王海涛相同
    check(!patientModel.updatePatient(original.id, conflict, &why)
                  && why.contains(QStringLiteral("其他患者")),
          QStringLiteral("修改成他人身份证号被拒绝"), why);

    PatientRecord badEdit = edited;
    badEdit.mobile = QStringLiteral("000");
    check(!patientModel.updatePatient(original.id, badEdit, &why), QStringLiteral("非法手机号的修改被拒绝"),
          why);

    check(!patientModel.updatePatient(QStringLiteral("不存在的ID"), edited, &why),
          QStringLiteral("修改不存在的记录会失败并提示"), why);

    // -----------------------------------------------------------------
    section(QStringLiteral("场景 6：删除记录与数据同步"));
    const int beforeDelete = patientModel.rowCount();
    const int dbBeforeDelete = scalar(QStringLiteral("SELECT COUNT(*) FROM Patient"));
    const QString deleteId = patientModel.recordAt(row).id;
    check(patientModel.removePatient(deleteId, &why), QStringLiteral("删除记录成功"), why);
    check(patientModel.rowCount() == beforeDelete - 1, QStringLiteral("删除后 Model 行数 -1"),
          QStringLiteral("%1 -> %2").arg(beforeDelete).arg(patientModel.rowCount()));
    check(scalar(QStringLiteral("SELECT COUNT(*) FROM Patient")) == dbBeforeDelete - 1,
          QStringLiteral("删除后数据库行数同步 -1"));
    check(scalar(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID='%1'").arg(deleteId)) == 0,
          QStringLiteral("被删除的记录在数据库中确实不存在"));
    check(!patientModel.removePatient(deleteId, &why), QStringLiteral("重复删除同一记录会失败并提示"), why);

    // -----------------------------------------------------------------
    section(QStringLiteral("场景 7：科室/医生外键完整性"));
    DepartmentTableModel departmentModel;
    departmentModel.reload();
    DoctorTableModel doctorModel;
    doctorModel.reload();

    QString deptWithDoctorId;
    QString deptWithDoctorName;
    for (int i = 0; i < departmentModel.rowCount(); ++i) {
        const DepartmentRecord record = departmentModel.recordAt(i);
        if (departmentModel.doctorCount(record.id) > 0) {
            deptWithDoctorId = record.id;
            deptWithDoctorName = record.name;
            break;
        }
    }
    check(!deptWithDoctorId.isEmpty(), QStringLiteral("找到仍有医生挂靠的科室"),
          QStringLiteral("%1（%2 名医生）")
                  .arg(deptWithDoctorName)
                  .arg(departmentModel.doctorCount(deptWithDoctorId)));
    check(!departmentModel.removeDepartment(deptWithDoctorId, &why)
                  && why.contains(QStringLiteral("医生")),
          QStringLiteral("删除仍有医生的科室被拒绝"), why);
    check(scalar(QStringLiteral("SELECT COUNT(*) FROM Department WHERE ID='%1'").arg(deptWithDoctorId)) == 1,
          QStringLiteral("被拒绝的删除没有影响数据库"));

    DoctorRecord badDoctor;
    badDoctor.name = QStringLiteral("测试医生");
    badDoctor.employeeNo = QStringLiteral("EMP999");
    badDoctor.departmentId = QStringLiteral("不存在的科室ID");
    check(!doctorModel.addDoctor(badDoctor, &why), QStringLiteral("挂到不存在科室的医生被拒绝（外键生效）"), why);

    DoctorRecord goodDoctor;
    goodDoctor.name = QStringLiteral("测试医生");
    goodDoctor.employeeNo = QStringLiteral("EMP999");
    goodDoctor.departmentId = deptWithDoctorId;
    check(doctorModel.addDoctor(goodDoctor, &why), QStringLiteral("合法医生新增成功"), why);
    check(doctorModel.rowCount() == 6, QStringLiteral("医生列表行数为 6"),
          QStringLiteral("实际 %1").arg(doctorModel.rowCount()));

    // -----------------------------------------------------------------
    section(QStringLiteral("场景 8：操作日志"));
    HistoryTableModel historyModel;
    historyModel.reload();
    const int historyBefore = historyModel.rowCount();

    DatabaseManager::instance().logEvent(userId, QStringLiteral("自测：执行数据完整性检查"));
    historyModel.reload();
    check(historyModel.rowCount() == historyBefore + 1, QStringLiteral("日志写入后行数 +1"),
          QStringLiteral("%1 -> %2").arg(historyBefore).arg(historyModel.rowCount()));
    if (historyModel.rowCount() > 0) {
        check(historyModel.data(historyModel.index(0, HistoryTableModel::EventColumn)).toString()
                      .contains(QStringLiteral("自测")),
              QStringLiteral("最新一条日志内容正确"),
              historyModel.data(historyModel.index(0, HistoryTableModel::EventColumn)).toString());
        check(historyModel.data(historyModel.index(0, HistoryTableModel::UserColumn)).toString()
                      == QStringLiteral("系统管理员"),
              QStringLiteral("日志能关联出操作人姓名（JOIN User）"));
    }

    // -----------------------------------------------------------------
    section(QStringLiteral("场景 9：连续增删改查后的一致性总检查"));
    patientModel.setKeyword(QString());
    patientModel.reload();
    const int modelRows = patientModel.rowCount();
    const int dbRows = scalar(QStringLiteral("SELECT COUNT(*) FROM Patient"));
    check(modelRows == dbRows, QStringLiteral("患者表：Model 行数 == 数据库行数"),
          QStringLiteral("Model=%1, DB=%2").arg(modelRows).arg(dbRows));
    check(patientModel.totalCount() == dbRows, QStringLiteral("Patient.totalCount() 与数据库一致"));

    doctorModel.reload();
    check(doctorModel.rowCount() == scalar(QStringLiteral("SELECT COUNT(*) FROM Doctor")),
          QStringLiteral("医生表：Model 行数 == 数据库行数"));
    departmentModel.reload();
    check(departmentModel.rowCount() == scalar(QStringLiteral("SELECT COUNT(*) FROM Department")),
          QStringLiteral("科室表：Model 行数 == 数据库行数"));

    // -----------------------------------------------------------------
    emitLine(QString());
    emitLine(QStringLiteral("================ 自测结束 ================"));
    emitLine(QStringLiteral("共执行 %1 项检查，通过 %2 项，失败 %3 项。")
                     .arg(g_checks)
                     .arg(g_checks - g_failures)
                     .arg(g_failures));
    emitLine(g_failures == 0 ? QStringLiteral("结论：全部场景通过。")
                             : QStringLiteral("结论：存在失败项，请查看上面的 [FAIL] 行。"));

    const QString reportPath =
            QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("selftest_report.txt"));
    QFile report(reportPath);
    if (report.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QTextStream stream(&report);
        stream << g_lines.join(QLatin1Char('\n')) << Qt::endl;
        report.close();
        emitLine(QStringLiteral("报告已写入：%1").arg(reportPath));
    }

    DatabaseManager::instance().close();
    return g_failures == 0 ? 0 : 1;
}
