#include "ui/HistoryWidget.h"

#include "db/DatabaseManager.h"
#include "model/HistoryTableModel.h"

#include <QAction>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>

HistoryWidget::HistoryWidget(QWidget* parent)
        : QWidget(parent)
{
    setupUi();
    refresh();
}

void HistoryWidget::setupUi()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(8);

    auto* toolBar = new QToolBar(this);
    toolBar->setObjectName(QStringLiteral("historyToolBar"));
    toolBar->setMovable(false);
    toolBar->setToolButtonStyle(Qt::ToolButtonTextOnly);
    toolBar->setStyleSheet(QStringLiteral(
            "QToolBar{background:#f7f9fc;border:1px solid #dde3ec;border-radius:6px;padding:4px;spacing:6px;}"
            "QToolButton{padding:5px 14px;border:1px solid #cdd6e3;border-radius:4px;background:#ffffff;}"
            "QToolButton:hover{background:#eef4ff;border-color:#2d6cdf;}"));

    m_searchEdit = new QLineEdit(toolBar);
    m_searchEdit->setObjectName(QStringLiteral("historySearchEdit"));
    m_searchEdit->setPlaceholderText(QStringLiteral("按操作内容 / 操作人查询"));
    m_searchEdit->setMinimumWidth(240);
    m_searchEdit->setClearButtonEnabled(true);
    toolBar->addWidget(m_searchEdit);

    QAction* searchAction = toolBar->addAction(QStringLiteral("查找"));
    QAction* refreshAction = toolBar->addAction(QStringLiteral("刷新"));

    auto* spacer = new QWidget(toolBar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    toolBar->addWidget(spacer);
    m_summaryLabel = new QLabel(toolBar);
    m_summaryLabel->setStyleSheet(QStringLiteral("color:#5b6675;font-size:12px;padding-right:6px;"));
    toolBar->addWidget(m_summaryLabel);

    layout->addWidget(toolBar);

    m_model = new HistoryTableModel(this);
    m_view = new QTableView(this);
    m_view->setObjectName(QStringLiteral("historyTableView"));
    m_view->setModel(m_model);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);  // 日志不允许改
    m_view->setAlternatingRowColors(true);
    m_view->verticalHeader()->setVisible(false);
    m_view->verticalHeader()->setDefaultSectionSize(26);
    m_view->horizontalHeader()->setHighlightSections(false);
    m_view->setColumnWidth(HistoryTableModel::TimeColumn, 160);
    m_view->setColumnWidth(HistoryTableModel::UserColumn, 110);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->setStyleSheet(QStringLiteral(
            "QTableView{background:#ffffff;border:1px solid #dde3ec;border-radius:6px;"
            "alternate-background-color:#f7f9fc;gridline-color:#e6eaf1;}"
            "QHeaderView::section{background:#eef2f8;border:none;border-bottom:1px solid #dde3ec;"
            "padding:6px;font-weight:bold;color:#33404f;}"));

    layout->addWidget(m_view, 1);

    auto* tip = new QLabel(QStringLiteral("说明：登录、增删改等操作都会写入 History 表，最多显示最近 200 条。"), this);
    tip->setStyleSheet(QStringLiteral("color:#8a94a3;font-size:12px;"));
    layout->addWidget(tip);

    auto doSearch = [this]() {
        m_model->setKeyword(m_searchEdit->text());
        refresh();
    };
    connect(searchAction, &QAction::triggered, this, doSearch);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, doSearch);
    connect(refreshAction, &QAction::triggered, this, &HistoryWidget::refresh);
    connect(m_model, &HistoryTableModel::modelError, this, [this](const QString& message) {
        QMessageBox::warning(this, QStringLiteral("数据库错误"), message);
    });
}

void HistoryWidget::refresh()
{
    if (!DatabaseManager::instance().isOpen()) {
        m_summaryLabel->setText(QStringLiteral("数据库未连接"));
        return;
    }
    m_model->reload();
    m_summaryLabel->setText(QStringLiteral("共 %1 条（总计 %2 条）")
                                    .arg(m_model->rowCount())
                                    .arg(m_model->totalCount()));
}
