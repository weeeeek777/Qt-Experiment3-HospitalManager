#include "ui/QueryDialog.h"

#include "db/DatabaseManager.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QTableView>
#include <QTabWidget>
#include <QVBoxLayout>

QueryDialog::QueryDialog(QWidget* parent)
        : QDialog(parent)
{
    setWindowTitle(QStringLiteral("通用查询（基于 QSqlQuery）"));
    setModal(false);
    resize(920, 620);
    setupUi();
    loadTables();
}

void QueryDialog::setupUi()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(10);

    m_tabs = new QTabWidget(this);

    // ---------------- 条件查询 ----------------
    auto* conditionPage = new QWidget(m_tabs);
    auto* conditionLayout = new QVBoxLayout(conditionPage);
    conditionLayout->setContentsMargins(14, 14, 14, 12);

    auto* form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setVerticalSpacing(8);

    m_tableCombo = new QComboBox(conditionPage);
    m_tableCombo->setObjectName(QStringLiteral("queryTableCombo"));

    m_fieldCombo = new QComboBox(conditionPage);
    m_fieldCombo->setObjectName(QStringLiteral("queryFieldCombo"));

    m_operatorCombo = new QComboBox(conditionPage);
    m_operatorCombo->addItems({QStringLiteral("包含 (LIKE)"), QStringLiteral("等于 (=)"),
                               QStringLiteral("不等于 (<>)"), QStringLiteral("大于 (>)"),
                               QStringLiteral("小于 (<)"), QStringLiteral("大于等于 (>=)"),
                               QStringLiteral("小于等于 (<=)")});

    m_valueEdit = new QLineEdit(conditionPage);
    m_valueEdit->setObjectName(QStringLiteral("queryValueEdit"));
    m_valueEdit->setPlaceholderText(QStringLiteral("查询值，例如：陈、440301、13800138001"));

    form->addRow(QStringLiteral("数据表："), m_tableCombo);
    form->addRow(QStringLiteral("字段："), m_fieldCombo);
    form->addRow(QStringLiteral("条件："), m_operatorCombo);
    form->addRow(QStringLiteral("值："), m_valueEdit);
    conditionLayout->addLayout(form);

    auto* conditionButtons = new QHBoxLayout;
    auto* queryButton = new QPushButton(QStringLiteral("执行查询"), conditionPage);
    queryButton->setObjectName(QStringLiteral("queryExecuteButton"));
    queryButton->setDefault(true);
    auto* resetButton = new QPushButton(QStringLiteral("重置"), conditionPage);
    conditionButtons->addWidget(queryButton);
    conditionButtons->addWidget(resetButton);
    conditionButtons->addStretch(1);
    conditionLayout->addLayout(conditionButtons);
    conditionLayout->addStretch(1);

    m_tabs->addTab(conditionPage, QStringLiteral("条件查询"));

    // ---------------- SQL 查询 ----------------
    auto* sqlPage = new QWidget(m_tabs);
    auto* sqlLayout = new QVBoxLayout(sqlPage);
    sqlLayout->setContentsMargins(14, 14, 14, 12);

    auto* sqlTip = new QLabel(
            QStringLiteral("只允许执行单条 SELECT / WITH 查询语句（只读，防止误删演示数据）。"), sqlPage);
    sqlTip->setStyleSheet(QStringLiteral("color:#5b6675;font-size:12px;"));

    m_sqlEdit = new QPlainTextEdit(sqlPage);
    m_sqlEdit->setObjectName(QStringLiteral("querySqlEdit"));
    m_sqlEdit->setPlainText(
            QStringLiteral("SELECT p.NAME AS 姓名, p.SEX AS 性别, p.AGE AS 年龄, "
                           "p.MOBILEPHONE AS 手机号\n"
                           "FROM Patient p\n"
                           "WHERE p.AGE >= 30\n"
                           "ORDER BY p.AGE DESC\n"
                           "LIMIT 20"));
    m_sqlEdit->setStyleSheet(QStringLiteral("font-family:Consolas,monospace;font-size:12px;"));
    m_sqlEdit->setMinimumHeight(120);

    auto* sqlButtons = new QHBoxLayout;
    auto* runButton = new QPushButton(QStringLiteral("执行 SQL"), sqlPage);
    sqlButtons->addWidget(runButton);
    sqlButtons->addStretch(1);

    sqlLayout->addWidget(sqlTip);
    sqlLayout->addWidget(m_sqlEdit, 1);
    sqlLayout->addLayout(sqlButtons);

    m_tabs->addTab(sqlPage, QStringLiteral("SQL 查询"));

    layout->addWidget(m_tabs);

    // ---------------- 结果区 ----------------
    m_statusLabel = new QLabel(QStringLiteral("尚未执行查询"), this);
    m_statusLabel->setObjectName(QStringLiteral("queryStatusLabel"));
    m_statusLabel->setStyleSheet(QStringLiteral("font-size:12px;color:#33404f;"));
    layout->addWidget(m_statusLabel);

    m_resultModel = new QSqlQueryModel(this);
    m_resultView = new QTableView(this);
    m_resultView->setObjectName(QStringLiteral("queryResultView"));
    m_resultView->setModel(m_resultModel);
    m_resultView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_resultView->setAlternatingRowColors(true);
    m_resultView->verticalHeader()->setVisible(false);
    m_resultView->horizontalHeader()->setStretchLastSection(true);
    m_resultView->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_resultView->setStyleSheet(QStringLiteral(
            "QTableView{background:#ffffff;border:1px solid #dde3ec;border-radius:6px;"
            "alternate-background-color:#f7f9fc;gridline-color:#e6eaf1;}"
            "QHeaderView::section{background:#eef2f8;border:none;border-bottom:1px solid #dde3ec;"
            "padding:6px;font-weight:bold;color:#33404f;}"));
    layout->addWidget(m_resultView, 1);

    connect(m_tableCombo, &QComboBox::currentTextChanged, this, &QueryDialog::onTableChanged);
    connect(queryButton, &QPushButton::clicked, this, &QueryDialog::onConditionQuery);
    connect(m_valueEdit, &QLineEdit::returnPressed, this, &QueryDialog::onConditionQuery);
    connect(resetButton, &QPushButton::clicked, this, &QueryDialog::onReset);
    connect(runButton, &QPushButton::clicked, this, &QueryDialog::onSqlQuery);
}

