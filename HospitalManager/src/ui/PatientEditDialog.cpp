#include "ui/PatientEditDialog.h"

#include "db/DatabaseManager.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFont>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSpinBox>
#include <QVBoxLayout>

PatientEditDialog::PatientEditDialog(QWidget* parent)
        : QDialog(parent)
{
    setupUi();
}

void PatientEditDialog::setupUi()
{
    setModal(true);
    setMinimumWidth(480);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 18);
    layout->setSpacing(10);

    auto* header = new QLabel(QStringLiteral("编辑患者信息"), this);
    m_headerLabel = header;
    QFont headerFont = header->font();
    headerFont.setPointSize(13);
    headerFont.setBold(true);
    header->setFont(headerFont);
    layout->addWidget(header);

    auto* form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setVerticalSpacing(10);
    form->setHorizontalSpacing(12);

    m_idEdit = new QLineEdit(this);
    m_idEdit->setObjectName(QStringLiteral("patientIdEdit"));
    m_idEdit->setPlaceholderText(QStringLiteral("留空自动生成 32 位编号"));

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setObjectName(QStringLiteral("patientNameEdit"));
    m_nameEdit->setMaxLength(30);

    m_idCardEdit = new QLineEdit(this);
    m_idCardEdit->setObjectName(QStringLiteral("patientIdCardEdit"));
    m_idCardEdit->setPlaceholderText(QStringLiteral("18 位身份证号"));
    m_idCardEdit->setMaxLength(18);
    m_idCardEdit->setValidator(new QRegularExpressionValidator(
            QRegularExpression(QStringLiteral("^(\\d{0,17}[\\dXx]?)$")), m_idCardEdit));

    m_sexCombo = new QComboBox(this);
    m_sexCombo->addItem(QStringLiteral("男"), PatientTableModel::Male);
    m_sexCombo->addItem(QStringLiteral("女"), PatientTableModel::Female);

    m_dobEdit = new QDateEdit(this);
    m_dobEdit->setCalendarPopup(true);
    m_dobEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_dobEdit->setDateRange(QDate(1900, 1, 1), QDate::currentDate());
    m_dobEdit->setDate(QDate(2000, 1, 1));

    m_ageSpin = new QSpinBox(this);
    m_ageSpin->setRange(0, 150);
    m_ageSpin->setReadOnly(true);
    m_ageSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_ageSpin->setToolTip(QStringLiteral("年龄由出生日期自动计算"));

    m_heightSpin = new QDoubleSpinBox(this);
    m_heightSpin->setRange(0.0, 300.0);
    m_heightSpin->setDecimals(1);
    m_heightSpin->setSingleStep(0.5);
    m_heightSpin->setSuffix(QStringLiteral(" cm"));

    m_weightSpin = new QDoubleSpinBox(this);
    m_weightSpin->setRange(0.0, 500.0);
    m_weightSpin->setDecimals(1);
    m_weightSpin->setSingleStep(0.5);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));

    m_mobileEdit = new QLineEdit(this);
    m_mobileEdit->setObjectName(QStringLiteral("patientMobileEdit"));
    m_mobileEdit->setPlaceholderText(QStringLiteral("11 位手机号"));
    m_mobileEdit->setMaxLength(11);
    m_mobileEdit->setValidator(new QRegularExpressionValidator(
            QRegularExpression(QStringLiteral("^1[3-9]\\d{0,9}$")), m_mobileEdit));

    form->addRow(QStringLiteral("ID："), m_idEdit);
    form->addRow(QStringLiteral("姓名："), m_nameEdit);
    form->addRow(QStringLiteral("身份证："), m_idCardEdit);
    form->addRow(QStringLiteral("性别："), m_sexCombo);
    form->addRow(QStringLiteral("出生日期："), m_dobEdit);
    form->addRow(QStringLiteral("年龄："), m_ageSpin);
    form->addRow(QStringLiteral("身高："), m_heightSpin);
    form->addRow(QStringLiteral("体重："), m_weightSpin);
    form->addRow(QStringLiteral("手机号："), m_mobileEdit);
    layout->addLayout(form);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setObjectName(QStringLiteral("patientDialogError"));
    m_errorLabel->setWordWrap(true);
    m_errorLabel->setStyleSheet(QStringLiteral("color:#c62828;font-size:12px;"));
    m_errorLabel->hide();
    layout->addWidget(m_errorLabel);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("保存"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &PatientEditDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &PatientEditDialog::reject);
    connect(m_dobEdit, &QDateEdit::dateChanged, this, &PatientEditDialog::updateAge);

    setAddMode(true);
    updateAge();
}

