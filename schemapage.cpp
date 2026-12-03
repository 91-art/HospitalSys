#include "schemapage.h"
#include "dbmanager.h"

#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSqlQuery>
#include <QTreeWidget>
#include <QVBoxLayout>

SchemaPage::SchemaPage(QWidget *parent)
    : QWidget(parent)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 12);
    root->setSpacing(8);

    auto *bar = new QHBoxLayout;
    m_info = new QLabel(this);
    m_info->setStyleSheet("color:#444444;");
    auto *btnRefresh = new QPushButton(QStringLiteral("刷  新"), this);
    btnRefresh->setMinimumSize(84, 30);
    bar->addWidget(m_info);
    bar->addStretch();
    bar->addWidget(btnRefresh);
    root->addLayout(bar);

    m_tree = new QTreeWidget(this);
    m_tree->setColumnCount(4);
    m_tree->setHeaderLabels({QStringLiteral("对象 / 字段"),
                             QStringLiteral("类型"),
                             QStringLiteral("约束"),
                             QStringLiteral("说明")});
    m_tree->setAlternatingRowColors(true);
    m_tree->setColumnWidth(0, 220);
    m_tree->setColumnWidth(1, 120);
    m_tree->setColumnWidth(2, 120);
    root->addWidget(m_tree, 1);

    connect(btnRefresh, &QPushButton::clicked, this, &SchemaPage::reload);

    reload();
}

void SchemaPage::reload()
{
    m_tree->clear();

    const QString path = DatabaseManager::instance().filePath();
    m_info->setText(QStringLiteral("数据库：%1（SQLite，%2 KB）　　共 %3 张表")
                        .arg(QFileInfo(path).fileName())
                        .arg(QFileInfo(path).size() / 1024)
                        .arg(DatabaseManager::instance().tableCount()));

    QSqlQuery tables(DatabaseManager::instance().db());
    tables.exec("SELECT name FROM sqlite_master WHERE type='table'"
                " AND name NOT LIKE 'sqlite_%' ORDER BY name");

    QStringList names;
    while (tables.next())
        names << tables.value(0).toString();

    for (const QString &table : names) {
        QSqlQuery count(DatabaseManager::instance().db());
        count.exec(QStringLiteral("SELECT COUNT(*) FROM \"%1\"").arg(table));
        const int rows = (count.next()) ? count.value(0).toInt() : 0;

        auto *root = new QTreeWidgetItem(m_tree);
        root->setText(0, table);
        root->setText(1, QStringLiteral("TABLE"));
        root->setText(3, QStringLiteral("%1 行记录").arg(rows));
        QFont f = root->font(0);
        f.setBold(true);
        root->setFont(0, f);
        root->setExpanded(true);

        QSqlQuery info(DatabaseManager::instance().db());
        info.exec(QStringLiteral("PRAGMA table_info(\"%1\")").arg(table));
        while (info.next()) {
            const QString name    = info.value("name").toString();
            const QString type    = info.value("type").toString();
            const int     notNull = info.value("notnull").toInt();
            const int     pk      = info.value("pk").toInt();

            auto *item = new QTreeWidgetItem(root);
            item->setText(0, "    " + name);
            item->setText(1, type.isEmpty() ? QStringLiteral("TEXT") : type);
            QStringList cons;
            if (pk)
                cons << QStringLiteral("PRIMARY KEY");
            if (notNull)
                cons << QStringLiteral("NOT NULL");
            item->setText(2, cons.join(' '));
            if (name == "ID")
                item->setText(3, QStringLiteral("主键，自增"));
            else if (name.endsWith("_ID"))
                item->setText(3, QStringLiteral("外键"));
        }
    }
}
