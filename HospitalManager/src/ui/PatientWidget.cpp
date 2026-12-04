#include "ui/PatientWidget.h"

#include "db/DatabaseManager.h"
#include "delegate/ItemDelegates.h"
#include "ui/PatientEditDialog.h"

#include <QAction>
#include <QApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QResizeEvent>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>

PatientWidget::PatientWidget(QWidget* parent)
        : QWidget(parent)
{
    setupUi();
    refresh();
}

void PatientWidget::setupUi()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(8);

    // ---------------- 工具栏（代码定制 + addWidget 添加控件） ----------------
    m_toolBar = new QToolBar(this);
    m_toolBar->setObjectName(QStringLiteral("patientToolBar"));
    m_toolBar->setMovable(false);
    m_toolBar->setFloatable(false);
    m_toolBar->setIconSize(QSize(16, 16));
    m_toolBar->setToolButtonStyle(Qt::ToolButtonTextOnly);
    m_toolBar->setStyleSheet(QStringLiteral(
            "QToolBar{background:#f7f9fc;border:1px solid #dde3ec;border-radius:6px;padding:4px;spacing:6px;}"
            "QToolButton{padding:5px 14px;border:1px solid #cdd6e3;border-radius:4px;background:#ffffff;}"
            "QToolButton:hover{background:#eef4ff;border-color:#2d6cdf;}"
            "QToolButton:disabled{color:#a8b2c1;background:#f2f4f7;}"));

    m_searchEdit = new QLineEdit(m_toolBar);
    m_searchEdit->setObjectName(QStringLiteral("patientSearchEdit"));
    m_searchEdit->setPlaceholderText(QStringLiteral("按姓名 / 身份证 / 手机号查询"));
    m_searchEdit->setMinimumWidth(240);
    m_searchEdit->setClearButtonEnabled(true);
    m_toolBar->addWidget(m_searchEdit);

    m_searchAction = m_toolBar->addAction(QStringLiteral("查找"));
    m_searchAction->setObjectName(QStringLiteral("patientSearchAction"));
    m_addAction = m_toolBar->addAction(QStringLiteral("添加"));
    m_addAction->setObjectName(QStringLiteral("patientAddAction"));
    m_deleteAction = m_toolBar->addAction(QStringLiteral("删除"));
    m_deleteAction->setObjectName(QStringLiteral("patientDeleteAction"));
    m_editAction = m_toolBar->addAction(QStringLiteral("修改"));
    m_editAction->setObjectName(QStringLiteral("patientEditAction"));
    m_refreshAction = m_toolBar->addAction(QStringLiteral("刷新"));

    auto* spacer = new QWidget(m_toolBar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolBar->addWidget(spacer);
    m_summaryLabel = new QLabel(m_toolBar);
    m_summaryLabel->setStyleSheet(QStringLiteral("color:#5b6675;font-size:12px;padding-right:6px;"));
    m_toolBar->addWidget(m_summaryLabel);

    layout->addWidget(m_toolBar);

    // ---------------- 表格 ----------------
    m_model = new PatientTableModel(this);
    m_view = new QTableView(this);
    m_view->setObjectName(QStringLiteral("patientTableView"));
    m_view->setModel(m_model);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed
                            | QAbstractItemView::SelectedClicked);
    m_view->setAlternatingRowColors(true);
    m_view->setWordWrap(false);
    m_view->verticalHeader()->setVisible(false);
    m_view->verticalHeader()->setDefaultSectionSize(26);
    m_view->horizontalHeader()->setHighlightSections(false);
    m_view->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_view->setColumnWidth(PatientTableModel::IdColumn, 130);
    m_view->setColumnWidth(PatientTableModel::NameColumn, 90);
    m_view->setColumnWidth(PatientTableModel::IdCardColumn, 170);
    m_view->setColumnWidth(PatientTableModel::SexColumn, 60);
    m_view->setColumnWidth(PatientTableModel::DobColumn, 100);
    m_view->setColumnWidth(PatientTableModel::AgeColumn, 60);
    m_view->setColumnWidth(PatientTableModel::HeightColumn, 80);
    m_view->setColumnWidth(PatientTableModel::WeightColumn, 80);
    m_view->setColumnWidth(PatientTableModel::MobileColumn, 120);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->setStyleSheet(QStringLiteral(
            "QTableView{background:#ffffff;border:1px solid #dde3ec;border-radius:6px;"
            "alternate-background-color:#f7f9fc;gridline-color:#e6eaf1;}"
            "QHeaderView::section{background:#eef2f8;border:none;border-bottom:1px solid #dde3ec;"
            "padding:6px;font-weight:bold;color:#33404f;}"));

    layout->addWidget(m_view, 1);
    installDelegates();

    // 空结果提示：贴在表格视口中央
    m_emptyLabel = new QLabel(QStringLiteral("暂无数据"), m_view->viewport());
    m_emptyLabel->setObjectName(QStringLiteral("patientEmptyLabel"));
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setStyleSheet(QStringLiteral("color:#98a2b3;font-size:14px;background:transparent;"));
    m_emptyLabel->hide();
    m_view->viewport()->installEventFilter(this);

    connect(m_searchAction, &QAction::triggered, this, &PatientWidget::onSearch);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &PatientWidget::onSearch);
    connect(m_addAction, &QAction::triggered, this, &PatientWidget::onAddPatient);
    connect(m_editAction, &QAction::triggered, this, &PatientWidget::onEditPatient);
    connect(m_deleteAction, &QAction::triggered, this, &PatientWidget::onDeletePatient);
    connect(m_refreshAction, &QAction::triggered, this, &PatientWidget::refresh);
    connect(m_view, &QTableView::doubleClicked, this, &PatientWidget::onDoubleClicked);
    connect(m_view->selectionModel(), &QItemSelectionModel::selectionChanged, this,
            &PatientWidget::onSelectionChanged);
    connect(m_model, &PatientTableModel::modelError, this, &PatientWidget::onModelError);
    connect(m_model, &QAbstractItemModel::dataChanged, this, [this]() {
        m_summaryLabel->setText(QStringLiteral("共 %1 条记录（已保存）").arg(m_model->rowCount()));
    });

    updateActionState();
  }

