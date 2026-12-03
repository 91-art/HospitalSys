#include "patientdialog.h"
#include "dbmanager.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QSpinBox>
#include <QVBoxLayout>

PatientDialog::PatientDialog(QWidget *parent, const QSqlRecord &record, bool isNew)
    : QDialog(parent), m_isNew(isNew), m_record(record)
{
    setWindowTitle(isNew ? QStringLiteral("新增患者") : QStringLiteral("修改患者信息"));
    setFixedWidth(430);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 16);

    auto *form = new QFormLayout;
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_name   = new QLineEdit(this);
    m_idCard = new QLineEdit(this);
    m_sex    = new QComboBox(this);
    m_dob    = new QDateEdit(this);
    m_age    = new QSpinBox(this);
    m_height = new QDoubleSpinBox(this);
    m_weight = new QDoubleSpinBox(this);
    m_phone  = new QLineEdit(this);

    m_name->setPlaceholderText(QStringLiteral("必填，患者真实姓名"));
    m_idCard->setPlaceholderText(QStringLiteral("18 位身份证号，可留空"));
    m_idCard->setMaxLength(18);
    m_phone->setPlaceholderText(QStringLiteral("11 位手机号"));
    m_phone->setMaxLength(11);

    m_sex->addItem(QStringLiteral("男"), 1);
    m_sex->addItem(QStringLiteral("女"), 0);

    m_dob->setDisplayFormat("yyyy-MM-dd");
    m_dob->setCalendarPopup(true);
    m_dob->setButtonSymbols(QAbstractSpinBox::NoButtons);   // 只保留日历下拉，避免与调节箭头重叠
    m_dob->setDate(QDate(1990, 1, 1));

    m_age->setRange(0, 130);
    m_age->setSuffix(QStringLiteral(" 岁"));

    m_height->setRange(30.0, 250.0);
    m_height->setDecimals(1);
    m_height->setSuffix(QStringLiteral(" cm"));
    m_weight->setRange(2.0, 300.0);
    m_weight->setDecimals(1);
    m_weight->setSuffix(QStringLiteral(" kg"));

    form->addRow(QStringLiteral("姓　　名："), m_name);
    form->addRow(QStringLiteral("身份证号："), m_idCard);
    form->addRow(QStringLiteral("性　　别："), m_sex);
    form->addRow(QStringLiteral("出生日期："), m_dob);
    form->addRow(QStringLiteral("年　　龄："), m_age);
    form->addRow(QStringLiteral("身　　高："), m_height);
    form->addRow(QStringLiteral("体　　重："), m_weight);
    form->addRow(QStringLiteral("手机号码："), m_phone);
    root->addLayout(form);

    m_tip = new QLabel(this);
    m_tip->setStyleSheet("color:#C00000;");
    m_tip->setMinimumHeight(20);
    root->addWidget(m_tip);

    auto *box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    box->button(QDialogButtonBox::Ok)->setText(QStringLiteral("保存"));
    box->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    root->addWidget(box);

    connect(box, &QDialogButtonBox::accepted, this, &PatientDialog::accept);
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    // 出生日期变化时自动推算年龄，减少手工录入错误
    connect(m_dob, &QDateEdit::dateChanged, this, [this](const QDate &d) {
        const QDate today = QDate::currentDate();
        int age = today.year() - d.year();
        if (today < d.addYears(age))
            --age;
        if (age >= 0 && age <= 130)
            m_age->setValue(age);
    });

    if (!isNew)
        fillFrom(record);
    else {
        m_age->setValue(30);
        m_height->setValue(170.0);
        m_weight->setValue(60.0);
    }

    m_name->setFocus();
}

void PatientDialog::fillFrom(const QSqlRecord &r)
{
    m_id     = r.value("ID").toInt();
    m_name->setText(r.value("NAME").toString());
    m_idCard->setText(r.value("ID_CARD").toString());
    m_sex->setCurrentIndex(m_sex->findData(r.value("SEX").toInt()));
    const QDate dob = QDate::fromString(r.value("DOB").toString(), "yyyy-MM-dd");
    if (dob.isValid())
        m_dob->setDate(dob);
    m_age->setValue(r.value("AGE").toInt());
    m_height->setValue(r.value("HEIGHT").toDouble());
    m_weight->setValue(r.value("WEIGHT").toDouble());
    m_phone->setText(r.value("MOBILEPHONE").toString());
}

void PatientDialog::accept()
{
    const QString name = m_name->text().trimmed();
    if (name.isEmpty()) {
        m_tip->setText(QStringLiteral("姓名不能为空"));
        m_name->setFocus();
        return;
    }

    const QString idCard = m_idCard->text().trimmed().toUpper();
    if (!idCard.isEmpty() && idCard.length() != 18) {
        m_tip->setText(QStringLiteral("身份证号应为 18 位"));
        m_idCard->setFocus();
        return;
    }

    const QString phone = m_phone->text().trimmed();
    static const QRegularExpression phoneRe("^1[3-9]\\d{9}$");
    if (!phone.isEmpty() && !phoneRe.match(phone).hasMatch()) {
        m_tip->setText(QStringLiteral("手机号格式不正确，应为 11 位数字"));
        m_phone->setFocus();
        return;
    }

    // 身份证号在患者表中唯一，修改时排除自身
    if (!idCard.isEmpty()) {
        QSqlQuery q(DatabaseManager::instance().db());
        q.prepare("SELECT COUNT(*) FROM Patient WHERE ID_CARD = ? AND ID <> ?");
        q.addBindValue(idCard);
        q.addBindValue(m_isNew ? -1 : m_id);
        if (q.exec() && q.next() && q.value(0).toInt() > 0) {
            m_tip->setText(QStringLiteral("该身份证号已存在，请核对后重新输入"));
            m_idCard->setFocus();
            return;
        }
    }

    m_record.setValue("NAME", name);
    m_record.setValue("ID_CARD", idCard);
    m_record.setValue("SEX", m_sex->currentData().toInt());
    m_record.setValue("DOB", m_dob->date().toString("yyyy-MM-dd"));
    m_record.setValue("AGE", m_age->value());
    m_record.setValue("HEIGHT", m_height->value());
    m_record.setValue("WEIGHT", m_weight->value());
    m_record.setValue("MOBILEPHONE", phone);
    if (m_isNew) {
        m_record.setValue("CREATEDTIMESTAMP",
                          QDate::currentDate().toString("yyyy-MM-dd"));
    }

    QDialog::accept();
}
