#include "ui/DepartmentWidget.h"

#include "db/DatabaseManager.h"
#include "delegate/ItemDelegates.h"
#include "model/DepartmentTableModel.h"
#include "ui/DepartmentEditDialog.h"

#include <QAction>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>

DepartmentWidget::DepartmentWidget(QWidget* parent)
        : QWidget(parent)
{
    setupUi();
    refresh();
}

void DepartmentWidget::setupUi()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(8);

    auto* toolBar = new QToolBar(this);
    toolBar->setObjectName(QStringLiteral("departmentToolBar"));
    toolBar->setMovable(false);
    toolBar->setToolButtonStyle(Qt::ToolButtonTextOnly);
    toolBar->setStyleSheet(QStringLiteral(
            "QToolBar{background:#f7f9fc;border:1px solid #dde3ec;border-radius:6px;padding:4px;spacing:6px;}"
            "QToolButton{padding:5px 14px;border:1px solid #cdd6e3;border-radius:4px;background:#ffffff;}"
            "QToolButton:hover{background:#eef4ff;border-color:#2d6cdf;}"
            "QToolButton:disabled{color:#a8b2c1;background:#f2f4f7;}"));

    m_searchEdit = new QLineEdit(toolBar);
    m_searchEdit->setObjectName(QStringLiteral("departmentSearchEdit"));
    m_searchEdit->setPlaceholderText(QStringLiteral("按科室名称查询"));
    m_searchEdit->setMinimumWidth(220);
    m_searchEdit->setClearButtonEnabled(true);
    toolBar->addWidget(m_searchEdit);

    QAction* searchAction = toolBar->addAction(QStringLiteral("查找"));
    QAction* addAction = toolBar->addAction(QStringLiteral("添加"));
    m_deleteAction = toolBar->addAction(QStringLiteral("删除"));
    m_editAction = toolBar->addAction(QStringLiteral("修改"));
    QAction* refreshAction = toolBar->addAction(QStringLiteral("刷新"));

    auto* spacer = new QWidget(toolBar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    toolBar->addWidget(spacer);
    m_summaryLabel = new QLabel(toolBar);
    m_summaryLabel->setStyleSheet(QStringLiteral("color:#5b6675;font-size:12px;padding-right:6px;"));
    toolBar->addWidget(m_summaryLabel);

    layout->addWidget(toolBar);

    m_model = new DepartmentTableModel(this);
    m_view = new QTableView(this);
    m_view->setObjectName(QStringLiteral("departmentTableView"));
    m_view->setModel(m_model);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    m_view->setAlternatingRowColors(true);
    m_view->verticalHeader()->setVisible(false);
    m_view->verticalHeader()->setDefaultSectionSize(26);
    m_view->horizontalHeader()->setHighlightSections(false);
    m_view->setColumnWidth(DepartmentTableModel::IdColumn, 140);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->setStyleSheet(QStringLiteral(
            "QTableView{background:#ffffff;border:1px solid #dde3ec;border-radius:6px;"
            "alternate-background-color:#f7f9fc;gridline-color:#e6eaf1;}"
            "QHeaderView::section{background:#eef2f8;border:none;border-bottom:1px solid #dde3ec;"
            "padding:6px;font-weight:bold;color:#33404f;}"));
    m_view->setItemDelegateForColumn(DepartmentTableModel::IdColumn, new ReadOnlyDelegate(this));
    m_view->setItemDelegateForColumn(DepartmentTableModel::NameColumn,
                                     new RegexDelegate(QStringLiteral("^.{1,20}$"),
                                                       QStringLiteral("科室名称"), this));

    layout->addWidget(m_view, 1);

    connect(searchAction, &QAction::triggered, this, &DepartmentWidget::onSearch);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &DepartmentWidget::onSearch);
    connect(addAction, &QAction::triggered, this, &DepartmentWidget::onAdd);
    connect(m_editAction, &QAction::triggered, this, &DepartmentWidget::onEdit);
    connect(m_deleteAction, &QAction::triggered, this, &DepartmentWidget::onDelete);
    connect(refreshAction, &QAction::triggered, this, &DepartmentWidget::refresh);
    connect(m_view, &QTableView::doubleClicked, this, [this](const QModelIndex&) { onEdit(); });
    connect(m_view->selectionModel(), &QItemSelectionModel::selectionChanged, this,
            [this]() { updateActionState(); });
    connect(m_model, &DepartmentTableModel::modelError, this, &DepartmentWidget::onModelError);

    updateActionState();
}