void PatientWidget::installDelegates()
{
    // 每一列绑一个代理：不同类型用不同编辑器，只读列干脆没有编辑器
    m_view->setItemDelegateForColumn(PatientTableModel::IdColumn, new ReadOnlyDelegate(this));
    m_view->setItemDelegateForColumn(PatientTableModel::NameColumn,
                                     new RegexDelegate(QStringLiteral("^.{1,30}$"),
                                                       QStringLiteral("姓名（必填）"), this));
    m_view->setItemDelegateForColumn(PatientTableModel::IdCardColumn,
                                     new RegexDelegate(QStringLiteral("^(\\d{17}[\\dXx]|\\d{15})$"),
                                                       QStringLiteral("18 位身份证号"), this));
    m_view->setItemDelegateForColumn(PatientTableModel::SexColumn, new SexDelegate(this));
    m_view->setItemDelegateForColumn(PatientTableModel::DobColumn, new DateDelegate(this));
    m_view->setItemDelegateForColumn(PatientTableModel::AgeColumn, new ReadOnlyDelegate(this));
    m_view->setItemDelegateForColumn(PatientTableModel::HeightColumn,
                                     new DoubleDelegate(0.0, 300.0, 1, this));
    m_view->setItemDelegateForColumn(PatientTableModel::WeightColumn,
                                     new DoubleDelegate(0.0, 500.0, 1, this));
    m_view->setItemDelegateForColumn(PatientTableModel::MobileColumn,
                                     new RegexDelegate(QStringLiteral("^1[3-9]\\d{9}$"),
                                                       QStringLiteral("11 位手机号"), this));
    m_view->setItemDelegateForColumn(PatientTableModel::CreatedColumn, new ReadOnlyDelegate(this));
}

