#include "departmentpage.h"
#include "dbmanager.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>

DepartmentPage::DepartmentPage(int userId, QWidget *parent)
    : QWidget(parent), m_userId(userId)
{
    setupUi();
}

void DepartmentPage::setupUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 12);
    root->setSpacing(8);

    auto *bar = new QHBoxLayout;
    auto *hint = new QLabel(QStringLiteral("科室是医生与患者归属的基础数据，被医生引用时不允许删除"), this);
    hint->setStyleSheet("color:#666666;");
    auto *btnAdd  = new QPushButton(QStringLiteral("添加科室"), this);
    auto *btnEdit = new QPushButton(QStringLiteral("修改科室"), this);
    auto *btnDel  = new QPushButton(QStringLiteral("删除科室"), this);
    for (QPushButton *b : {btnAdd, btnEdit, btnDel})
        b->setMinimumSize(90, 30);

    bar->addWidget(hint);
    bar->addStretch();
    bar->addWidget(btnAdd);
    bar->addWidget(btnEdit);
    bar->addWidget(btnDel);
    root->addLayout(bar);

    m_model = new QSqlTableModel(this, DatabaseManager::instance().db());
    m_model->setTable("Department");
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->setHeaderData(m_model->fieldIndex("ID"), Qt::Horizontal, QStringLiteral("科室编号"));
    m_model->setHeaderData(m_model->fieldIndex("NAME"), Qt::Horizontal, QStringLiteral("科室名称"));

    m_view = new QTableView(this);
    m_view->setModel(m_model);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setAlternatingRowColors(true);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->verticalHeader()->setVisible(false);
    m_view->verticalHeader()->setDefaultSectionSize(30);
    m_view->horizontalHeader()->setHighlightSections(false);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->setColumnHidden(m_model->fieldIndex("ID"), true);
    root->addWidget(m_view, 1);

    m_count = new QLabel(this);
    m_count->setStyleSheet("color:#555555;");
    root->addWidget(m_count);

    connect(btnAdd,  &QPushButton::clicked, this, &DepartmentPage::onAdd);
    connect(btnEdit, &QPushButton::clicked, this, &DepartmentPage::onEdit);
    connect(btnDel,  &QPushButton::clicked, this, &DepartmentPage::onDelete);

    reload();
}

void DepartmentPage::reload()
{
    m_model->select();
    m_view->setColumnWidth(m_model->fieldIndex("NAME"), 200);
    m_count->setText(QStringLiteral("共 %1 个科室").arg(m_model->rowCount()));
}

void DepartmentPage::onAdd()
{
    bool ok = false;
    const QString name = QInputDialog::getText(this, QStringLiteral("添加科室"),
                                               QStringLiteral("科室名称："),
                                               QLineEdit::Normal, QString(), &ok)
                             .trimmed();
    if (!ok || name.isEmpty())
        return;

    QSqlQuery q(DatabaseManager::instance().db());
    q.prepare("INSERT INTO Department(NAME) VALUES(?)");
    q.addBindValue(name);
    if (!q.exec()) {
        QMessageBox::critical(this, QStringLiteral("添加失败"),
                              QStringLiteral("科室名称不能重复。\n%1").arg(q.lastError().text()));
        return;
    }
    DatabaseManager::instance().logEvent(m_userId, QStringLiteral("新增科室"), name);
    reload();
}

void DepartmentPage::onEdit()
{
    const QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择一个科室。"));
        return;
    }
    const int row = idx.row();
    const int id = m_model->record(row).value("ID").toInt();
    bool ok = false;
    const QString name = QInputDialog::getText(this, QStringLiteral("修改科室"),
                                               QStringLiteral("科室名称："), QLineEdit::Normal,
                                               m_model->record(row).value("NAME").toString(),
                                               &ok)
                             .trimmed();
    if (!ok || name.isEmpty())
        return;

    QSqlQuery q(DatabaseManager::instance().db());
    q.prepare("UPDATE Department SET NAME = ? WHERE ID = ?");
    q.addBindValue(name);
    q.addBindValue(id);
    if (!q.exec()) {
        QMessageBox::critical(this, QStringLiteral("修改失败"), q.lastError().text());
        return;
    }
    DatabaseManager::instance().logEvent(m_userId, QStringLiteral("修改科室"), name);
    reload();
}

void DepartmentPage::onDelete()
{
    const QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择一个科室。"));
        return;
    }
    const int row = idx.row();
    const int id = m_model->record(row).value("ID").toInt();
    const QString name = m_model->record(row).value("NAME").toString();

    QSqlQuery ref(DatabaseManager::instance().db());
    ref.prepare("SELECT COUNT(*) FROM Doctor WHERE DEPARTMENT_ID = ?");
    ref.addBindValue(id);
    ref.exec();
    const int used = ref.next() ? ref.value(0).toInt() : 0;
    if (used > 0) {
        QMessageBox::warning(this, QStringLiteral("无法删除"),
                             QStringLiteral("科室「%1」下还有 %2 位医生，请先调整医生所属科室。")
                                 .arg(name).arg(used));
        return;
    }

    const auto ret = QMessageBox::question(this, QStringLiteral("删除确认"),
                                           QStringLiteral("确定要删除科室「%1」吗？").arg(name),
                                           QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;

    QSqlQuery q(DatabaseManager::instance().db());
    q.prepare("DELETE FROM Department WHERE ID = ?");
    q.addBindValue(id);
    if (!q.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"), q.lastError().text());
        return;
    }
    DatabaseManager::instance().logEvent(m_userId, QStringLiteral("删除科室"), name);
    reload();
}
