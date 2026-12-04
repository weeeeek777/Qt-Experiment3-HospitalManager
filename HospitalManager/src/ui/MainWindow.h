#pragma once

#include <QMainWindow>

class QAction;
class QLabel;
class QStackedWidget;
class QToolBar;
class LoginWidget;
class WelcomeWidget;
class PatientWidget;
class DoctorWidget;
class DepartmentWidget;
class HistoryWidget;

/**
 * 主窗口：用一个 QStackedWidget 承载“登录 → 欢迎 → 各功能页”的切换，
 * 切换逻辑集中在这里，各页面控件互不知道彼此的存在。
 *
 * 工具栏同样是代码化创建的：addAction() 添加命令，addWidget() 插入标题、
 * 当前用户、可伸缩占位等自定义控件。
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    enum Page {
        LoginPage = 0,
        WelcomePage,
        PatientPage,
        DoctorPage,
        DepartmentPage,
        HistoryPage
    };
    Q_ENUM(Page)

    explicit MainWindow(QWidget* parent = nullptr);

    /** 供截图/自测工具以编程方式进入系统（不经过界面输入）。 */
    void simulateLogin(const QString& userId, const QString& fullName);
    /** 供截图工具切换页面。 */
    void showPage(Page page);

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onLoginSucceeded(const QString& userId, const QString& fullName);
    void onBack();
    void onLogout();
    void openPatientPage();
    void openDoctorPage();
    void openDepartmentPage();
    void openHistoryPage();
    void openQueryDialog();
    void showAbout();

private:
    void setupUi();
    void setupToolBar();
    void setupMenus();
    void setupStatusBar();
    void switchTo(Page page);
    void updateChrome();

    QStackedWidget* m_stack = nullptr;
    QToolBar* m_toolBar = nullptr;
    QLabel* m_pageTitleLabel = nullptr;
    QLabel* m_userLabel = nullptr;

    QAction* m_backAction = nullptr;
    QAction* m_homeAction = nullptr;
    QAction* m_logoutAction = nullptr;
    QAction* m_queryAction = nullptr;

    LoginWidget* m_loginPage = nullptr;
    WelcomeWidget* m_welcomePage = nullptr;
    PatientWidget* m_patientPage = nullptr;
    DoctorWidget* m_doctorPage = nullptr;
    DepartmentWidget* m_departmentPage = nullptr;
    HistoryWidget* m_historyPage = nullptr;

    QString m_userId;
    QString m_userName;
};
