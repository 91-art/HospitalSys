#include "patientpage.h"
#include "dbmanager.h"
#include "delegates.h"
#include "patientdialog.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>

PatientPage::PatientPage(int userId, QWidget *parent)
    : QWidget(parent), m_userId(userId)
{
    setupUi();
    setupModel();
}

void PatientPage::setupUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 12);
    root->setSpacing(8);

    auto *bar = new QHBoxLayout;
    bar->setSpacing(8);

    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(QStringLiteral("按姓名 / 手机号 / 身份证号查找"));
    m_search->setClearButtonEnabled(true);
    m_search->setMinimumWidth(280);
    m_search->setMinimumHeight(30);

    auto *btnFind  = new QPushButton(QStringLiteral("查  找"), this);
    auto *btnReset = new QPushButton(QStringLiteral("显示全部"), this);
    auto *btnAdd   = new QPushButton(QStringLiteral("添  加"), this);
    auto *btnEdit  = new QPushButton(QStringLiteral("修  改"), this);
    auto *btnDel   = new QPushButton(QStringLiteral("删  除"), this);
    for (QPushButton *b : {btnFind, btnReset, btnAdd, btnEdit, btnDel})
        b->setMinimumSize(84, 30);
    btnAdd->setShortcut(QKeySequence(QStringLiteral("Ctrl+N")));
    btnEdit->setShortcut(QKeySequence(QStringLiteral("Ctrl+E")));
    btnDel->setShortcut(QKeySequence(QStringLiteral("Ctrl+Delete")));

    bar->addWidget(m_search);
    bar->addWidget(btnFind);
    bar->addWidget(btnReset);
    bar->addStretch();
    bar->addWidget(btnAdd);
    bar->addWidget(btnEdit);
    bar->addWidget(btnDel);
    root->addLayout(bar);

    m_view = new QTableView(this);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    m_view->setAlternatingRowColors(true);
    m_view->verticalHeader()->setVisible(false);
    m_view->verticalHeader()->setDefaultSectionSize(26);
    m_view->horizontalHeader()->setHighlightSections(false);
    m_view->setShowGrid(true);
    root->addWidget(m_view, 1);

    auto *bottom = new QHBoxLayout;
    m_count = new QLabel(this);
    m_count->setStyleSheet("color:#555555;");
    auto *tip = new QLabel(QStringLiteral("提示：双击单元格可直接修改，性别、身高、体重由自定义代理完成编辑"), this);
    tip->setStyleSheet("color:#909090;");
    bottom->addWidget(m_count);
    bottom->addStretch();
    bottom->addWidget(tip);
    root->addLayout(bottom);

    connect(btnFind,  &QPushButton::clicked, this, &PatientPage::onSearch);
    connect(btnReset, &QPushButton::clicked, this, &PatientPage::onReset);
    connect(btnAdd,   &QPushButton::clicked, this, &PatientPage::onAdd);
    connect(btnEdit,  &QPushButton::clicked, this, &PatientPage::onEdit);
    connect(btnDel,   &QPushButton::clicked, this, &PatientPage::onDelete);
    connect(m_search, &QLineEdit::returnPressed, this, &PatientPage::onSearch);
    connect(m_view,   &QTableView::doubleClicked, this, &PatientPage::onEdit);
}

void PatientPage::setupModel()
{
    m_model = new QSqlTableModel(this, DatabaseManager::instance().db());
    m_model->setTable("Patient");
    m_model->setEditStrategy(QSqlTableModel::OnRowChange);

    const struct { const char *field; const char *title; } headers[] = {
        {"ID",               "编号"},
        {"NAME",             "姓名"},
        {"SEX",              "性别"},
        {"AGE",              "年龄"},
        {"DOB",              "出生日期"},
        {"ID_CARD",          "身份证号"},
        {"MOBILEPHONE",      "手机号"},
        {"HEIGHT",           "身高(cm)"},
        {"WEIGHT",           "体重(kg)"},
        {"CREATEDTIMESTAMP", "建档日期"},
    };
    for (const auto &h : headers) {
        const int col = m_model->fieldIndex(QString::fromUtf8(h.field));
        if (col >= 0)
            m_model->setHeaderData(col, Qt::Horizontal, QString::fromUtf8(h.title));
    }

    m_view->setModel(m_model);
    m_view->setColumnHidden(m_model->fieldIndex("ID"), true);
    m_view->setItemDelegateForColumn(m_model->fieldIndex("SEX"), new SexDelegate(this));
    m_view->setItemDelegateForColumn(m_model->fieldIndex("HEIGHT"),
                                     new NumberDelegate(30, 250, this));
    m_view->setItemDelegateForColumn(m_model->fieldIndex("WEIGHT"),
                                     new NumberDelegate(2, 300, this));
    m_view->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_view->horizontalHeader()->setStretchLastSection(true);

    reload();
}