void PatientEditDialog::setAddMode(bool add)
{
    m_addMode = add;
    setWindowTitle(add ? QStringLiteral("添加患者信息") : QStringLiteral("编辑患者信息"));
    if (m_headerLabel != nullptr)
        m_headerLabel->setText(add ? QStringLiteral("添加患者信息") : QStringLiteral("编辑患者信息"));
    m_idEdit->setReadOnly(!add);
    m_idEdit->setStyleSheet(add ? QString() : QStringLiteral("background:#f1f3f6;color:#6b7785;"));

    if (add) {
        m_idEdit->clear();
        m_idEdit->setPlaceholderText(QStringLiteral("留空自动生成 32 位编号"));
    } else {
        m_idEdit->setPlaceholderText(QString());
    }
    m_nameEdit->setFocus();
}

void PatientEditDialog::setRecord(const PatientRecord& record)
{
    m_record = record;
    m_idEdit->setText(record.id);
    m_nameEdit->setText(record.name);
    m_idCardEdit->setText(record.idCard);
    m_sexCombo->setCurrentIndex(m_sexCombo->findData(record.sex) >= 0
                                        ? m_sexCombo->findData(record.sex)
                                        : 0);
    m_dobEdit->setDate(record.dob.isValid() ? record.dob : QDate(2000, 1, 1));
    m_heightSpin->setValue(record.height);
    m_weightSpin->setValue(record.weight);
    m_mobileEdit->setText(record.mobile);
    updateAge();
}

void PatientEditDialog::updateAge()
{
    m_ageSpin->setValue(PatientTableModel::calculateAge(m_dobEdit->date()));
}

void PatientEditDialog::showError(const QString& message, QWidget* focusTarget)
{
    m_errorLabel->setText(message);
    m_errorLabel->show();
    if (focusTarget != nullptr)
        focusTarget->setFocus();
}

void PatientEditDialog::accept()
{
    PatientRecord record;
    record.id = m_idEdit->text().trimmed();
    record.name = m_nameEdit->text().trimmed();
    record.idCard = m_idCardEdit->text().trimmed();
    record.sex = m_sexCombo->currentData().toInt();
    record.dob = m_dobEdit->date();
    record.age = PatientTableModel::calculateAge(record.dob);
    record.height = m_heightSpin->value();
    record.weight = m_weightSpin->value();
    record.mobile = m_mobileEdit->text().trimmed();
    record.created = m_record.created;

    QString error;
    if (!PatientTableModel::validate(record, &error)) {
        // 把校验失败落到对应输入框，顺手把焦点也挪过去
        if (error.contains(QStringLiteral("姓名")))
            showError(error, m_nameEdit);
        else if (error.contains(QStringLiteral("身份证")))
            showError(error, m_idCardEdit);
        else if (error.contains(QStringLiteral("出生日期")))
            showError(error, m_dobEdit);
        else if (error.contains(QStringLiteral("身高")))
            showError(error, m_heightSpin);
        else if (error.contains(QStringLiteral("体重")))
            showError(error, m_weightSpin);
        else if (error.contains(QStringLiteral("手机号")))
            showError(error, m_mobileEdit);
        else
            showError(error);
        return;
    }

    m_errorLabel->hide();
    m_record = record;
    QDialog::accept();
}
