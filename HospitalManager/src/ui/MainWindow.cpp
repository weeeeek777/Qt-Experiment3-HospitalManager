#include "ui/MainWindow.h"

#include "AppInfo.h"
#include "db/DatabaseManager.h"
#include "ui/DepartmentWidget.h"
#include "ui/DoctorWidget.h"
#include "ui/HistoryWidget.h"
#include "ui/LoginWidget.h"
#include "ui/PatientWidget.h"
#include "ui/QueryDialog.h"
#include "ui/WelcomeWidget.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QToolBar>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent)
        : QMainWindow(parent)
{
    setupUi();
    setupToolBar();
    setupMenus();
    setupStatusBar();
    switchTo(LoginPage);
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("%1  —  %2 %3")
                           .arg(AppInfo::kAppTitle, AppInfo::kStudentName, AppInfo::kStudentId));
    resize(1180, 720);
    setMinimumSize(900, 600);

    m_stack = new QStackedWidget(this);
    m_stack->setStyleSheet(QStringLiteral("QStackedWidget{background:#f2f5f9;}"));

    m_loginPage = new LoginWidget(m_stack);
    m_welcomePage = new WelcomeWidget(m_stack);
    m_patientPage = new PatientWidget(m_stack);
    m_doctorPage = new DoctorWidget(m_stack);
    m_departmentPage = new DepartmentWidget(m_stack);
    m_historyPage = new HistoryWidget(m_stack);

    m_stack->addWidget(m_loginPage);       // 0
    m_stack->addWidget(m_welcomePage);     // 1
    m_stack->addWidget(m_patientPage);     // 2
    m_stack->addWidget(m_doctorPage);      // 3
    m_stack->addWidget(m_departmentPage);  // 4
    m_stack->addWidget(m_historyPage);     // 5
    setCentralWidget(m_stack);

    const QString dbError = DatabaseManager::instance().lastError();
    m_loginPage->setDatabaseAvailable(DatabaseManager::instance().isOpen(),
                                      dbError.isEmpty() ? QStringLiteral("请检查 data 目录权限") : dbError);

    connect(m_loginPage, &LoginWidget::loginSucceeded, this, &MainWindow::onLoginSucceeded);
    connect(m_welcomePage, &WelcomeWidget::patientRequested, this, &MainWindow::openPatientPage);
    connect(m_welcomePage, &WelcomeWidget::doctorRequested, this, &MainWindow::openDoctorPage);
    connect(m_welcomePage, &WelcomeWidget::departmentRequested, this, &MainWindow::openDepartmentPage);
    connect(m_welcomePage, &WelcomeWidget::historyRequested, this, &MainWindow::openHistoryPage);
}

