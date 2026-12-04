#pragma once

#include <QWidget>

class QLabel;
class QPushButton;

/**
 * 欢迎页：QStackedWidget 的第二个页面，用四个大按钮完成功能入口的切换。
 * 页面切换由 MainWindow 统一负责，本类只负责发信号。
 */
class WelcomeWidget : public QWidget
{
    Q_OBJECT

public:
    explicit WelcomeWidget(QWidget* parent = nullptr);

    /** 显示当前登录人，例如“当前登录：罗彬”。 */
    void setCurrentUser(const QString& fullName);

signals:
    void departmentRequested();
    void doctorRequested();
    void patientRequested();
    void historyRequested();

private:
    QPushButton* makeCard(const QString& title, const QString& subtitle, const QString& objectName,
                          const QString& accent);

    QLabel* m_userLabel = nullptr;
    QPushButton* m_departmentButton = nullptr;
    QPushButton* m_doctorButton = nullptr;
    QPushButton* m_patientButton = nullptr;
    QPushButton* m_historyButton = nullptr;
};
