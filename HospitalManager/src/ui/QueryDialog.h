#pragma once

#include <QDialog>

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSqlQueryModel;
class QTableView;
class QTabWidget;

/**
 * 通用查询对话框（实验要求：掌握利用 QSqlQuery 实现通用查询）。
 *
 * 两种用法：
 *   1. 条件查询：选表 → 选字段 → 选运算符 → 填值，字段名来自 PRAGMA table_info，
 *      值通过占位符绑定，不会拼进 SQL 字符串；
 *   2. SQL 查询：直接写 SELECT 语句，但只允许单条 SELECT / WITH 语句，
 *      防止误操作把演示数据删掉。
 */
class QueryDialog : public QDialog
{
    Q_OBJECT

public:
    explicit QueryDialog(QWidget* parent = nullptr);

private slots:
    void onTableChanged();
    void onConditionQuery();
    void onSqlQuery();
    void onReset();

private:
    void setupUi();
    void loadTables();
    void loadFields(const QString& table);
    void showError(const QString& message);
    void showInfo(const QString& message);
    bool isSafeSelect(const QString& sql) const;

    QTabWidget* m_tabs = nullptr;

    QComboBox* m_tableCombo = nullptr;
    QComboBox* m_fieldCombo = nullptr;
    QComboBox* m_operatorCombo = nullptr;
    QLineEdit* m_valueEdit = nullptr;

    QPlainTextEdit* m_sqlEdit = nullptr;

    QTableView* m_resultView = nullptr;
    QSqlQueryModel* m_resultModel = nullptr;
    QLabel* m_statusLabel = nullptr;
};
