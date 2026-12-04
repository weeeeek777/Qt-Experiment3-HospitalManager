#include "ui/DoctorWidget.h"

#include "db/DatabaseManager.h"
#include "delegate/ItemDelegates.h"
#include "model/DoctorTableModel.h"
#include "ui/DoctorEditDialog.h"

#include <QAction>
#include <QEvent>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>

DoctorWidget::DoctorWidget(QWidget* parent)
        : QWidget(parent)
{
    setupUi();
    refresh();
}

void DoctorWidget::setupUi()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(8);

    auto* toolBar = new QToolBar(this);
    toolBar->setObjectName(QStringLiteral("doctorToolBar"));
    toolBar->setMovable(false);
    toolBar->setToolButtonStyle(Qt::ToolButtonTextOnly);
    toolBar->setStyleSheet(QStringLiteral(
            "QToolBar{background:#f7f9fc;border:1px solid #dde3ec;border-radius:6px;padding:4px;spacing:6px;}"
            "QToolButton{padding:5px 14px;border:1px solid #cdd6e3;border-radius:4px;background:#ffffff;}"
            "QToolButton:hover{background:#eef4ff;border-color:#2d6cdf;}"
            "QToolButton:disabled{color:#a8b2c1;background:#f2f4f7;}"));

    m_searchEdit = new QLineEdit(toolBar);
    m_searchEdit->setObjectName(QStringLiteral("doctorSearchEdit"));
    m_searchEdit->setPlaceholderText(QStringLiteral("按姓名 / 工号 / 科室查询"));
    m_searchEdit->setMinimumWidth(240);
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

    m_model = new DoctorTableModel(this);
    m_view = new QTableView(this);
    m_view->setObjectName(QStringLiteral("doctorTableView"));
    m_view->setModel(m_model);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    m_view->setAlternatingRowColors(true);
    m_view->verticalHeader()->setVisible(false);
    m_view->verticalHeader()->setDefaultSectionSize(26);
    m_view->horizontalHeader()->setHighlightSections(false);
    m_view->setColumnWidth(DoctorTableModel::IdColumn, 130);
    m_view->setColumnWidth(DoctorTableModel::EmployeeNoColumn, 110);
    m_view->setColumnWidth(DoctorTableModel::NameColumn, 110);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->setStyleSheet(QStringLiteral(
            "QTableView{background:#ffffff;border:1px solid #dde3ec;border-radius:6px;"
            "alternate-background-color:#f7f9fc;gridline-color:#e6eaf1;}"
            "QHeaderView::section{background:#eef2f8;border:none;border-bottom:1px solid #dde3ec;"
            "padding:6px;font-weight:bold;color:#33404f;}"));

    m_view->setItemDelegateForColumn(DoctorTableModel::IdColumn, new ReadOnlyDelegate(this));
    m_view->setItemDelegateForColumn(DoctorTableModel::EmployeeNoColumn,
                                     new RegexDelegate(QStringLiteral("^[A-Za-z0-9-]{2,20}$"),
                                                       QStringLiteral("工号"), this));
    m_view->setItemDelegateForColumn(DoctorTableModel::NameColumn,
                                     new RegexDelegate(QStringLiteral("^.{1,30}$"),
                                                       QStringLiteral("姓名"), this));
    m_view->setItemDelegateForColumn(DoctorTableModel::DepartmentColumn, new ReadOnlyDelegate(this));

    layout->addWidget(m_view, 1);

    m_emptyLabel = new QLabel(QStringLiteral("暂无医生记录"), m_view->viewport());
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setStyleSheet(QStringLiteral("color:#98a2b3;font-size:14px;background:transparent;"));
    m_emptyLabel->hide();
    m_view->viewport()->installEventFilter(this);

    connect(searchAction, &QAction::triggered, this, &DoctorWidget::onSearch);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &DoctorWidget::onSearch);
    connect(addAction, &QAction::triggered, this, &DoctorWidget::onAdd);
    connect(m_editAction, &QAction::triggered, this, &DoctorWidget::onEdit);
    connect(m_deleteAction, &QAction::triggered, this, &DoctorWidget::onDelete);
    connect(refreshAction, &QAction::triggered, this, &DoctorWidget::refresh);
    connect(m_view, &QTableView::doubleClicked, this, [this](const QModelIndex&) { onEdit(); });
    connect(m_view->selectionModel(), &QItemSelectionModel::selectionChanged, this,
            [this]() { updateActionState(); });
    connect(m_model, &DoctorTableModel::modelError, this, &DoctorWidget::onModelError);

    updateActionState();
}

void DoctorWidget::setCurrentUser(const QString& userId)
{
    m_userId = userId;
}

void DoctorWidget::refresh()
{
    if (!DatabaseManager::instance().isOpen()) {
        m_summaryLabel->setText(QStringLiteral("数据库未连接"));
        return;
    }
    const int keep = currentRow();
    m_model->reload();
    if (m_model->rowCount() > 0)
        selectRow(qBound(0, keep, m_model->rowCount() - 1));
    updateEmptyState();
    m_summaryLabel->setText(QStringLiteral("共 %1 名医生").arg(m_model->rowCount()));
    updateActionState();
}