void PatientWidget::setCurrentUser(const QString& userId, const QString& fullName)
{
    m_userId = userId;
    m_userName = fullName;
}

void PatientWidget::refresh()
{
    if (!DatabaseManager::instance().isOpen()) {
        m_summaryLabel->setText(QStringLiteral("数据库未连接"));
        return;
    }
    const QString keepId = currentPatientId();
    m_model->reload();
    if (!keepId.isEmpty()) {
        const int row = m_model->rowOfId(keepId);
        if (row >= 0)
            selectRow(row);
    }
    updateEmptyState();
    m_summaryLabel->setText(QStringLiteral("共 %1 条记录").arg(m_model->rowCount()));
    updateActionState();
}

void PatientWidget::onSearch()
{
    m_model->setKeyword(m_searchEdit->text());
    m_model->reload();
    updateEmptyState();
    updateActionState();

    const int rows = m_model->rowCount();
    if (rows == 0) {
        m_summaryLabel->setText(m_searchEdit->text().trimmed().isEmpty()
                                        ? QStringLiteral("共 0 条记录")
                                        : QStringLiteral("没有匹配“%1”的记录").arg(m_searchEdit->text().trimmed()));
    } else {
        m_summaryLabel->setText(QStringLiteral("共 %1 条记录").arg(rows));
        selectRow(0);
    }
}

void PatientWidget::onAddPatient()
{
    PatientEditDialog dialog(this);
    dialog.setAddMode(true);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const PatientRecord record = dialog.record();
    QString error;
    if (!m_model->addPatient(record, &error)) {
        QMessageBox::warning(this, QStringLiteral("添加失败"), error);
        return;
    }

    logEvent(QStringLiteral("新增患者：%1（身份证 %2）").arg(record.name, record.idCard));

    // 新记录可能不符合当前查询条件，若查不到就清空条件重新加载，
    // 保证“添加成功”之后用户一定能在表格里看到这条新数据。
    QString targetId = record.id;
    int row = -1;
    for (int r = 0; r < m_model->rowCount(); ++r) {
        if (m_model->recordAt(r).idCard == record.idCard.toUpper()) {
            row = r;
            targetId = m_model->recordAt(r).id;
            break;
        }
    }
    if (row < 0 && !m_model->keyword().isEmpty()) {
        m_searchEdit->clear();
        m_model->setKeyword(QString());
        m_model->reload();
        for (int r = 0; r < m_model->rowCount(); ++r) {
            if (m_model->recordAt(r).idCard == record.idCard.toUpper()) {
                row = r;
                targetId = m_model->recordAt(r).id;
                break;
            }
        }
    }

    updateEmptyState();
    if (row >= 0) {
        selectRow(row);
        m_view->scrollTo(m_model->index(row, PatientTableModel::NameColumn));
    }
    m_summaryLabel->setText(QStringLiteral("已添加患者“%1”，共 %2 条记录").arg(record.name).arg(m_model->rowCount()));
    updateActionState();
}

void PatientWidget::onEditPatient()
{
    const int row = currentRow();
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择要修改的患者记录"));
        return;
    }

    const PatientRecord before = m_model->recordAt(row);
    PatientEditDialog dialog(this);
    dialog.setAddMode(false);
    dialog.setRecord(before);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const PatientRecord after = dialog.record();
    QString error;
    if (!m_model->updatePatient(before.id, after, &error)) {
        QMessageBox::warning(this, QStringLiteral("修改失败"), error);
        return;
    }

    logEvent(QStringLiteral("修改患者：%1（身份证 %2）").arg(after.name, after.idCard));

    // 修改可能改变排序/过滤结果，重新查询一次再按 ID 定位，避免表格显示陈旧数据
    const QString id = before.id;
    m_model->reload();
    const int newRow = m_model->rowOfId(id);
    updateEmptyState();
    if (newRow >= 0) {
        selectRow(newRow);
        m_view->scrollTo(m_model->index(newRow, PatientTableModel::NameColumn));
    }
    m_summaryLabel->setText(QStringLiteral("已保存患者“%1”的修改，共 %2 条记录")
                                    .arg(after.name)
                                    .arg(m_model->rowCount()));
    updateActionState();
}

