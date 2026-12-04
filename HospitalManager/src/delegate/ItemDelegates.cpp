#include "delegate/ItemDelegates.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSpinBox>

// ===========================================================================
// SexDelegate
// ===========================================================================
SexDelegate::SexDelegate(QObject* parent)
        : QStyledItemDelegate(parent)
{
}

QWidget* SexDelegate::createEditor(QWidget* parent, const QStyleOptionViewItem& option,
                                   const QModelIndex& index) const
{
    Q_UNUSED(option)
    Q_UNUSED(index)
    auto* editor = new QComboBox(parent);
    editor->addItem(QStringLiteral("男"), 1);
    editor->addItem(QStringLiteral("女"), 2);
    return editor;
}

void SexDelegate::setEditorData(QWidget* editor, const QModelIndex& index) const
{
    auto* combo = qobject_cast<QComboBox*>(editor);
    if (combo == nullptr)
        return;
    const int sex = index.data(Qt::EditRole).toInt();
    const int at = combo->findData(sex);
    combo->setCurrentIndex(at >= 0 ? at : 0);
}

void SexDelegate::setModelData(QWidget* editor, QAbstractItemModel* model,
                               const QModelIndex& index) const
{
    auto* combo = qobject_cast<QComboBox*>(editor);
    if (combo == nullptr)
        return;
    model->setData(index, combo->currentData().toInt(), Qt::EditRole);
}

// ===========================================================================
// DateDelegate
// ===========================================================================
DateDelegate::DateDelegate(QObject* parent)
        : QStyledItemDelegate(parent)
{
}

QWidget* DateDelegate::createEditor(QWidget* parent, const QStyleOptionViewItem& option,
                                    const QModelIndex& index) const
{
    Q_UNUSED(option)
    Q_UNUSED(index)
    auto* editor = new QDateEdit(parent);
    editor->setCalendarPopup(true);
    editor->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    editor->setDateRange(QDate(1900, 1, 1), QDate::currentDate());
    return editor;
}

void DateDelegate::setEditorData(QWidget* editor, const QModelIndex& index) const
{
    auto* dateEdit = qobject_cast<QDateEdit*>(editor);
    if (dateEdit == nullptr)
        return;
    const QDate date = index.data(Qt::EditRole).toDate();
    dateEdit->setDate(date.isValid() ? date : QDate(2000, 1, 1));
}

void DateDelegate::setModelData(QWidget* editor, QAbstractItemModel* model,
                                const QModelIndex& index) const
{
    auto* dateEdit = qobject_cast<QDateEdit*>(editor);
    if (dateEdit == nullptr)
        return;
    model->setData(index, dateEdit->date(), Qt::EditRole);
}

// ===========================================================================
// IntegerDelegate
// ===========================================================================
IntegerDelegate::IntegerDelegate(int minimum, int maximum, QObject* parent)
        : QStyledItemDelegate(parent), m_minimum(minimum), m_maximum(maximum)
{
}

QWidget* IntegerDelegate::createEditor(QWidget* parent, const QStyleOptionViewItem& option,
                                       const QModelIndex& index) const
{
    Q_UNUSED(option)
    Q_UNUSED(index)
    auto* editor = new QSpinBox(parent);
    editor->setRange(m_minimum, m_maximum);
    return editor;
}

void IntegerDelegate::setEditorData(QWidget* editor, const QModelIndex& index) const
{
    if (auto* spin = qobject_cast<QSpinBox*>(editor))
        spin->setValue(index.data(Qt::EditRole).toInt());
}

void IntegerDelegate::setModelData(QWidget* editor, QAbstractItemModel* model,
                                   const QModelIndex& index) const
{
    if (auto* spin = qobject_cast<QSpinBox*>(editor)) {
        spin->interpretText();
        model->setData(index, spin->value(), Qt::EditRole);
    }
}

// ===========================================================================
// DoubleDelegate
// ===========================================================================
DoubleDelegate::DoubleDelegate(double minimum, double maximum, int decimals, QObject* parent)
        : QStyledItemDelegate(parent), m_minimum(minimum), m_maximum(maximum), m_decimals(decimals)
{
}

QWidget* DoubleDelegate::createEditor(QWidget* parent, const QStyleOptionViewItem& option,
                                      const QModelIndex& index) const
{
    Q_UNUSED(option)
    Q_UNUSED(index)
    auto* editor = new QDoubleSpinBox(parent);
    editor->setRange(m_minimum, m_maximum);
    editor->setDecimals(m_decimals);
    editor->setSingleStep(0.1);
    return editor;
}

void DoubleDelegate::setEditorData(QWidget* editor, const QModelIndex& index) const
{
    if (auto* spin = qobject_cast<QDoubleSpinBox*>(editor))
        spin->setValue(index.data(Qt::EditRole).toDouble());
}

void DoubleDelegate::setModelData(QWidget* editor, QAbstractItemModel* model,
                                  const QModelIndex& index) const
{
    if (auto* spin = qobject_cast<QDoubleSpinBox*>(editor)) {
        spin->interpretText();
        model->setData(index, spin->value(), Qt::EditRole);
    }
}

// ===========================================================================
// RegexDelegate
// ===========================================================================
RegexDelegate::RegexDelegate(const QString& pattern, const QString& hint, QObject* parent)
        : QStyledItemDelegate(parent), m_pattern(pattern), m_hint(hint)
{
}

QWidget* RegexDelegate::createEditor(QWidget* parent, const QStyleOptionViewItem& option,
                                     const QModelIndex& index) const
{
    Q_UNUSED(option)
    Q_UNUSED(index)
    auto* editor = new QLineEdit(parent);
    editor->setPlaceholderText(m_hint);
    if (!m_pattern.isEmpty())
        editor->setValidator(new QRegularExpressionValidator(QRegularExpression(m_pattern), editor));
    return editor;
}

void RegexDelegate::setEditorData(QWidget* editor, const QModelIndex& index) const
{
    if (auto* line = qobject_cast<QLineEdit*>(editor))
        line->setText(index.data(Qt::EditRole).toString());
}

void RegexDelegate::setModelData(QWidget* editor, QAbstractItemModel* model,
                                 const QModelIndex& index) const
{
    if (auto* line = qobject_cast<QLineEdit*>(editor))
        model->setData(index, line->text().trimmed(), Qt::EditRole);
}

// ===========================================================================
// ReadOnlyDelegate
// ===========================================================================
ReadOnlyDelegate::ReadOnlyDelegate(QObject* parent)
        : QStyledItemDelegate(parent)
{
}

QWidget* ReadOnlyDelegate::createEditor(QWidget* parent, const QStyleOptionViewItem& option,
                                        const QModelIndex& index) const
{
    Q_UNUSED(parent)
    Q_UNUSED(option)
    Q_UNUSED(index)
    return nullptr;  // 不提供编辑器
}
