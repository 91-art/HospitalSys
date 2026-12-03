#include "doctorpage.h"
#include "dbmanager.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSqlRelationalDelegate>
#include <QSqlRelationalTableModel>
#include <QTableView>
#include <QVBoxLayout>

namespace {

// 医生表单：工号、姓名、所属科室；返回 true 表示用户确认
bool doctorForm(QWidget *parent, const QString &title,
                const QString &employNo, const QString &name, int deptId,
                QString *outNo, QString *outName, int *outDept)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(title);
    dlg.setFixedWidth(360);

    auto *form = new QFormLayout(&dlg);
    form->setContentsMargins(20, 18, 20, 12);
    form->setSpacing(10);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

    auto *noEdit   = new QLineEdit(employNo, &dlg);
    auto *nameEdit = new QLineEdit(name, &dlg);
    auto *deptBox  = new QComboBox(&dlg);
    noEdit->setMaxLength(20);
    noEdit->setPlaceholderText(QStringLiteral("如 D009"));

    QSqlQuery q(DatabaseManager::instance().db());
    q.exec("SELECT ID, NAME FROM Department ORDER BY ID");
    while (q.next())
        deptBox->addItem(q.value(1).toString(), q.value(0).toInt());
    if (deptId > 0) {
        const int i = deptBox->findData(deptId);
        if (i >= 0)
            deptBox->setCurrentIndex(i);
    }

    form->addRow(QStringLiteral("工　　号："), noEdit);
    form->addRow(QStringLiteral("姓　　名："), nameEdit);
    form->addRow(QStringLiteral("所属科室："), deptBox);

    auto *box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    box->button(QDialogButtonBox::Ok)->setText(QStringLiteral("保存"));
    box->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    form->addRow(box);

    QObject::connect(box, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(box, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    while (dlg.exec() == QDialog::Accepted) {
        if (nameEdit->text().trimmed().isEmpty()) {
            QMessageBox::warning(&dlg, QStringLiteral("提示"), QStringLiteral("姓名不能为空"));
            continue;
        }
        if (noEdit->text().trimmed().isEmpty()) {
            QMessageBox::warning(&dlg, QStringLiteral("提示"), QStringLiteral("工号不能为空"));
            continue;
        }
        *outNo   = noEdit->text().trimmed();
        *outName = nameEdit->text().trimmed();
        *outDept = deptBox->currentData().toInt();
        return true;
    }
    return false;
}

} // namespace

DoctorPage::DoctorPage(int userId, QWidget *parent)
    : QWidget(parent), m_userId(userId)
{
    setupUi();
}

void DoctorPage::setupUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 12);
    root->setSpacing(8);

    auto *bar = new QHBoxLayout;
    auto *hint = new QLabel(QStringLiteral("科室列由 QSqlRelationalTableModel 关联 Department 表得到，可直接下拉修改"), this);
    hint->setStyleSheet("color:#666666;");

    auto *btnAdd = new QPushButton(QStringLiteral("添加医生"), this);
    auto *btnEdit = new QPushButton(QStringLiteral("修改医生"), this);
    auto *btnDel = new QPushButton(QStringLiteral("删除医生"), this);
    for (QPushButton *b : {btnAdd, btnEdit, btnDel})
        b->setMinimumSize(90, 30);

    bar->addWidget(hint);
    bar->addStretch();
    bar->addWidget(btnAdd);
    bar->addWidget(btnEdit);
    bar->addWidget(btnDel);
    root->addLayout(bar);

    m_model = new QSqlRelationalTableModel(this, DatabaseManager::instance().db());
    m_model->setTable("Doctor");
    m_model->setRelation(m_model->fieldIndex("DEPARTMENT_ID"),
                         QSqlRelation("Department", "ID", "NAME"));
    m_model->setEditStrategy(QSqlRelationalTableModel::OnRowChange);
    m_model->setHeaderData(m_model->fieldIndex("ID"), Qt::Horizontal, QStringLiteral("编号"));
    m_model->setHeaderData(m_model->fieldIndex("EMPLOYEENO"), Qt::Horizontal, QStringLiteral("工号"));
    m_model->setHeaderData(m_model->fieldIndex("NAME"), Qt::Horizontal, QStringLiteral("姓名"));
    m_model->setHeaderData(m_model->fieldIndex("DEPARTMENT_ID"), Qt::Horizontal, QStringLiteral("所属科室"));

    m_view = new QTableView(this);
    m_view->setModel(m_model);
    m_view->setItemDelegate(new QSqlRelationalDelegate(m_view));   // 关联列自动变下拉框
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setAlternatingRowColors(true);
    m_view->verticalHeader()->setVisible(false);
    m_view->verticalHeader()->setDefaultSectionSize(28);
    m_view->horizontalHeader()->setHighlightSections(false);
    m_view->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_view->setColumnHidden(m_model->fieldIndex("ID"), true);
    root->addWidget(m_view, 1);

    m_count = new QLabel(this);
    m_count->setStyleSheet("color:#555555;");
    root->addWidget(m_count);

    connect(btnAdd,  &QPushButton::clicked, this, &DoctorPage::onAdd);
    connect(btnEdit, &QPushButton::clicked, this, &DoctorPage::onEdit);
    connect(btnDel,  &QPushButton::clicked, this, &DoctorPage::onDelete);

    reload();
}

