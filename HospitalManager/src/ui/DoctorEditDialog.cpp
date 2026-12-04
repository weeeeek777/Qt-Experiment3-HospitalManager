#include "ui/DoctorEditDialog.h"

#include "db/DatabaseManager.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFont>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSqlQuery>
#include <QVBoxLayout>

DoctorEditDialog::DoctorEditDialog(QWidget* parent)
        : QDialog(parent)
{
    setModal(true);
    setMinimumWidth(420);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 18);
    layout->setSpacing(10);

    auto* header = new QLabel(QStringLiteral("编辑医生信息"), this);
    QFont headerFont = header->font();
    headerFont.setPointSize(13);
    headerFont.setBold(true);
    header->setFont(headerFont);
    layout->addWidget(header);

    auto* form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setVerticalSpacing(10);

    m_employeeNoEdit = new QLineEdit(this);
    m_employeeNoEdit->setObjectName(QStringLiteral("doctorEmployeeNoEdit"));
    m_employeeNoEdit->setPlaceholderText(QStringLiteral("如 EMP006，字母数字短横线 2~20 位"));
    m_employeeNoEdit->setValidator(new QRegularExpressionValidator(
            QRegularExpression(QStringLiteral("^[A-Za-z0-9-]{0,20}$")), m_employeeNoEdit));

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setObjectName(QStringLiteral("doctorNameEdit"));
    m_nameEdit->setMaxLength(30);

    m_departmentCombo = new QComboBox(this);
    m_departmentCombo->setObjectName(QStringLiteral("doctorDepartmentCombo"));

    form->addRow(QStringLiteral("工号："), m_employeeNoEdit);
    form->addRow(QStringLiteral("姓名："), m_nameEdit);
    form->addRow(QStringLiteral("所属科室："), m_departmentCombo);
    layout->addLayout(form);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setWordWrap(true);
    m_errorLabel->setStyleSheet(QStringLiteral("color:#c62828;font-size:12px;"));
    m_errorLabel->hide();
    layout->addWidget(m_errorLabel);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("保存"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &DoctorEditDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &DoctorEditDialog::reject);

    loadDepartments();
}

int DoctorEditDialog::loadDepartments()
{
    m_departmentCombo->clear();
    QSqlQuery query(DatabaseManager::instance().db());
    if (!query.exec(QStringLiteral("SELECT ID, NAME FROM Department ORDER BY NAME")))
        return 0;
    while (query.next())
        m_departmentCombo->addItem(query.value(1).toString(), query.value(0).toString());
    return m_departmentCombo->count();
}

void DoctorEditDialog::setAddMode(bool add)
{
    m_addMode = add;
    setWindowTitle(add ? QStringLiteral("添加医生") : QStringLiteral("编辑医生"));
    m_nameEdit->setFocus();
}

void DoctorEditDialog::setRecord(const DoctorRecord& record)
{
    m_record = record;
    m_employeeNoEdit->setText(record.employeeNo);
    m_nameEdit->setText(record.name);
    const int at = m_departmentCombo->findData(record.departmentId);
    if (at >= 0)
        m_departmentCombo->setCurrentIndex(at);
}

void DoctorEditDialog::showError(const QString& message, QWidget* focusTarget)
{
    m_errorLabel->setText(message);
    m_errorLabel->show();
    if (focusTarget != nullptr)
        focusTarget->setFocus();
}

void DoctorEditDialog::accept()
{
    DoctorRecord record;
    record.id = m_record.id;
    record.employeeNo = m_employeeNoEdit->text().trimmed();
    record.name = m_nameEdit->text().trimmed();
    record.departmentId = m_departmentCombo->currentData().toString();

    QString error;
    if (!DoctorTableModel::validate(record, &error)) {
        if (error.contains(QStringLiteral("工号")))
            showError(error, m_employeeNoEdit);
        else if (error.contains(QStringLiteral("姓名")))
            showError(error, m_nameEdit);
        else
            showError(error);
        return;
    }

    m_errorLabel->hide();
    m_record = record;
    QDialog::accept();
}
