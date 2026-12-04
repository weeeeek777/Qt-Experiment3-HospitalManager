#pragma once

#include <QDialog>

class QLineEdit;
class QLabel;

/**
 * 注册对话框（对应登录页上的“注册”按钮）。
 *
 * 注册同样要走数据库唯一约束：用户名重复时给出中文提示并留在对话框里，
 * 而不是让 INSERT 的英文报错直接弹给用户。
 */
class RegisterDialog : public QDialog
{
    Q_OBJECT

public:
    explicit RegisterDialog(QWidget* parent = nullptr);

    QString registeredUserName() const { return m_registeredUserName; }

protected:
    void accept() override;

private:
    void showError(const QString& message);

    QLineEdit* m_userNameEdit = nullptr;
    QLineEdit* m_fullNameEdit = nullptr;
    QLineEdit* m_passwordEdit = nullptr;
    QLineEdit* m_confirmEdit = nullptr;
    QLabel* m_errorLabel = nullptr;
    QString m_registeredUserName;
};
