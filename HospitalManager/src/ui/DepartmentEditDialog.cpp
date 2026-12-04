#include "ui/DepartmentEditDialog.h"

#include <QDialogButtonBox>
#include <QFont>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

DepartmentEditDialog::DepartmentEditDialog(QWidget* parent)
        : QDialog(parent)
{
    setModal(true);
    setMinimumWidth(360);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 18);
    layout->setSpacing(10);

    auto* header = new QLabel(QStringLiteral("科室信息"), this);
    QFont headerFont = header->font();
    headerFont.setPointSize(13);
    headerFont.setBold(true);
    header->setFont(headerFont);
    layout->addWidget(header);

    auto* form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setObjectName(QStringLiteral("departmentNameEdit"));
    m_nameEdit->setPlaceholderText(QStringLiteral("如：内科、外科、儿科"));
    m_nameEdit->setMaxLength(20);
    form->addRow(QStringLiteral("科室名称："), m_nameEdit);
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

    connect(buttons, &QDialogButtonBox::accepted, this, &DepartmentEditDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &DepartmentEditDialog::reject);
}

void DepartmentEditDialog::setAddMode(bool add)
{
    m_addMode = add;
    setWindowTitle(add ? QStringLiteral("添加科室") : QStringLiteral("编辑科室"));
    if (add)
        m_nameEdit->clear();
    m_nameEdit->setFocus();
}

void DepartmentEditDialog::setRecord(const DepartmentRecord& record)
{
    m_record = record;
    m_nameEdit->setText(record.name);
}

void DepartmentEditDialog::accept()
{
    const QString name = m_nameEdit->text().trimmed();
    if (name.isEmpty()) {
        m_errorLabel->setText(QStringLiteral("科室名称不能为空"));
        m_errorLabel->show();
        m_nameEdit->setFocus();
        return;
    }
    m_errorLabel->hide();
    m_record.name = name;
    QDialog::accept();
}