void MainWindow::setupToolBar()
{
    m_toolBar = addToolBar(QStringLiteral("主工具栏"));
    m_toolBar->setObjectName(QStringLiteral("mainToolBar"));
    m_toolBar->setMovable(false);
    m_toolBar->setFloatable(false);
    m_toolBar->setToolButtonStyle(Qt::ToolButtonTextOnly);
    m_toolBar->setStyleSheet(QStringLiteral(
            "QToolBar{background:#ffffff;border-bottom:1px solid #dde3ec;padding:4px 8px;spacing:6px;}"
            "QToolButton{padding:5px 12px;border:1px solid #cdd6e3;border-radius:4px;background:#ffffff;}"
            "QToolButton:hover{background:#eef4ff;border-color:#2d6cdf;}"
            "QToolButton:disabled{color:#a8b2c1;background:#f4f6f9;}"));

    m_backAction = m_toolBar->addAction(QStringLiteral("← 返回"));
    m_backAction->setObjectName(QStringLiteral("backAction"));
    m_homeAction = m_toolBar->addAction(QStringLiteral("首页"));
    m_homeAction->setObjectName(QStringLiteral("homeAction"));

    m_toolBar->addSeparator();

    // addWidget() 往工具栏里塞自定义控件：页面标题 + 可伸缩占位 + 当前用户
    m_pageTitleLabel = new QLabel(m_toolBar);
    m_pageTitleLabel->setObjectName(QStringLiteral("pageTitleLabel"));
    m_pageTitleLabel->setStyleSheet(QStringLiteral("font-size:14px;font-weight:bold;color:#26313f;padding-left:6px;"));
    m_toolBar->addWidget(m_pageTitleLabel);

    auto* spacer = new QWidget(m_toolBar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolBar->addWidget(spacer);

    m_queryAction = m_toolBar->addAction(QStringLiteral("通用查询"));
    m_queryAction->setObjectName(QStringLiteral("queryAction"));
    m_logoutAction = m_toolBar->addAction(QStringLiteral("注销"));
    m_logoutAction->setObjectName(QStringLiteral("logoutAction"));

    m_userLabel = new QLabel(m_toolBar);
    m_userLabel->setObjectName(QStringLiteral("toolbarUserLabel"));
    m_userLabel->setStyleSheet(QStringLiteral("color:#5b6675;font-size:12px;padding-left:10px;"));
    m_toolBar->addWidget(m_userLabel);

    connect(m_backAction, &QAction::triggered, this, &MainWindow::onBack);
    connect(m_homeAction, &QAction::triggered, this, [this]() {
        if (m_userId.isEmpty())
            switchTo(LoginPage);
        else
            switchTo(WelcomePage);
    });
    connect(m_logoutAction, &QAction::triggered, this, &MainWindow::onLogout);
    connect(m_queryAction, &QAction::triggered, this, &MainWindow::openQueryDialog);
}

void MainWindow::setupMenus()
{
    QMenu* fileMenu = menuBar()->addMenu(QStringLiteral("文件(&F)"));
    QAction* logoutAction = fileMenu->addAction(QStringLiteral("注销当前用户"));
    fileMenu->addSeparator();
    QAction* exitAction = fileMenu->addAction(QStringLiteral("退出(&X)"));
    exitAction->setShortcut(QKeySequence::Quit);

    QMenu* viewMenu = menuBar()->addMenu(QStringLiteral("视图(&V)"));
    viewMenu->addAction(m_queryAction);

    QMenu* helpMenu = menuBar()->addMenu(QStringLiteral("帮助(&H)"));
    QAction* aboutAction = helpMenu->addAction(QStringLiteral("关于本程序"));

    connect(logoutAction, &QAction::triggered, this, &MainWindow::onLogout);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);
    connect(aboutAction, &QAction::triggered, this, &MainWindow::showAbout);
}

void MainWindow::setupStatusBar()
{
    statusBar()->setStyleSheet(QStringLiteral("background:#ffffff;color:#5b6675;"));

    auto* developer = new QLabel(AppInfo::developerTag(), this);
    developer->setObjectName(QStringLiteral("developerStatusLabel"));
    developer->setStyleSheet(QStringLiteral("color:#5b6675;padding-right:10px;"));
    statusBar()->addPermanentWidget(developer);

    auto* database = new QLabel(
            QStringLiteral("数据库：%1").arg(DatabaseManager::instance().databasePath()), this);
    database->setStyleSheet(QStringLiteral("color:#8a94a3;padding-right:10px;"));
    statusBar()->addPermanentWidget(database);

    statusBar()->showMessage(DatabaseManager::instance().isOpen()
                                     ? QStringLiteral("数据库已连接，请输入用户名和密码登录")
                                     : QStringLiteral("数据库未连接"));
}

void MainWindow::switchTo(Page page)
{
    m_stack->setCurrentIndex(int(page));

    switch (page) {
    case PatientPage:
        m_patientPage->refresh();
        break;
    case DoctorPage:
        m_doctorPage->refresh();
        break;
    case DepartmentPage:
        m_departmentPage->refresh();
        break;
    case HistoryPage:
        m_historyPage->refresh();
        break;
    default:
        break;
    }
    updateChrome();
}

