#pragma once

#include "model/DepartmentTableModel.h"

#include <QDialog>

class QLabel;
class QLineEdit;

/** 科室信息编辑对话框（只有名称一个字段）。 */
class DepartmentEditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DepartmentEditDialog(QWidget* parent = nullptr);

    void setAddMode(bool add);
    void setRecord(const DepartmentRecord& record);
    DepartmentRecord record() const { return m_record; }

protected:
    void accept() override;

private:
    bool m_addMode = true;
    DepartmentRecord m_record;
    QLineEdit* m_nameEdit = nullptr;
    QLabel* m_errorLabel = nullptr;
};
