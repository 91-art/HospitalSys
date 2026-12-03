#include "querypage.h"
#include "dbmanager.h"

#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QTableView>
#include <QVBoxLayout>
#include <QVariant>

QueryPage::QueryPage(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    onQuery();
}

void QueryPage::setupUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 12);
    root->setSpacing(8);

    auto *cond = new QGridLayout;
    cond->setHorizontalSpacing(10);
    cond->setVerticalSpacing(8);

    m_name = new QLineEdit(this);
    m_name->setPlaceholderText(QStringLiteral("支持模糊匹配"));
    m_name->setMinimumHeight(28);

    m_sex = new QComboBox(this);
    m_sex->addItem(QStringLiteral("全部"), -1);
    m_sex->addItem(QStringLiteral("男"), 1);
    m_sex->addItem(QStringLiteral("女"), 0);
    m_sex->setMinimumHeight(28);

    m_ageFrom = new QSpinBox(this);
    m_ageTo   = new QSpinBox(this);
    for (QSpinBox *s : {m_ageFrom, m_ageTo}) {
        s->setRange(0, 130);
        s->setMinimumHeight(28);
    }
    m_ageFrom->setValue(0);
    m_ageTo->setValue(130);

    m_phone = new QLineEdit(this);
    m_phone->setPlaceholderText(QStringLiteral("模糊匹配手机号"));
    m_phone->setMinimumHeight(28);

    cond->addWidget(new QLabel(QStringLiteral("姓名：")), 0, 0);
    cond->addWidget(m_name, 0, 1);
    cond->addWidget(new QLabel(QStringLiteral("性别：")), 0, 2);
    cond->addWidget(m_sex, 0, 3);
    cond->addWidget(new QLabel(QStringLiteral("年龄：")), 0, 4);
    auto *ageBox = new QHBoxLayout;
    ageBox->addWidget(m_ageFrom);
    ageBox->addWidget(new QLabel(QStringLiteral("~")));
    ageBox->addWidget(m_ageTo);
    cond->addLayout(ageBox, 0, 5);
    cond->addWidget(new QLabel(QStringLiteral("手机号：")), 0, 6);
    cond->addWidget(m_phone, 0, 7);

    auto *btnQuery = new QPushButton(QStringLiteral("查  询"), this);
    auto *btnReset = new QPushButton(QStringLiteral("重置条件"), this);
    btnQuery->setMinimumSize(84, 30);
    btnReset->setMinimumSize(90, 30);
    cond->addWidget(btnQuery, 0, 8);
    cond->addWidget(btnReset, 0, 9);
    cond->setColumnStretch(1, 2);
    cond->setColumnStretch(7, 2);
    root->addLayout(cond);

    m_sql = new QLabel(this);
    m_sql->setWordWrap(true);
    m_sql->setStyleSheet("color:#6A6A6A; background:#F5F5F5; border:1px solid #E0E0E0;"
                         " padding:4px 6px; font-family:Consolas,monospace; font-size:11px;");
    root->addWidget(m_sql);

    m_model = new QSqlQueryModel(this);
    m_view  = new QTableView(this);
    m_view->setModel(m_model);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setAlternatingRowColors(true);
    m_view->verticalHeader()->setVisible(false);
    m_view->verticalHeader()->setDefaultSectionSize(26);
    m_view->horizontalHeader()->setHighlightSections(false);
    m_view->horizontalHeader()->setStretchLastSection(true);
    root->addWidget(m_view, 1);

    m_state = new QLabel(this);
    m_state->setStyleSheet("color:#555555;");
    root->addWidget(m_state);

    connect(btnQuery, &QPushButton::clicked, this, &QueryPage::onQuery);
    connect(btnReset, &QPushButton::clicked, this, &QueryPage::onReset);
    connect(m_name, &QLineEdit::returnPressed, this, &QueryPage::onQuery);
    connect(m_phone, &QLineEdit::returnPressed, this, &QueryPage::onQuery);
}

void QueryPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    onQuery();          // 切回本页时重新查询，避免显示旧结果
}

void QueryPage::onReset()
{
    m_name->clear();
    m_phone->clear();
    m_sex->setCurrentIndex(0);
    m_ageFrom->setValue(0);
    m_ageTo->setValue(130);
    onQuery();
}

void QueryPage::onQuery()
{
    QString sql = QStringLiteral(
        "SELECT p.ID AS 编号, p.NAME AS 姓名,"
        " CASE p.SEX WHEN 1 THEN '男' ELSE '女' END AS 性别,"
        " p.AGE AS 年龄, p.DOB AS 出生日期, p.ID_CARD AS 身份证号,"
        " p.MOBILEPHONE AS 手机号, p.HEIGHT AS 身高, p.WEIGHT AS 体重,"
        " p.CREATEDTIMESTAMP AS 建档日期"
        " FROM Patient p WHERE 1 = 1");

    QVariantList params;
    QStringList shown;   // 仅用于界面回显，真正执行仍走绑定参数

    const QString name = m_name->text().trimmed();
    if (!name.isEmpty()) {
        sql += " AND p.NAME LIKE ?";
        params << QString("%%1%").arg(name);
        shown << QString("'%%1%'").arg(name);
    }
    if (m_sex->currentData().toInt() >= 0) {
        sql += " AND p.SEX = ?";
        params << m_sex->currentData().toInt();
        shown << QString::number(m_sex->currentData().toInt());
    }
    if (m_ageFrom->value() > 0) {
        sql += " AND p.AGE >= ?";
        params << m_ageFrom->value();
        shown << QString::number(m_ageFrom->value());
    }
    if (m_ageTo->value() < 130) {
        sql += " AND p.AGE <= ?";
        params << m_ageTo->value();
        shown << QString::number(m_ageTo->value());
    }
    const QString phone = m_phone->text().trimmed();
    if (!phone.isEmpty()) {
        sql += " AND p.MOBILEPHONE LIKE ?";
        params << QString("%%1%").arg(phone);
        shown << QString("'%%1%'").arg(phone);
    }
    sql += " ORDER BY p.ID";

    QSqlQuery query(DatabaseManager::instance().db());
    query.prepare(sql);
    for (const QVariant &v : params)
        query.addBindValue(v);

    if (!query.exec()) {
        m_state->setText(QStringLiteral("查询失败：%1").arg(query.lastError().text()));
        m_state->setStyleSheet("color:#C00000;");
        return;
    }

    m_model->setQuery(std::move(query));

    const int widths[] = {60, 90, 60, 60, 100, 172, 120, 70, 70, 100};
    for (int c = 0; c < 10 && c < m_model->columnCount(); ++c)
        m_view->setColumnWidth(c, widths[c]);

    QString display = sql;
    for (const QString &v : shown)
        display.replace(display.indexOf('?'), 1, v);
    m_sql->setText(QStringLiteral("SQL：%1").arg(display));

    const int rows = m_model->rowCount();
    if (rows == 0) {
        m_state->setText(QStringLiteral("没有符合条件的记录，请调整查询条件。"));
        m_state->setStyleSheet("color:#C00000;");
    } else {
        m_state->setText(QStringLiteral("查询成功，共返回 %1 条记录。").arg(rows));
        m_state->setStyleSheet("color:#1F6E3A;");
    }
}
