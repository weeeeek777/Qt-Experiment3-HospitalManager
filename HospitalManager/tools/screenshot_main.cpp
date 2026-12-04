// ---------------------------------------------------------------------------
// HospitalScreenshots —— 用真实的窗口渲染实验报告插图
//
// 不是画图，而是启动真正的 MainWindow / 对话框，用 QWidget::grab() 把
// 当前界面保存成 PNG。这样报告里的截图与程序实际外观完全一致。
//
// 用法：HospitalScreenshots [输出目录]
// 说明：建议以 QT_QPA_PLATFORM=offscreen 运行，避免截图时窗口在桌面上闪。
// ---------------------------------------------------------------------------

#include "AppInfo.h"
#include "db/DatabaseManager.h"
#include "model/PatientTableModel.h"
#include "ui/MainWindow.h"
#include "ui/PatientEditDialog.h"
#include "ui/QueryDialog.h"
#include "ui/UiBootstrap.h"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDebug>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileInfo>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableView>
#include <QThread>
#include <QTimer>
#include <QWidget>

#include <functional>

namespace {

QString g_outputDir;

void pump(int rounds = 3)
{
    for (int i = 0; i < rounds; ++i) {
        QApplication::processEvents();
        QThread::msleep(60);
    }
}

QString pathFor(const QString& fileName)
{
    return QDir(g_outputDir).filePath(fileName);
}

bool save(QWidget* widget, const QString& fileName)
{
    if (widget == nullptr)
        return false;
    const QPixmap shot = widget->grab();
    const bool ok = shot.save(pathFor(fileName));
    qInfo("screenshot %s -> %s (%dx%d)", qPrintable(fileName), ok ? "ok" : "FAILED",
          shot.width(), shot.height());
    return ok;
}

/**
 * 触发一个会弹出模态对话框的操作，在对话框弹出后把它截图并关掉。
 * 定时器会在模态事件循环里执行，所以 trigger() 可以照常阻塞在 exec()。
 */
void triggerWithDialogShot(const QString& fileName, const std::function<void()>& trigger,
                           int delayMs = 350, bool acceptDialog = false)
{
    QTimer::singleShot(delayMs, [fileName, acceptDialog]() {
        QWidget* modal = QApplication::activeModalWidget();
        if (modal == nullptr) {
            qWarning("no modal widget for %s", qPrintable(fileName));
            return;
        }
        save(modal, fileName);
        if (auto* box = qobject_cast<QMessageBox*>(modal)) {
            if (auto* button = box->button(acceptDialog ? QMessageBox::Yes : QMessageBox::No))
                button->click();
            else
                box->close();
        } else if (auto* dialog = qobject_cast<QDialog*>(modal)) {
            acceptDialog ? dialog->accept() : dialog->reject();
        } else {
            modal->close();
        }
    });
    trigger();
    pump();
}

template<typename T>
T* find(QObject* root, const QString& name)
{
    return root->findChild<T*>(name);
}

} // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(AppInfo::kAppTitle);
    UiBootstrap::installChineseTranslations(app);

    g_outputDir = argc > 1 ? QString::fromLocal8Bit(argv[1])
                           : QDir(QCoreApplication::applicationDirPath())
                                     .filePath(QStringLiteral("screenshots"));
    QDir().mkpath(g_outputDir);

    // 截图使用独立的数据库文件，保证演示数据与自测互不影响
    const QString dbPath = QDir(QCoreApplication::applicationDirPath())
                                   .filePath(QStringLiteral("data/screenshots.db"));
    QFile::remove(dbPath);
    QFile::remove(dbPath + QStringLiteral("-journal"));

    QString error;
    if (!DatabaseManager::instance().open(dbPath, &error)) {
        qWarning("打开截图数据库失败: %s", qPrintable(error));
        return 1;
    }

    MainWindow window;
    window.resize(1180, 720);
    window.show();
    pump();

    // ---------------- 1. 登录页 ----------------
    auto* userEdit = find<QLineEdit>(&window, QStringLiteral("usernameEdit"));
    auto* passwordEdit = find<QLineEdit>(&window, QStringLiteral("passwordEdit"));
    auto* loginButton = find<QPushButton>(&window, QStringLiteral("loginButton"));
    save(&window, QStringLiteral("01_login.png"));

    // ---------------- 2. 登录失败（错误凭据） ----------------
    if (userEdit && passwordEdit && loginButton) {
        userEdit->setText(QStringLiteral("admin"));
        passwordEdit->setText(QStringLiteral("000000"));
        loginButton->click();
        pump();
        save(&window, QStringLiteral("02_login_wrong_password.png"));
    }

    // ---------------- 3. 登录成功 -> 欢迎页 ----------------
    if (passwordEdit && loginButton) {
        passwordEdit->setText(QStringLiteral("123456"));
        loginButton->click();
        pump();
        save(&window, QStringLiteral("03_welcome.png"));
    }

    // ---------------- 4~6. 患者管理 ----------------
    if (auto* patientButton = find<QPushButton>(&window, QStringLiteral("patientButton")))
        patientButton->click();
    pump();
    save(&window, QStringLiteral("04_patient_list.png"));

    auto* patientTable = find<QTableView>(&window, QStringLiteral("patientTableView"));
    auto* patientSearch = find<QLineEdit>(&window, QStringLiteral("patientSearchEdit"));
    auto* patientSearchAction = find<QAction>(&window, QStringLiteral("patientSearchAction"));

    if (patientSearch && patientSearchAction) {
        patientSearch->setText(QStringLiteral("张"));
        patientSearchAction->trigger();
        pump();
        save(&window, QStringLiteral("05_patient_search.png"));
    }

    if (patientSearch && patientSearchAction) {
        patientSearch->setText(QStringLiteral("不存在的人"));
        patientSearchAction->trigger();
        pump();
        save(&window, QStringLiteral("06_patient_empty_result.png"));
        patientSearch->clear();
        patientSearchAction->trigger();
        pump();
    }

    // ---------------- 7. 新增患者对话框 ----------------
    {
        PatientEditDialog dialog(&window);
        dialog.setAddMode(true);
        if (auto* name = find<QLineEdit>(&dialog, QStringLiteral("patientNameEdit")))
            name->setText(QStringLiteral("杨志远"));
        if (auto* idCard = find<QLineEdit>(&dialog, QStringLiteral("patientIdCardEdit")))
            idCard->setText(QStringLiteral("440301200512156678"));
        if (auto* mobile = find<QLineEdit>(&dialog, QStringLiteral("patientMobileEdit")))
            mobile->setText(QStringLiteral("13712345678"));
        if (auto* height = dialog.findChild<QDoubleSpinBox*>())
            height->setValue(171.0);
        if (auto* weight = dialog.findChildren<QDoubleSpinBox*>().value(1))
            weight->setValue(64.5);
        dialog.show();
        pump();
        save(&dialog, QStringLiteral("07_patient_add_dialog.png"));
        dialog.close();
    }

    // ---------------- 8. 修改患者对话框 ----------------
    if (patientTable != nullptr && patientTable->model() != nullptr
        && patientTable->model()->rowCount() > 0) {
        patientTable->selectRow(0);
        pump();
        if (auto* patientModel = qobject_cast<PatientTableModel*>(patientTable->model())) {
            PatientEditDialog dialog(&window);
            dialog.setAddMode(false);
            dialog.setRecord(patientModel->recordAt(0));
            dialog.show();
            pump();
            save(&dialog, QStringLiteral("08_patient_edit_dialog.png"));
            dialog.close();
        }
    }

    // ---------------- 9. 删除确认 ----------------
    if (patientTable != nullptr && patientTable->model() != nullptr
        && patientTable->model()->rowCount() > 0) {
        patientTable->selectRow(0);
        pump();
        if (auto* deleteAction = find<QAction>(&window, QStringLiteral("patientDeleteAction"))) {
            triggerWithDialogShot(QStringLiteral("09_patient_delete_confirm.png"),
                                  [deleteAction]() { deleteAction->trigger(); });
        }
    }

    // ---------------- 10~12. 医生 / 科室 / 操作记录 ----------------
    if (auto* backAction = find<QAction>(&window, QStringLiteral("backAction")))
        backAction->trigger();
    pump();
    if (auto* doctorButton = find<QPushButton>(&window, QStringLiteral("doctorButton")))
        doctorButton->click();
    pump();
    save(&window, QStringLiteral("10_doctor_list.png"));

    if (auto* backAction = find<QAction>(&window, QStringLiteral("backAction")))
        backAction->trigger();
    pump();
    if (auto* departmentButton = find<QPushButton>(&window, QStringLiteral("departmentButton")))
        departmentButton->click();
    pump();
    save(&window, QStringLiteral("11_department_list.png"));

    if (auto* backAction = find<QAction>(&window, QStringLiteral("backAction")))
        backAction->trigger();
    pump();
    if (auto* historyButton = find<QPushButton>(&window, QStringLiteral("historyButton")))
        historyButton->click();
    pump();
    save(&window, QStringLiteral("12_history.png"));

    // ---------------- 13~14. 通用查询 ----------------
    if (auto* queryAction = find<QAction>(&window, QStringLiteral("queryAction")))
        queryAction->trigger();
    pump();
    if (auto* queryDialog = window.findChild<QueryDialog*>()) {
        queryDialog->resize(940, 620);
        // 先切到 Patient 表并选好字段，截图就是“正在查患者”的自然状态
        if (auto* tableCombo = find<QComboBox>(queryDialog, QStringLiteral("queryTableCombo")))
            tableCombo->setCurrentText(QStringLiteral("Patient"));
        pump();
        if (auto* fieldCombo = find<QComboBox>(queryDialog, QStringLiteral("queryFieldCombo")))
            fieldCombo->setCurrentText(QStringLiteral("NAME"));
        if (auto* value = find<QLineEdit>(queryDialog, QStringLiteral("queryValueEdit")))
            value->setText(QStringLiteral("陈"));
        pump();
        save(queryDialog, QStringLiteral("13_query_dialog.png"));

        if (auto* execute = find<QPushButton>(queryDialog, QStringLiteral("queryExecuteButton")))
            execute->click();
        pump();
        save(queryDialog, QStringLiteral("14_query_result.png"));
        queryDialog->close();
        pump();
    }

    // ---------------- 15. 数据库连接失败的登录页 ----------------
    window.close();
    pump();
    DatabaseManager::instance().close();
    QString dbError;
    DatabaseManager::instance().open(QStringLiteral("Q:/不存在的磁盘/hospital.db"), &dbError);
    {
        MainWindow brokenWindow;
        brokenWindow.resize(1180, 720);
        brokenWindow.show();
        pump();
        save(&brokenWindow, QStringLiteral("15_database_error.png"));
    }

    qInfo("截图输出目录：%s", qPrintable(g_outputDir));
    return 0;
}
