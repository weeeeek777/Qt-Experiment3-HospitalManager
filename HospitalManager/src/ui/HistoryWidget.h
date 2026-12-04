#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;
class QTableView;
class HistoryTableModel;

/** 操作记录页（选做功能之一）：只读展示 History 表，可按关键字过滤。 */
class HistoryWidget : public QWidget
{
    Q_OBJECT

public:
    explicit HistoryWidget(QWidget* parent = nullptr);

    void refresh();

private:
    void setupUi();

    HistoryTableModel* m_model = nullptr;
    QTableView* m_view = nullptr;
    QLineEdit* m_searchEdit = nullptr;
    QLabel* m_summaryLabel = nullptr;
};
