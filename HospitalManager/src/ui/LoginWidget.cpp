#include "ui/LoginWidget.h"

#include "AppInfo.h"
#include "db/DatabaseManager.h"
#include "ui/RegisterDialog.h"

#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QVBoxLayout>

LoginWidget::LoginWidget(QWidget* parent)
        : QWidget(parent)
{
    setupUi();
}

void LoginWidget::setupUi()
{
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(40, 24, 40, 16);
    outer->setSpacing(10);

    // 数据库异常时的红色横幅
    m_databaseLabel = new QLabel(this);
    m_databaseLabel->setObjectName(QStringLiteral("databaseBanner"));
    m_databaseLabel->setWordWrap(true);
    m_databaseLabel->setStyleSheet(QStringLiteral(
            "background:#fdecea;color:#b71c1c;border:1px solid #f5c2c7;"
            "border-radius:6px;padding:8px 12px;"));
    m_databaseLabel->hide();
    outer->addWidget(m_databaseLabel);

    outer->addStretch(1);

    // ---------- 登录卡片 ----------
    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("loginCard"));
    card->setStyleSheet(QStringLiteral(
            "#loginCard{background:#ffffff;border:1px solid #d8dee7;border-radius:12px;}"));
    card->setFixedWidth(460);

    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(36, 28, 36, 26);
    cardLayout->setSpacing(12);

    auto* title = new QLabel(QStringLiteral("欢迎使用医院诊疗系统"), card);
    QFont titleFont = title->font();
    titleFont.setPointSize(18);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);

    auto* subtitle = new QLabel(QStringLiteral("Hospital Management System · Qt 6 + QtSQL"), card);
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setStyleSheet(QStringLiteral("color:#6b7785;"));

    cardLayout->addWidget(title);
    cardLayout->addWidget(subtitle);
    cardLayout->addSpacing(12);

    auto* form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(12);

    m_userEdit = new QLineEdit(card);
    m_userEdit->setObjectName(QStringLiteral("usernameEdit"));
    m_userEdit->setPlaceholderText(QStringLiteral("请输入用户名"));
    m_userEdit->setText(QStringLiteral("admin"));
    m_userEdit->setMinimumHeight(32);

    m_passwordEdit = new QLineEdit(card);
    m_passwordEdit->setObjectName(QStringLiteral("passwordEdit"));
    m_passwordEdit->setPlaceholderText(QStringLiteral("请输入密码"));
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setMinimumHeight(32);

    form->addRow(QStringLiteral("用户名："), m_userEdit);
    form->addRow(QStringLiteral("密  码："), m_passwordEdit);
    cardLayout->addLayout(form);

    m_hintLabel = new QLabel(card);
    m_hintLabel->setObjectName(QStringLiteral("loginHint"));
    m_hintLabel->setWordWrap(true);
    m_hintLabel->setMinimumHeight(20);
    m_hintLabel->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(m_hintLabel);

    auto* buttonRow = new QVBoxLayout;
    buttonRow->setSpacing(8);
    m_loginButton = new QPushButton(QStringLiteral("登  录"), card);
    m_loginButton->setObjectName(QStringLiteral("loginButton"));
    m_loginButton->setMinimumHeight(38);
    m_loginButton->setDefault(true);
    m_loginButton->setCursor(Qt::PointingHandCursor);
    m_loginButton->setStyleSheet(QStringLiteral(
            "QPushButton{background:#2d6cdf;color:white;border:none;border-radius:6px;font-size:14px;}"
            "QPushButton:hover{background:#255bbd;}"
            "QPushButton:disabled{background:#b8c3d4;}"));

    m_registerButton = new QPushButton(QStringLiteral("注  册"), card);
    m_registerButton->setObjectName(QStringLiteral("registerButton"));
    m_registerButton->setMinimumHeight(32);
    m_registerButton->setCursor(Qt::PointingHandCursor);

    buttonRow->addWidget(m_loginButton);
    buttonRow->addWidget(m_registerButton);
    cardLayout->addLayout(buttonRow);

    cardLayout->addSpacing(6);
    auto* tip = new QLabel(QStringLiteral("演示账号：admin / 123456"), card);
    tip->setAlignment(Qt::AlignCenter);
    tip->setStyleSheet(QStringLiteral("color:#8a94a3;font-size:12px;"));
    cardLayout->addWidget(tip);

    auto* cardRow = new QHBoxLayout;
    cardRow->addStretch(1);
    cardRow->addWidget(card);
    cardRow->addStretch(1);
    outer->addLayout(cardRow);

    outer->addStretch(1);

    // ---------- 页脚：开发者信息（实验要求） ----------
    auto* footer = new QLabel(AppInfo::developerTag(), this);
    footer->setObjectName(QStringLiteral("developerFooter"));
    footer->setAlignment(Qt::AlignCenter);
    footer->setStyleSheet(QStringLiteral("color:#5b6675;font-size:12px;"));
    outer->addWidget(footer);

    connect(m_loginButton, &QPushButton::clicked, this, &LoginWidget::onLoginClicked);
    connect(m_registerButton, &QPushButton::clicked, this, &LoginWidget::onRegisterClicked);
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, &LoginWidget::onLoginClicked);
    connect(m_userEdit, &QLineEdit::returnPressed, this, &LoginWidget::onLoginClicked);

    showHint(QString(), false);
    m_passwordEdit->setText(QStringLiteral("123456"));
}