void MainWindow::updateChrome()
{
    const Page page = static_cast<Page>(m_stack->currentIndex());
    const bool loggedIn = !m_userId.isEmpty();

    QString title;
    switch (page) {
    case LoginPage:
        title = QStringLiteral("登录");
        break;
    case WelcomePage:
        title = QStringLiteral("欢迎");
        break;
    case PatientPage:
        title = QStringLiteral("患者管理");
        break;
    case DoctorPage:
        title = QStringLiteral("医生管理");
        break;
    case DepartmentPage:
        title = QStringLiteral("科室管理");
        break;
    case HistoryPage:
        title = QStringLiteral("操作记录");
        break;
    }
    m_pageTitleLabel->setText(title);

    m_backAction->setEnabled(page != LoginPage);
    m_homeAction->setEnabled(page != LoginPage);
    m_logoutAction->setEnabled(loggedIn);
    m_queryAction->setEnabled(loggedIn && DatabaseManager::instance().isOpen());
    m_userLabel->setText(loggedIn ? QStringLiteral("当前用户：%1").arg(m_userName) : QString());
}

void MainWindow::onLoginSucceeded(const QString& userId, const QString& fullName)
{
    m_userId = userId;
    m_userName = fullName;

    m_welcomePage->setCurrentUser(fullName);
    m_patientPage->setCurrentUser(userId, fullName);
    m_doctorPage->setCurrentUser(userId);
    m_departmentPage->setCurrentUser(userId);

    statusBar()->showMessage(QStringLiteral("登录成功：%1").arg(fullName), 4000);
    switchTo(WelcomePage);
}

void MainWindow::simulateLogin(const QString& userId, const QString& fullName)
{
    onLoginSucceeded(userId, fullName);
}

void MainWindow::showPage(Page page)
{
    switchTo(page);
}

void MainWindow::onBack()
{
    const Page page = static_cast<Page>(m_stack->currentIndex());
    if (page == WelcomePage) {
        onLogout();
        return;
    }
    if (page == LoginPage)
        return;
    switchTo(WelcomePage);
}

void MainWindow::onLogout()
{
    if (m_userId.isEmpty()) {
        switchTo(LoginPage);
        return;
    }
    const auto answer = QMessageBox::question(
            this, QStringLiteral("注销确认"),
            QStringLiteral("确定要退出当前登录（%1）吗？").arg(m_userName),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    DatabaseManager::instance().logEvent(m_userId, QStringLiteral("退出登录"));
    m_userId.clear();
    m_userName.clear();
    m_patientPage->setCurrentUser(QString(), QString());
    m_doctorPage->setCurrentUser(QString());
    m_departmentPage->setCurrentUser(QString());
    m_loginPage->resetForm();
    statusBar()->showMessage(QStringLiteral("已退出登录"));
    switchTo(LoginPage);
}

void MainWindow::openPatientPage()
{
    switchTo(PatientPage);
}

void MainWindow::openDoctorPage()
{
    switchTo(DoctorPage);
}

void MainWindow::openDepartmentPage()
{
    switchTo(DepartmentPage);
}

void MainWindow::openHistoryPage()
{
    switchTo(HistoryPage);
}

void MainWindow::openQueryDialog()
{
    if (!DatabaseManager::instance().isOpen()) {
        QMessageBox::warning(this, QStringLiteral("数据库未连接"),
                             QStringLiteral("数据库不可用，无法执行查询。"));
        return;
    }
    auto* dialog = new QueryDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();
    dialog->raise();
}

void MainWindow::showAbout()
{
    QMessageBox::about(
            this, QStringLiteral("关于 %1").arg(AppInfo::kAppTitle),
            QStringLiteral("<h3>%1</h3>"
                           "<p>课程：%2（2026 年秋季）</p>"
                           "<p>实验三：QtSQL 数据库模块与 View-Model 结构的使用</p>"
                           "<p>开发者：%3<br/>学号：%4<br/>班级：%5</p>"
                           "<p>技术要点：QStackedWidget 页面切换、QAbstractTableModel 自定义 Model、"
                           "QStyledItemDelegate 自定义代理、QSqlQuery 参数化查询、操作日志。</p>")
                    .arg(AppInfo::kAppTitle, AppInfo::kCourseName, AppInfo::kStudentName,
                         AppInfo::kStudentId, AppInfo::kClassName));
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (!m_userId.isEmpty())
        DatabaseManager::instance().logEvent(m_userId, QStringLiteral("退出系统"));
    QMainWindow::closeEvent(event);
}
