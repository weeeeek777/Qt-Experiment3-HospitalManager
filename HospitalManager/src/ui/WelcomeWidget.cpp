#include "ui/WelcomeWidget.h"

#include "AppInfo.h"

#include <QFont>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

WelcomeWidget::WelcomeWidget(QWidget* parent)
        : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(48, 32, 48, 20);
    layout->setSpacing(8);

    auto* title = new QLabel(QStringLiteral("欢迎使用医院诊疗系统"), this);
    QFont titleFont = title->font();
    titleFont.setPointSize(20);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);

    m_userLabel = new QLabel(QStringLiteral("当前登录：—"), this);
    m_userLabel->setObjectName(QStringLiteral("welcomeUserLabel"));
    m_userLabel->setAlignment(Qt::AlignCenter);
    m_userLabel->setStyleSheet(QStringLiteral("color:#5b6675;font-size:13px;"));

    layout->addWidget(title);
    layout->addWidget(m_userLabel);
    layout->addSpacing(24);

    auto* grid = new QGridLayout;
    grid->setHorizontalSpacing(20);
    grid->setVerticalSpacing(20);

    m_departmentButton = makeCard(QStringLiteral("科室管理"), QStringLiteral("维护医院科室字典"),
                                  QStringLiteral("departmentButton"), QStringLiteral("#0f9d58"));
    m_doctorButton = makeCard(QStringLiteral("医生管理"), QStringLiteral("维护医生与所属科室"),
                              QStringLiteral("doctorButton"), QStringLiteral("#f4b400"));
    m_patientButton = makeCard(QStringLiteral("患者管理"), QStringLiteral("患者信息增删改查"),
                               QStringLiteral("patientButton"), QStringLiteral("#2d6cdf"));
    m_historyButton = makeCard(QStringLiteral("操作记录"), QStringLiteral("查看用户操作日志"),
                               QStringLiteral("historyButton"), QStringLiteral("#8e44ad"));

    grid->addWidget(m_departmentButton, 0, 0);
    grid->addWidget(m_doctorButton, 0, 1);
    grid->addWidget(m_patientButton, 0, 2);
    grid->addWidget(m_historyButton, 0, 3);

    layout->addLayout(grid);
    layout->addStretch(1);

    auto* tip = new QLabel(QStringLiteral("提示：右上角工具栏可返回上一页、回到首页或打开通用查询"), this);
    tip->setAlignment(Qt::AlignCenter);
    tip->setStyleSheet(QStringLiteral("color:#8a94a3;font-size:12px;"));
    layout->addWidget(tip);

    auto* footer = new QLabel(AppInfo::developerTag(), this);
    footer->setAlignment(Qt::AlignCenter);
    footer->setStyleSheet(QStringLiteral("color:#5b6675;font-size:12px;"));
    layout->addWidget(footer);

    connect(m_departmentButton, &QPushButton::clicked, this, &WelcomeWidget::departmentRequested);
    connect(m_doctorButton, &QPushButton::clicked, this, &WelcomeWidget::doctorRequested);
    connect(m_patientButton, &QPushButton::clicked, this, &WelcomeWidget::patientRequested);
    connect(m_historyButton, &QPushButton::clicked, this, &WelcomeWidget::historyRequested);
}

QPushButton* WelcomeWidget::makeCard(const QString& title, const QString& subtitle,
                                     const QString& objectName, const QString& accent)
{
    auto* button = new QPushButton(this);
    button->setObjectName(objectName);
    button->setMinimumSize(220, 150);
    button->setCursor(Qt::PointingHandCursor);
    button->setText(QStringLiteral("%1\n%2").arg(title, subtitle));
    button->setStyleSheet(QStringLiteral(
                                  "QPushButton{background:#ffffff;border:1px solid #d8dee7;border-radius:10px;"
                                  "border-top:4px solid %1;font-size:15px;color:#26313f;padding:16px;}"
                                  "QPushButton:hover{background:#f6f9ff;border-color:%1;}"
                                  "QPushButton:pressed{background:#eaf1ff;}")
                                  .arg(accent));
    return button;
}

void WelcomeWidget::setCurrentUser(const QString& fullName)
{
    m_userLabel->setText(QStringLiteral("当前登录：%1").arg(fullName.isEmpty() ? QStringLiteral("—") : fullName));
}
