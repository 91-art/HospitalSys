#include "historypage.h"
#include "dbmanager.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QTableView>
#include <QVBoxLayout>

HistoryPage::HistoryPage(QWidget *parent)
    : QWidget(parent)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 12);
    root->setSpacing(8);

    auto *bar = new QHBoxLayout;
    auto *hint = new QLabel(QStringLiteral("每次登录、增删改都会写入 History 表，便于追溯操作来源"), this);
    hint->setStyleSheet("color:#666666;");
    auto *btnRefresh = new QPushButton(QStringLiteral("刷  新"), this);
    btnRefresh->setMinimumSize(84, 30);
    bar->addWidget(hint);
    bar->addStretch();
    bar->addWidget(btnRefresh);
    root->addLayout(bar);

    m_model = new QSqlQueryModel(this);
    m_view  = new QTableView(this);
    m_view->setModel(m_model);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setAlternatingRowColors(true);
    m_view->verticalHeader()->setVisible(false);
    m_view->verticalHeader()->setDefaultSectionSize(26);
    m_view->horizontalHeader()->setHighlightSections(false);
    root->addWidget(m_view, 1);

    m_count = new QLabel(this);
    m_count->setStyleSheet("color:#555555;");
    root->addWidget(m_count);

    connect(btnRefresh, &QPushButton::clicked, this, &HistoryPage::reload);

    reload();
}

void HistoryPage::reload()
{
    QSqlQuery q(DatabaseManager::instance().db());
    q.exec(QStringLiteral(
        "SELECT h.ID AS 序号, IFNULL(u.FULLNAME, '未知用户') AS 操作人,"
        " u.USERNAME AS 账号, h.EVENT AS 操作内容, h.TIMESTAMP AS 操作时间"
        " FROM History h LEFT JOIN User u ON u.ID = h.USER_ID"
        " ORDER BY h.ID DESC"));
    m_model->setQuery(std::move(q));

    // setQuery 之后列会重建，这里重新指定宽度与伸缩模式
    m_view->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    m_view->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_view->setColumnWidth(0, 60);
    m_view->setColumnWidth(1, 110);
    m_view->setColumnWidth(2, 100);
    m_view->setColumnWidth(4, 165);
    m_count->setText(QStringLiteral("共 %1 条操作记录").arg(m_model->rowCount()));
}
