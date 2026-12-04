#include "ui/RegisterDialog.h"

#include "db/DatabaseManager.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QVBoxLayout>

RegisterDialog::RegisterDialog(QWidget* parent)
        : QDialog(parent)
{
    setWindowTitle(QStringLiteral("注册新用户"));
    setModal(true);
    setMinimumWidth(420);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 18);
    layout->setSpacing(10);

    auto* title = new QLabel(QStringLiteral("注册新用户"), this);
    QFont font = title->font();
    font.setPointSize(13);
    font.setBold(true);
    title->setFont(font);
    layout->addWidget(title);

    auto* form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setVerticalSpacing(10);

    m_userNameEdit = new QLineEdit(this);
    m_userNameEdit->setObjectName(QStringLiteral("registerUsernameEdit"));
    m_userNameEdit->setPlaceholderText(QStringLiteral("登录用，字母/数字，至少 3 位"));

    m_fullNameEdit = new QLineEdit(this);
    m_fullNameEdit->setPlaceholderText(QStringLiteral("真实姓名或显示名"));

    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setPlaceholderText(QStringLiteral("至少 6 位"));

    m_confirmEdit = new QLineEdit(this);
    m_confirmEdit->setEchoMode(QLineEdit::Password);
    m_confirmEdit->setPlaceholderText(QStringLiteral("再次输入密码"));

    form->addRow(QStringLiteral("用户名："), m_userNameEdit);
    form->addRow(QStringLiteral("姓  名："), m_fullNameEdit);
    form->addRow(QStringLiteral("密  码："), m_passwordEdit);
    form->addRow(QStringLiteral("确认密码："), m_confirmEdit);
    layout->addLayout(form);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setWordWrap(true);
    m_errorLabel->setStyleSheet(QStringLiteral("color:#c62828;font-size:12px;"));
    m_errorLabel->hide();
    layout->addWidget(m_errorLabel);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("注册"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &RegisterDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &RegisterDialog::reject);
}

void RegisterDialog::showError(const QString& message)
{
    m_errorLabel->setText(message);
    m_errorLabel->show();
}

void RegisterDialog::accept()
{
    const QString username = m_userNameEdit->text().trimmed();
    const QString fullName = m_fullNameEdit->text().trimmed();
    const QString password = m_passwordEdit->text();
    const QString confirm = m_confirmEdit->text();

    if (username.size() < 3) {
        showError(QStringLiteral("用户名至少 3 个字符"));
        m_userNameEdit->setFocus();
        return;
    }
    if (fullName.isEmpty()) {
        showError(QStringLiteral("姓名不能为空"));
        m_fullNameEdit->setFocus();
        return;
    }
    if (password.size() < 6) {
        showError(QStringLiteral("密码至少 6 位"));
        m_passwordEdit->setFocus();
        return;
    }
    if (password != confirm) {
        showError(QStringLiteral("两次输入的密码不一致"));
        m_confirmEdit->clear();
        m_confirmEdit->setFocus();
        return;
    }

    DatabaseManager& manager = DatabaseManager::instance();
    if (!manager.isOpen()) {
        showError(QStringLiteral("数据库未连接，无法注册"));
        return;
    }

    QSqlQuery duplicate(manager.db());
    duplicate.prepare(QStringLiteral("SELECT COUNT(*) FROM User WHERE USERNAME = ?"));
    duplicate.addBindValue(username);
    if (duplicate.exec() && duplicate.next() && duplicate.value(0).toInt() > 0) {
        showError(QStringLiteral("用户名“%1”已被占用，请换一个").arg(username));
        m_userNameEdit->setFocus();
        return;
    }

    QSqlQuery insert(manager.db());
    insert.prepare(QStringLiteral("INSERT INTO User (ID, FULLNAME, USERNAME, PASSWORD) VALUES (?, ?, ?, ?)"));
    insert.bindValue(0, DatabaseManager::newId());
    insert.bindValue(1, fullName);
    insert.bindValue(2, username);
    insert.bindValue(3, password);
    if (!insert.exec()) {
        showError(QStringLiteral("注册失败：%1").arg(insert.lastError().text().trimmed()));
        return;
    }

    manager.logEvent(QString(), QStringLiteral("注册新用户：%1（%2）").arg(fullName, username));
    m_registeredUserName = username;
    QDialog::accept();
}