void QueryDialog::loadTables()
{
    m_tableCombo->clear();
    QStringList tables;

    QSqlQuery query(DatabaseManager::instance().db());
    if (query.exec(QStringLiteral("SELECT name FROM sqlite_master WHERE type = 'table' "
                                  "AND name NOT LIKE 'sqlite_%' ORDER BY name"))) {
        while (query.next())
            tables << query.value(0).toString();
    }
    if (tables.isEmpty())
        tables = {QStringLiteral("Patient"), QStringLiteral("Doctor"), QStringLiteral("Department"),
                  QStringLiteral("User"), QStringLiteral("History")};

    m_tableCombo->addItems(tables);
    onTableChanged();
}

void QueryDialog::onTableChanged()
{
    loadFields(m_tableCombo->currentText());
}

void QueryDialog::loadFields(const QString& table)
{
    m_fieldCombo->clear();
    if (table.isEmpty())
        return;

    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(QStringLiteral("PRAGMA table_info(%1)").arg(table));
    if (!query.exec())
        return;
    while (query.next())
        m_fieldCombo->addItem(query.value(1).toString());
}

void QueryDialog::onConditionQuery()
{
    const QString table = m_tableCombo->currentText();
    const QString field = m_fieldCombo->currentText();
    if (table.isEmpty() || field.isEmpty()) {
        showError(QStringLiteral("请先选择数据表和字段"));
        return;
    }

    static const QStringList operators = {QStringLiteral("LIKE"), QStringLiteral("="),
                                          QStringLiteral("<>"), QStringLiteral(">"),
                                          QStringLiteral("<"), QStringLiteral(">="),
                                          QStringLiteral("<=")};
    const QString op = operators.value(m_operatorCombo->currentIndex(), QStringLiteral("LIKE"));
    const QString rawValue = m_valueEdit->text().trimmed();

    QString sql = QStringLiteral("SELECT * FROM %1").arg(table);
    QVariant value = rawValue;
    if (!rawValue.isEmpty()) {
        sql += QStringLiteral(" WHERE %1 %2 ?").arg(field, op);
        if (op == QStringLiteral("LIKE"))
            value = QLatin1Char('%') + rawValue + QLatin1Char('%');
    }
    sql += QStringLiteral(" LIMIT 500");

    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.prepare(sql)) {
        showError(QStringLiteral("SQL 准备失败：%1").arg(query.lastError().text().trimmed()));
        return;
    }
    if (!rawValue.isEmpty())
        query.addBindValue(value);
    if (!query.exec()) {
        showError(QStringLiteral("查询失败：%1").arg(query.lastError().text().trimmed()));
        return;
    }

    m_resultModel->setQuery(std::move(query));
    if (m_resultModel->lastError().isValid()) {
        showError(QStringLiteral("查询失败：%1").arg(m_resultModel->lastError().text().trimmed()));
        return;
    }

    if (m_resultModel->rowCount() == 0)
        showInfo(QStringLiteral("查询完成：表 %1 中没有符合条件的记录（0 行）").arg(table));
    else
        showInfo(QStringLiteral("查询完成：表 %1 返回 %2 行 × %3 列")
                         .arg(table)
                         .arg(m_resultModel->rowCount())
                         .arg(m_resultModel->columnCount()));
}

