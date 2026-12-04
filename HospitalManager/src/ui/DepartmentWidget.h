#pragma once

#include <QWidget>

class QAction;
class QLabel;
class QLineEdit;
class QTableView;
class DepartmentTableModel;

/** 科室管理页（选做功能之一）：演示外键约束下的删除保护。 */
class DepartmentWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DepartmentWidget(QWidget* parent = nullptr);

    void setCurrentUser(const QString& userId);
    void refresh();

private slots:
    void onSearch();
    void onAdd();
    void onEdit();
    void onDelete();
    void onModelError(const QString& message);

private:
    void setupUi();
    void updateActionState();
    void selectRow(int row);
    int currentRow() const;

    DepartmentTableModel* m_model = nullptr;
    QTableView* m_view = nullptr;
    QLineEdit* m_searchEdit = nullptr;
    QLabel* m_summaryLabel = nullptr;
    QAction* m_editAction = nullptr;
    QAction* m_deleteAction = nullptr;
    QString m_userId;
};
