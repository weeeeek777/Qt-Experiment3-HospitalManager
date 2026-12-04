#pragma once

#include "model/DoctorTableModel.h"

#include <QDialog>

class QComboBox;
class QLabel;
class QLineEdit;

/** 医生信息编辑对话框：科室用下拉框选择，避免手工输入无效外键。 */
class DoctorEditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DoctorEditDialog(QWidget* parent = nullptr);

    void setAddMode(bool add);
    void setRecord(const DoctorRecord& record);
    DoctorRecord record() const { return m_record; }

    /** 载入科室下拉项；返回科室数量，0 表示还没有科室可选。 */
    int loadDepartments();

protected:
    void accept() override;

private:
    void showError(const QString& message, QWidget* focusTarget = nullptr);

    bool m_addMode = true;
    DoctorRecord m_record;

    QLineEdit* m_employeeNoEdit = nullptr;
    QLineEdit* m_nameEdit = nullptr;
    QComboBox* m_departmentCombo = nullptr;
    QLabel* m_errorLabel = nullptr;
};