void QueryDialog::onSqlQuery()
{
    const QString sql = m_sqlEdit->toPlainText().trimmed();
    if (sql.isEmpty()) {
        showError(QStringLiteral("请输入 SQL 语句"));
        return;
    }
    if (!isSafeSelect(sql)) {
        showError(QStringLiteral("为保护数据，只允许执行单条 SELECT / WITH 查询语句"));
        return;
    }

    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.exec(sql)) {
        showError(QStringLiteral("SQL 执行失败：%1").arg(query.lastError().text().trimmed()));
        return;
    }

    m_resultModel->setQuery(std::move(query));
    if (m_resultModel->lastError().isValid()) {
        showError(QStringLiteral("SQL 执行失败：%1").arg(m_resultModel->lastError().text().trimmed()));
        return;
    }
    showInfo(QStringLiteral("SQL 执行成功：返回 %1 行 × %2 列")
                     .arg(m_resultModel->rowCount())
                     .arg(m_resultModel->columnCount()));
}

void QueryDialog::onReset()
{
    m_valueEdit->clear();
    m_operatorCombo->setCurrentIndex(0);
    m_resultModel->clear();
    m_statusLabel->setText(QStringLiteral("尚未执行查询"));
    m_statusLabel->setStyleSheet(QStringLiteral("font-size:12px;color:#33404f;"));
}

bool QueryDialog::isSafeSelect(const QString& sql) const
{
    QString trimmed = sql.trimmed();
    while (trimmed.endsWith(QLatin1Char(';')))
        trimmed.chop(1);
    if (trimmed.contains(QLatin1Char(';')))
        return false;  // 多条语句一律拒绝

    static const QRegularExpression allowed(
            QStringLiteral("^(SELECT|WITH)\\b"),
            QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression forbidden(
            QStringLiteral("\\b(INSERT|UPDATE|DELETE|DROP|ALTER|CREATE|REPLACE|ATTACH|DETACH|"
                           "PRAGMA|VACUUM)\\b"),
            QRegularExpression::CaseInsensitiveOption);
    return allowed.match(trimmed).hasMatch() && !forbidden.match(trimmed).hasMatch();
}

void QueryDialog::showError(const QString& message)
{
    m_statusLabel->setText(message);
    m_statusLabel->setStyleSheet(QStringLiteral("font-size:12px;color:#c62828;"));
}

void QueryDialog::showInfo(const QString& message)
{
    m_statusLabel->setText(message);
    m_statusLabel->setStyleSheet(QStringLiteral("font-size:12px;color:#1b5e20;"));
}