void PatientPage::reload()
{
    const QString text = m_search ? m_search->text().trimmed() : QString();
    if (text.isEmpty()) {
        m_model->setFilter(QString());
    } else {
        // 手工转义单引号，避免用户输入把 WHERE 条件拼坏
        QString esc = text;
        esc.replace("'", "''");
        m_model->setFilter(QString("NAME LIKE '%%1%' OR MOBILEPHONE LIKE '%%1%'"
                                   " OR ID_CARD LIKE '%%1%'").arg(esc));
    }
    m_model->select();

    // 列宽在 select 之后设置才不会被模型重置；姓名放到第一列便于阅读
    static bool reordered = false;
    if (!reordered) {
        m_view->horizontalHeader()->moveSection(m_model->fieldIndex("NAME"), 0);
        reordered = true;
    }
    m_view->setColumnWidth(m_model->fieldIndex("NAME"), 96);
    m_view->setColumnWidth(m_model->fieldIndex("SEX"), 56);
    m_view->setColumnWidth(m_model->fieldIndex("AGE"), 56);
    m_view->setColumnWidth(m_model->fieldIndex("DOB"), 100);
    m_view->setColumnWidth(m_model->fieldIndex("ID_CARD"), 160);
    m_view->setColumnWidth(m_model->fieldIndex("MOBILEPHONE"), 118);
    m_view->setColumnWidth(m_model->fieldIndex("HEIGHT"), 82);
    m_view->setColumnWidth(m_model->fieldIndex("WEIGHT"), 82);
    m_view->setColumnWidth(m_model->fieldIndex("CREATEDTIMESTAMP"), 100);

    m_count->setText(QStringLiteral("当前显示 %1 条记录").arg(m_model->rowCount()));
}

void PatientPage::onSearch()
{
    reload();
    if (m_model->rowCount() == 0) {
        QMessageBox::information(this, QStringLiteral("查询结果"),
                                 QStringLiteral("没有找到符合条件的患者，请调整关键字。"));
    }
}

void PatientPage::onReset()
{
    m_search->clear();
    reload();
}

int PatientPage::currentId() const
{
    const QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid())
        return -1;
    return m_model->record(idx.row()).value("ID").toInt();
}

int PatientPage::rowOfId(int id) const
{
    for (int r = 0; r < m_model->rowCount(); ++r) {
        if (m_model->record(r).value("ID").toInt() == id)
            return r;
    }
    return -1;
}

void PatientPage::selectRowById(int id)
{
    const int row = rowOfId(id);
    if (row >= 0) {
        m_view->selectRow(row);
        m_view->scrollTo(m_model->index(row, 1));
    }
}

void PatientPage::onAdd()
{
    QSqlRecord rec = m_model->record();
    PatientDialog dlg(this, rec, true);
    if (dlg.exec() != QDialog::Accepted)
        return;

    if (!m_model->insertRecord(-1, dlg.record()) || !m_model->submitAll()) {
        const QString err = m_model->lastError().text();
        m_model->revertAll();
        QMessageBox::critical(this, QStringLiteral("保存失败"),
                              QStringLiteral("新增记录写入数据库失败：\n%1").arg(err));
        return;
    }
    DatabaseManager::instance().logEvent(m_userId, QStringLiteral("新增患者"),
                                         dlg.record().value("NAME").toString());
    reload();
    const int row = m_model->rowCount() - 1;
    if (row >= 0) {
        m_view->selectRow(row);
        m_view->scrollTo(m_model->index(row, 1));
    }
}

void PatientPage::onEdit()
{
    const int id = currentId();
    if (id < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择一位患者。"));
        return;
    }
    const int row = rowOfId(id);
    QSqlRecord rec = m_model->record(row);

    PatientDialog dlg(this, rec, false);
    if (dlg.exec() != QDialog::Accepted)
        return;

    QSqlRecord edited = dlg.record();
    edited.setValue("ID", id);
    if (!m_model->setRecord(row, edited) || !m_model->submitAll()) {
        const QString err = m_model->lastError().text();
        m_model->revertAll();
        QMessageBox::critical(this, QStringLiteral("保存失败"),
                              QStringLiteral("修改记录保存失败：\n%1").arg(err));
        return;
    }
    DatabaseManager::instance().logEvent(m_userId, QStringLiteral("修改患者"),
                                         edited.value("NAME").toString());
    reload();                 // 重新查询，保证界面与数据库一致
    selectRowById(id);
}

void PatientPage::onDelete()
{
    const int id = currentId();
    if (id < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择一位患者。"));
        return;
    }
    const int row = rowOfId(id);
    const QString name = m_model->record(row).value("NAME").toString();

    const auto ret = QMessageBox::question(
        this, QStringLiteral("删除确认"),
        QStringLiteral("确定要删除患者「%1」（编号 %2）吗？\n删除后记录不可恢复。")
            .arg(name).arg(id),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;

    m_model->removeRow(row);
    if (!m_model->submitAll()) {
        const QString err = m_model->lastError().text();
        m_model->revertAll();
        QMessageBox::critical(this, QStringLiteral("删除失败"),
                              QStringLiteral("删除记录失败：\n%1").arg(err));
        return;
    }
    DatabaseManager::instance().logEvent(m_userId, QStringLiteral("删除患者"),
                                         QStringLiteral("%1（编号 %2）").arg(name).arg(id));
    reload();
}