void PatientWidget::onDeletePatient()
{
    const int row = currentRow();
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择要删除的患者记录"));
        return;
    }

    const PatientRecord record = m_model->recordAt(row);
    const QMessageBox::StandardButton answer = QMessageBox::question(
            this, QStringLiteral("删除确认"),
            QStringLiteral("确定要删除患者“%1”（身份证 %2）吗？\n删除后无法恢复。")
                    .arg(record.name, record.idCard),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QString error;
    if (!m_model->removePatient(record.id, &error)) {
        QMessageBox::warning(this, QStringLiteral("删除失败"), error);
        return;
    }

    logEvent(QStringLiteral("删除患者：%1（身份证 %2）").arg(record.name, record.idCard));

    updateEmptyState();
    if (m_model->rowCount() > 0)
        selectRow(qMin(row, m_model->rowCount() - 1));
    m_summaryLabel->setText(QStringLiteral("已删除患者“%1”，共 %2 条记录").arg(record.name).arg(m_model->rowCount()));
    updateActionState();
}

void PatientWidget::onDoubleClicked(const QModelIndex& index)
{
    if (index.isValid())
        onEditPatient();
}

void PatientWidget::onSelectionChanged()
{
    updateActionState();
}

void PatientWidget::onModelError(const QString& message)
{
    // 数据库整体不可用时不再弹模态框（否则启动阶段会连续弹窗、卡住界面），
    // 只在表格上方的汇总位置给出提示。
    if (!DatabaseManager::instance().isOpen()) {
        m_summaryLabel->setText(QStringLiteral("数据库未连接，无法读取患者数据"));
        return;
    }
    QMessageBox::warning(this, QStringLiteral("数据库错误"), message);
}

void PatientWidget::updateActionState()
{
    const bool hasSelection = currentRow() >= 0;
    m_editAction->setEnabled(hasSelection);
    m_deleteAction->setEnabled(hasSelection);
}

void PatientWidget::updateEmptyState()
{
    const int rows = m_model->rowCount();
    if (rows == 0) {
        m_emptyLabel->setText(m_model->keyword().isEmpty()
                                      ? QStringLiteral("数据库中还没有患者记录，点击“添加”开始登记")
                                      : QStringLiteral("没有匹配“%1”的患者记录").arg(m_model->keyword()));
        m_emptyLabel->show();
        m_emptyLabel->raise();
    } else {
        m_emptyLabel->hide();
    }
    positionEmptyLabel();
}

void PatientWidget::positionEmptyLabel()
{
    if (m_emptyLabel == nullptr || m_view == nullptr)
        return;
    const QRect rect = m_view->viewport()->rect();
    m_emptyLabel->setGeometry(rect);
}

bool PatientWidget::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_view->viewport() && event->type() == QEvent::Resize)
        positionEmptyLabel();
    return QWidget::eventFilter(watched, event);
}

void PatientWidget::selectRow(int row)
{
    if (!m_model->contains(row))
        return;
    const QModelIndex index = m_model->index(row, PatientTableModel::NameColumn);
    m_view->selectionModel()->select(index, QItemSelectionModel::ClearAndSelect
                                                    | QItemSelectionModel::Rows);
    m_view->setCurrentIndex(index);
    updateActionState();
}

int PatientWidget::currentRow() const
{
    if (m_view->selectionModel() == nullptr)
        return -1;
    const QModelIndexList selected = m_view->selectionModel()->selectedRows();
    if (selected.isEmpty())
        return -1;
    return selected.first().row();
}

QString PatientWidget::currentPatientId() const
{
    const int row = currentRow();
    return row >= 0 ? m_model->recordAt(row).id : QString();
}

void PatientWidget::logEvent(const QString& event)
{
    DatabaseManager::instance().logEvent(m_userId, event);
}
