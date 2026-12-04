#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;
class QPushButton;

/**
 * 登录页：负责用户登录检测。
 *
 * 校验分三层，任何一层不通过都给出明确的中文提示（红色），
 * 而不是笼统地“登录失败”：
 *   1. 输入是否为空；
 *   2. 数据库是否可用；
 *   3. 用户名是否存在、密码是否匹配。
 */
class LoginWidget : public QWidget
{
    Q_OBJECT

public:
    explicit LoginWidget(QWidget* parent = nullptr);

    /** 数据库不可用时禁用登录按钮并在顶部显示红色横幅。 */
    void setDatabaseAvailable(bool available, const QString& errorText = QString());
    /** 重新回到登录页时清空密码框与提示。 */
    void resetForm();

signals:
    void loginSucceeded(const QString& userId, const QString& fullName);

private slots:
    void onLoginClicked();
    void onRegisterClicked();

private:
    void showHint(const QString& text, bool isError);
    void setupUi();

    QLineEdit* m_userEdit = nullptr;
    QLineEdit* m_passwordEdit = nullptr;
    QPushButton* m_loginButton = nullptr;
    QPushButton* m_registerButton = nullptr;
    QLabel* m_hintLabel = nullptr;
    QLabel* m_databaseLabel = nullptr;
};
