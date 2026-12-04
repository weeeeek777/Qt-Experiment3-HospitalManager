#pragma once

#include "model/PatientTableModel.h"

#include <QDialog>

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QSpinBox;

/**
 * 患者信息编辑对话框（对应“添加”和“修改”两个入口）。
 *
 * 校验逻辑不在这里重复实现，而是直接调用 PatientTableModel::validate()，
 * 保证“界面校验”和“Model 校验”始终是同一套规则。
 */
class PatientEditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PatientEditDialog(QWidget* parent = nullptr);

    /** true = 新增（ID 可填写），false = 修改（ID 只读）。 */
    void setAddMode(bool add);
    bool isAddMode() const { return m_addMode; }

    void setRecord(const PatientRecord& record);
    PatientRecord record() const { return m_record; }

protected:
    void accept() override;

private:
    void setupUi();
    void updateAge();
    void showError(const QString& message, QWidget* focusTarget = nullptr);

    bool m_addMode = true;
    PatientRecord m_record;

    QLabel* m_headerLabel = nullptr;
    QLineEdit* m_idEdit = nullptr;
    QLineEdit* m_nameEdit = nullptr;
    QLineEdit* m_idCardEdit = nullptr;
    QComboBox* m_sexCombo = nullptr;
    QDateEdit* m_dobEdit = nullptr;
    QSpinBox* m_ageSpin = nullptr;
    QDoubleSpinBox* m_heightSpin = nullptr;
    QDoubleSpinBox* m_weightSpin = nullptr;
    QLineEdit* m_mobileEdit = nullptr;
    QLabel* m_errorLabel = nullptr;
};
