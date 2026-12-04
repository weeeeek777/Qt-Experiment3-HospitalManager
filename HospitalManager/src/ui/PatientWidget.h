#pragma once

#include "model/PatientTableModel.h"

#include <QWidget>

class QAction;
class QLabel;
class QLineEdit;
class QTableView;
class QToolBar;

/**
 * 患者管理页（MVC 中的 V + C）。
 *
 * 界面元素全部用代码创建：工具栏用 QToolBar 定制，并通过 addWidget() 把
 * 查询输入框直接塞进工具栏里（实验要求的“代码化添加控件”）。
 *
 * 视图层只做三件事：把用户意图翻译成 Model 调用、把 Model 的错误转成提示、
 * 维护空结果/选中状态等界面状态，不出现任何 SQL。
 */
class PatientWidget : public QWidget
{
    Q_OBJECT

public:
    explicit PatientWidget(QWidget* parent = nullptr);

    /** 记录当前登录用户 ID，用于写操作日志。 */
    void setCurrentUser(const QString& userId, const QString& fullName);
    /** 从数据库重新加载，并尽量保持当前选中行。 */
    void refresh();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void onSearch();
    void onAddPatient();
    void onEditPatient();
    void onDeletePatient();
    void onSelectionChanged();
    void onDoubleClicked(const QModelIndex& index);
    void onModelError(const QString& message);

private:
    void setupUi();
    void installDelegates();
    void updateActionState();
    void updateEmptyState();
    void positionEmptyLabel();
    void selectRow(int row);
    int currentRow() const;
    QString currentPatientId() const;
    void logEvent(const QString& event);

    PatientTableModel* m_model = nullptr;
    QTableView* m_view = nullptr;
    QToolBar* m_toolBar = nullptr;
    QLineEdit* m_searchEdit = nullptr;
    QLabel* m_emptyLabel = nullptr;
    QLabel* m_summaryLabel = nullptr;

    QAction* m_searchAction = nullptr;
    QAction* m_addAction = nullptr;
    QAction* m_editAction = nullptr;
    QAction* m_deleteAction = nullptr;
    QAction* m_refreshAction = nullptr;

    QString m_userId;
    QString m_userName;
};