void DoctorPage::reload()
{
    m_model->select();
    m_view->setColumnWidth(m_model->fieldIndex("EMPLOYEENO"), 110);
    m_view->setColumnWidth(m_model->fieldIndex("NAME"), 120);
    m_view->setColumnWidth(m_model->fieldIndex("DEPARTMENT_ID"), 140);
    m_count->setText(QStringLiteral("在职医生共 %1 人").arg(m_model->rowCount()));
}

void DoctorPage::onAdd()
{
    QString no, name;
    int dept = 0;
    if (!doctorForm(this, QStringLiteral("添加医生"), QString(), QString(), 0, &no, &name, &dept))
        return;

    QSqlQuery q(DatabaseManager::instance().db());
    q.prepare("INSERT INTO Doctor(EMPLOYEENO, NAME, DEPARTMENT_ID) VALUES(?,?,?)");
    q.addBindValue(no);
    q.addBindValue(name);
    q.addBindValue(dept);
    if (!q.exec()) {
        QMessageBox::critical(this, QStringLiteral("新增失败"), q.lastError().text());
        return;
    }
    DatabaseManager::instance().logEvent(m_userId, QStringLiteral("新增医生"),
                                         QStringLiteral("%1(%2)").arg(name, no));
    reload();
}

void DoctorPage::onEdit()
{
    const QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择一位医生。"));
        return;
    }
    const int row = idx.row();
    const int id = m_model->record(row).value("ID").toInt();

    QString no, name;
    int dept = 0;
    if (!doctorForm(this, QStringLiteral("修改医生"),
                    m_model->record(row).value("EMPLOYEENO").toString(),
                    m_model->record(row).value("NAME").toString(),
                    m_model->record(row).value("DEPARTMENT_ID").toInt(),
                    &no, &name, &dept))
        return;

    QSqlQuery q(DatabaseManager::instance().db());
    q.prepare("UPDATE Doctor SET EMPLOYEENO = ?, NAME = ?, DEPARTMENT_ID = ? WHERE ID = ?");
    q.addBindValue(no);
    q.addBindValue(name);
    q.addBindValue(dept);
    q.addBindValue(id);
    if (!q.exec()) {
        QMessageBox::critical(this, QStringLiteral("修改失败"), q.lastError().text());
        return;
    }
    DatabaseManager::instance().logEvent(m_userId, QStringLiteral("修改医生"), name);
    reload();
    m_view->selectRow(row);
}

void DoctorPage::onDelete()
{
    const QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择一位医生。"));
        return;
    }
    const int row = idx.row();
    const int id = m_model->record(row).value("ID").toInt();
    const QString name = m_model->record(row).value("NAME").toString();

    const auto ret = QMessageBox::question(
        this, QStringLiteral("删除确认"),
        QStringLiteral("确定要删除医生「%1」吗？").arg(name),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;

    QSqlQuery q(DatabaseManager::instance().db());
    q.prepare("DELETE FROM Doctor WHERE ID = ?");
    q.addBindValue(id);
    if (!q.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"), q.lastError().text());
        return;
    }
    DatabaseManager::instance().logEvent(m_userId, QStringLiteral("删除医生"), name);
    reload();
}