void DepartmentWidget::setCurrentUser(const QString& userId)
{
    m_userId = userId;
}

void DepartmentWidget::refresh()
{
    if (!DatabaseManager::instance().isOpen()) {
        m_summaryLabel->setText(QStringLiteral("数据库未连接"));
        return;
    }
    const int keep = currentRow();
    m_model->reload();
    if (m_model->rowCount() > 0)
        selectRow(qBound(0, keep, m_model->rowCount() - 1));
    m_summaryLabel->setText(QStringLiteral("共 %1 个科室").arg(m_model->rowCount()));
    updateActionState();
}

void DepartmentWidget::onSearch()
{
    m_model->setKeyword(m_searchEdit->text());
    m_model->reload();
    updateActionState();
    if (m_model->rowCount() == 0)
        m_summaryLabel->setText(QStringLiteral("没有匹配“%1”的科室").arg(m_searchEdit->text().trimmed()));
    else
        m_summaryLabel->setText(QStringLiteral("共 %1 个科室").arg(m_model->rowCount()));
}

void DepartmentWidget::onAdd()
{
    DepartmentEditDialog dialog(this);
    dialog.setAddMode(true);
    if (dialog.exec() != QDialog::Accepted)
        return;

    DepartmentRecord record = dialog.record();
    record.id.clear();
    QString error;
    if (!m_model->addDepartment(record, &error)) {
        QMessageBox::warning(this, QStringLiteral("添加失败"), error);
        return;
    }
    DatabaseManager::instance().logEvent(m_userId,
                                         QStringLiteral("新增科室：%1").arg(record.name));
    refresh();
}

void DepartmentWidget::onEdit()
{
    const int row = currentRow();
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择要修改的科室"));
        return;
    }
    const DepartmentRecord before = m_model->recordAt(row);
    DepartmentEditDialog dialog(this);
    dialog.setAddMode(false);
    dialog.setRecord(before);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const DepartmentRecord after = dialog.record();
    QString error;
    if (!m_model->updateDepartment(before.id, after, &error)) {
        QMessageBox::warning(this, QStringLiteral("修改失败"), error);
        return;
    }
    DatabaseManager::instance().logEvent(m_userId,
                                         QStringLiteral("修改科室：%1 → %2").arg(before.name, after.name));
    refresh();
}

void DepartmentWidget::onDelete()
{
    const int row = currentRow();
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择要删除的科室"));
        return;
    }
    const DepartmentRecord record = m_model->recordAt(row);

    // 删除前先看该科室下有没有医生，有就直接拦下来，并说明原因
    const int doctors = m_model->doctorCount(record.id);
    if (doctors > 0) {
        QMessageBox::warning(this, QStringLiteral("无法删除"),
                             QStringLiteral("科室“%1”下还有 %2 名医生，请先在医生管理中调整其所属科室。")
                                     .arg(record.name)
                                     .arg(doctors));
        return;
    }

    const auto answer = QMessageBox::question(
            this, QStringLiteral("删除确认"),
            QStringLiteral("确定要删除科室“%1”吗？").arg(record.name),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QString error;
    if (!m_model->removeDepartment(record.id, &error)) {
        QMessageBox::warning(this, QStringLiteral("删除失败"), error);
        return;
    }
    DatabaseManager::instance().logEvent(m_userId, QStringLiteral("删除科室：%1").arg(record.name));
    refresh();
}

void DepartmentWidget::onModelError(const QString& message)
{
    if (!DatabaseManager::instance().isOpen()) {
        m_summaryLabel->setText(QStringLiteral("数据库未连接，无法读取科室数据"));
        return;
    }
    QMessageBox::warning(this, QStringLiteral("数据库错误"), message);
}

void DepartmentWidget::updateActionState()
{
    const bool hasSelection = currentRow() >= 0;
    m_editAction->setEnabled(hasSelection);
    m_deleteAction->setEnabled(hasSelection);
}

void DepartmentWidget::selectRow(int row)
{
    if (row < 0 || row >= m_model->rowCount())
        return;
    const QModelIndex index = m_model->index(row, DepartmentTableModel::NameColumn);
    m_view->selectionModel()->select(index, QItemSelectionModel::ClearAndSelect
                                                    | QItemSelectionModel::Rows);
    m_view->setCurrentIndex(index);
    updateActionState();
}

int DepartmentWidget::currentRow() const
{
    if (m_view->selectionModel() == nullptr)
        return -1;
    const QModelIndexList selected = m_view->selectionModel()->selectedRows();
    return selected.isEmpty() ? -1 : selected.first().row();
}
