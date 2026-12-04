#pragma once

#include <QWidget>

class QAction;
class QLabel;
class QLineEdit;
class QTableView;
class QToolBar;
class DoctorTableModel;

/** 医生管理页：与患者页同构，演示外键（科室）在 Model/View 下的处理方式。 */
class DoctorWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DoctorWidget(QWidget* parent = nullptr);

    void setCurrentUser(const QString& userId);
    void refresh();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void onSearch();
    void onAdd();
    void onEdit();
    void onDelete();
    void onModelError(const QString& message);

private:
    void setupUi();
    void updateActionState();
    void updateEmptyState();
    void positionEmptyLabel();
    void selectRow(int row);
    int currentRow() const;

    DoctorTableModel* m_model = nullptr;
    QTableView* m_view = nullptr;
    QLineEdit* m_searchEdit = nullptr;
    QLabel* m_emptyLabel = nullptr;
    QLabel* m_summaryLabel = nullptr;
    QAction* m_editAction = nullptr;
    QAction* m_deleteAction = nullptr;
    QString m_userId;
};
