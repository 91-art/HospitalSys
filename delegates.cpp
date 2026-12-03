#include "delegates.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPainter>

SexDelegate::SexDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QWidget *SexDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                   const QModelIndex &) const
{
    auto *box = new QComboBox(parent);
    box->addItem(QStringLiteral("男"), 1);
    box->addItem(QStringLiteral("女"), 0);
    return box;
}

void SexDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    auto *box = qobject_cast<QComboBox *>(editor);
    if (!box)
        return;
    const int value = index.data(Qt::EditRole).toInt();
    box->setCurrentIndex(box->findData(value));
}

void SexDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                               const QModelIndex &index) const
{
    auto *box = qobject_cast<QComboBox *>(editor);
    if (!box)
        return;
    model->setData(index, box->currentData().toInt(), Qt::EditRole);
}

void SexDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                        const QModelIndex &index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    const int value = index.data(Qt::EditRole).toInt();
    opt.text = (value == 1) ? QStringLiteral("男") : QStringLiteral("女");
    opt.displayAlignment = Qt::AlignCenter;
    opt.widget->style()->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);
}

NumberDelegate::NumberDelegate(double min, double max, QObject *parent)
    : QStyledItemDelegate(parent), m_min(min), m_max(max)
{
}

QWidget *NumberDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                      const QModelIndex &) const
{
    auto *spin = new QDoubleSpinBox(parent);
    spin->setRange(m_min, m_max);
    spin->setDecimals(1);
    spin->setFrame(false);
    return spin;
}

void NumberDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    auto *spin = qobject_cast<QDoubleSpinBox *>(editor);
    if (!spin)
        return;
    spin->setValue(index.data(Qt::EditRole).toDouble());
}

void NumberDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                                  const QModelIndex &index) const
{
    auto *spin = qobject_cast<QDoubleSpinBox *>(editor);
    if (!spin)
        return;
    spin->interpretText();
    model->setData(index, spin->value(), Qt::EditRole);
}
