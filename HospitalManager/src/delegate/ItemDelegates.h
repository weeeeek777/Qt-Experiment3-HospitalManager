#pragma once

#include <QStyledItemDelegate>

/**
 * 自定义代理集合。
 *
 * 实验要求“掌握TableView等视图组件的使用，会使用自定义代理完成数据的编辑功能”，
 * 这里按数据类型拆成几个小代理，分别负责：
 *   SexDelegate      —— 性别列用下拉框（男/女），并且禁止手工乱输
 *   DateDelegate     —— 出生日期用带日历的 QDateEdit，限制不超过今天
 *   IntegerDelegate  —— 整数列用 QSpinBox 限制范围
 *   DoubleDelegate   —— 实数列（身高/体重）用 QDoubleSpinBox 限制范围与小数位
 *   RegexDelegate    —— 手机号等有格式要求的文本列，编辑器带正则校验
 *   ReadOnlyDelegate —— 主键、年龄、创建时间等只允许查看的列
 */

class SexDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit SexDelegate(QObject* parent = nullptr);

    QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem& option,
                          const QModelIndex& index) const override;
    void setEditorData(QWidget* editor, const QModelIndex& index) const override;
    void setModelData(QWidget* editor, QAbstractItemModel* model,
                      const QModelIndex& index) const override;
};

class DateDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit DateDelegate(QObject* parent = nullptr);

    QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem& option,
                          const QModelIndex& index) const override;
    void setEditorData(QWidget* editor, const QModelIndex& index) const override;
    void setModelData(QWidget* editor, QAbstractItemModel* model,
                      const QModelIndex& index) const override;
};

class IntegerDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    IntegerDelegate(int minimum, int maximum, QObject* parent = nullptr);

    QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem& option,
                          const QModelIndex& index) const override;
    void setEditorData(QWidget* editor, const QModelIndex& index) const override;
    void setModelData(QWidget* editor, QAbstractItemModel* model,
                      const QModelIndex& index) const override;

private:
    int m_minimum;
    int m_maximum;
};

class DoubleDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    DoubleDelegate(double minimum, double maximum, int decimals, QObject* parent = nullptr);

    QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem& option,
                          const QModelIndex& index) const override;
    void setEditorData(QWidget* editor, const QModelIndex& index) const override;
    void setModelData(QWidget* editor, QAbstractItemModel* model,
                      const QModelIndex& index) const override;

private:
    double m_minimum;
    double m_maximum;
    int m_decimals;
};

/** 文本列编辑器，带可选的正则校验（例如手机号 1[3-9]\d{9}）。 */
class RegexDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    RegexDelegate(const QString& pattern, const QString& hint, QObject* parent = nullptr);

    QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem& option,
                          const QModelIndex& index) const override;
    void setEditorData(QWidget* editor, const QModelIndex& index) const override;
    void setModelData(QWidget* editor, QAbstractItemModel* model,
                      const QModelIndex& index) const override;

private:
    QString m_pattern;
    QString m_hint;
};

/** 只读列：不创建编辑器，双击也不会进入编辑状态。 */
class ReadOnlyDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit ReadOnlyDelegate(QObject* parent = nullptr);

    QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem& option,
                          const QModelIndex& index) const override;
};