void DoctorWidget::onSearch()
{
    m_model->setKeyword(m_searchEdit->text());
    m_model->reload();
    updateEmptyState();
    updateActionState();
    if (m_model->rowCount() == 0)
        m_summaryLabel->setText(QStringLiteral("没有匹配“%1”的医生").arg(m_searchEdit->text().trimmed()));
    else
        m_summaryLabel->setText(QStringLiteral("共 %1 名医生").arg(m_model->rowCount()));
}

void DoctorWidget::onAdd()
{
    DoctorEditDialog dialog(this);
    dialog.setAddMode(true);
    if (dialog.loadDepartments() == 0) {
        QMessageBox::warning(this, QStringLiteral("无法添加"),
                             QStringLiteral("还没有任何科室，请先到“科室管理”新增科室"));
        return;
    }
    if (dialog.exec() != QDialog::Accepted)
        return;

    const DoctorRecord record = dialog.record();
    QString error;
    if (!m_model->addDoctor(record, &error)) {
        QMessageBox::warning(this, QStringLiteral("添加失败"), error);
        return;
    }
    DatabaseManager::instance().logEvent(
            m_userId, QStringLiteral("新增医生：%1（工号 %2）").arg(record.name, record.employeeNo));
    refresh();
}

void DoctorWidget::onEdit()
{
    const int row = currentRow();
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择要修改的医生"));
        return;
    }
    const DoctorRecord before = m_model->recordAt(row);
    DoctorEditDialog dialog(this);
    dialog.setAddMode(false);
    dialog.loadDepartments();
    dialog.setRecord(before);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QString error;
    const DoctorRecord after = dialog.record();
    if (!m_model->updateDoctor(before.id, after, &error)) {
        QMessageBox::warning(this, QStringLiteral("修改失败"), error);
        return;
    }
    DatabaseManager::instance().logEvent(
            m_userId, QStringLiteral("修改医生：%1（工号 %2）").arg(after.name, after.employeeNo));
    refresh();
}

void DoctorWidget::onDelete()
{
    const int row = currentRow();
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择要删除的医生"));
        return;
    }
    const DoctorRecord record = m_model->recordAt(row);
    const auto answer = QMessageBox::question(
            this, QStringLiteral("删除确认"),
            QStringLiteral("确定要删除医生“%1”（工号 %2）吗？").arg(record.name, record.employeeNo),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QString error;
    if (!m_model->removeDoctor(record.id, &error)) {
        QMessageBox::warning(this, QStringLiteral("删除失败"), error);
        return;
    }
    DatabaseManager::instance().logEvent(
            m_userId, QStringLiteral("删除医生：%1（工号 %2）").arg(record.name, record.employeeNo));
    refresh();
}

void DoctorWidget::onModelError(const QString& message)
{
    if (!DatabaseManager::instance().isOpen()) {
        m_summaryLabel->setText(QStringLiteral("数据库未连接，无法读取医生数据"));
        return;
    }
    QMessageBox::warning(this, QStringLiteral("数据库错误"), message);
}

void DoctorWidget::updateActionState()
{
    const bool hasSelection = currentRow() >= 0;
    m_editAction->setEnabled(hasSelection);
    m_deleteAction->setEnabled(hasSelection);
}

void DoctorWidget::updateEmptyState()
{
    if (m_model->rowCount() == 0) {
        m_emptyLabel->setText(m_model->keyword().isEmpty() ? QStringLiteral("还没有医生记录")
                                                           : QStringLiteral("没有匹配的医生"));
        m_emptyLabel->show();
        m_emptyLabel->raise();
    } else {
        m_emptyLabel->hide();
    }
    positionEmptyLabel();
}

void DoctorWidget::positionEmptyLabel()
{
    if (m_emptyLabel != nullptr && m_view != nullptr)
        m_emptyLabel->setGeometry(m_view->viewport()->rect());
}

bool DoctorWidget::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_view->viewport() && event->type() == QEvent::Resize)
        positionEmptyLabel();
    return QWidget::eventFilter(watched, event);
}

void DoctorWidget::selectRow(int row)
{
    if (row < 0 || row >= m_model->rowCount())
        return;
    const QModelIndex index = m_model->index(row, DoctorTableModel::NameColumn);
    m_view->selectionModel()->select(index, QItemSelectionModel::ClearAndSelect
                                                    | QItemSelectionModel::Rows);
    m_view->setCurrentIndex(index);
    updateActionState();
}

int DoctorWidget::currentRow() const
{
    if (m_view->selectionModel() == nullptr)
        return -1;
    const QModelIndexList selected = m_view->selectionModel()->selectedRows();
    return selected.isEmpty() ? -1 : selected.first().row();
}
