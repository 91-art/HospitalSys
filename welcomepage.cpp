#include "welcomepage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

WelcomePage::WelcomePage(QWidget *parent)
    : QWidget(parent)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(40, 30, 40, 24);

    auto *title = new QLabel(QStringLiteral("医院诊疗系统"), this);
    QFont tf = title->font();
    tf.setPointSize(24);
    tf.setBold(true);
    title->setFont(tf);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("color:#1B4F72;");

    auto *sub = new QLabel(QStringLiteral("门诊患者信息管理平台　·　Department / Doctor / Patient"), this);
    sub->setAlignment(Qt::AlignCenter);
    sub->setStyleSheet("color:#7A7A7A; font-size:12px;");

    root->addStretch(2);
    root->addWidget(title);
    root->addSpacing(6);
    root->addWidget(sub);
    root->addSpacing(38);

    auto *row = new QHBoxLayout;
    row->setSpacing(26);
    row->addStretch();
    row->addWidget(createEntry(QStringLiteral("科室管理"), QStringLiteral("维护科室基础数据"), 3));
    row->addWidget(createEntry(QStringLiteral("医生管理"), QStringLiteral("医生与所属科室"), 2));
    row->addWidget(createEntry(QStringLiteral("患者管理"), QStringLiteral("建档 / 查询 / 修改"), 1));
    row->addStretch();
    root->addLayout(row);

    root->addStretch(3);

    auto *dev = new QLabel(QStringLiteral("开发者：林怡曼　　学号：2024414290420　　班级：24 软件 4 班"), this);
    dev->setAlignment(Qt::AlignCenter);
    dev->setStyleSheet("color:#5D6D7E; font-size:12px;"
                       " border-top:1px solid #E5E5E5; padding-top:10px;");
    root->addWidget(dev);
}

QWidget *WelcomePage::createEntry(const QString &title, const QString &desc, int pageIndex)
{
    auto *btn = new QPushButton(title, this);
    btn->setMinimumSize(172, 96);
    btn->setCursor(Qt::PointingHandCursor);
    QFont f = btn->font();
    f.setPointSize(14);
    f.setBold(true);
    btn->setFont(f);
    btn->setStyleSheet(
        "QPushButton{background:#F4F8FB; border:1px solid #B8CCE0; border-radius:4px; color:#1B4F72;}"
        "QPushButton:hover{background:#E4EFF8; border-color:#5B9BD5;}"
        "QPushButton:pressed{background:#D3E3F3;}");
    btn->setToolTip(desc);
    connect(btn, &QPushButton::clicked, this, [this, pageIndex] { emit navigateTo(pageIndex); });
    return btn;
}