void LoginWidget::setDatabaseAvailable(bool available, const QString& errorText)
{
    m_loginButton->setEnabled(available);
    m_registerButton->setEnabled(available);
    if (available) {
        m_databaseLabel->hide();
        return;
    }
    m_databaseLabel->setText(QStringLiteral("数据库不可用，无法登录。%1").arg(errorText));
    m_databaseLabel->show();
}

void LoginWidget::resetForm()
{
    m_passwordEdit->clear();
    m_userEdit->setFocus();
    m_userEdit->selectAll();
    showHint(QString(), false);
}

void LoginWidget::showHint(const QString& text, bool isError)
{
    m_hintLabel->setText(text);
    m_hintLabel->setStyleSheet(isError ? QStringLiteral("color:#c62828;font-size:12px;")
                                       : QStringLiteral("color:#2e7d32;font-size:12px;"));
    m_hintLabel->setVisible(!text.isEmpty());
}

void LoginWidget::onLoginClicked()
{
    const QString username = m_userEdit->text().trimmed();
    const QString password = m_passwordEdit->text();

    if (username.isEmpty()) {
        showHint(QStringLiteral("请输入用户名"), true);
        m_userEdit->setFocus();
        return;
    }
    if (password.isEmpty()) {
        showHint(QStringLiteral("请输入密码"), true);
        m_passwordEdit->setFocus();
        return;
    }

    DatabaseManager& manager = DatabaseManager::instance();
    if (!manager.isOpen()) {
        showHint(QStringLiteral("数据库未连接，请检查后重试"), true);
        return;
    }

    QString userId;
    QString fullName;
    QString error;
    switch (DatabaseManager::authenticate(username, password, &userId, &fullName, &error)) {
    case DatabaseManager::AuthResult::Ok:
        break;
    case DatabaseManager::AuthResult::UserNotFound:
        showHint(QStringLiteral("用户名“%1”不存在，请先注册").arg(username), true);
        manager.logEvent(QString(), QStringLiteral("登录失败：用户名 %1 不存在").arg(username));
        return;
    case DatabaseManager::AuthResult::WrongPassword:
        showHint(QStringLiteral("密码不正确，请重新输入（演示账号密码为 123456）"), true);
        manager.logEvent(QString(), QStringLiteral("登录失败：用户 %1 密码错误").arg(username));
        m_passwordEdit->clear();
        m_passwordEdit->setFocus();
        return;
    case DatabaseManager::AuthResult::DatabaseError:
        showHint(QStringLiteral("查询用户失败：%1").arg(error), true);
        return;
    }

    showHint(QStringLiteral("登录成功，正在进入系统…"), false);
    manager.logEvent(userId, QStringLiteral("登录成功"));
    m_passwordEdit->clear();
    emit loginSucceeded(userId, fullName);
}

void LoginWidget::onRegisterClicked()
{
    RegisterDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        m_userEdit->setText(dialog.registeredUserName());
        m_passwordEdit->clear();
        m_passwordEdit->setFocus();
        showHint(QStringLiteral("注册成功，请输入密码登录"), false);
    }
}
