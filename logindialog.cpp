#include "logindialog.h"
#include "dbmanager.h"

#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("登录 - 医院诊疗系统"));
    setMinimumWidth(460);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(46, 26, 46, 20);
    root->setSpacing(6);

    auto *title = new QLabel(QStringLiteral("医院诊疗系统"), this);
    QFont tf = title->font();
    tf.setPointSize(17);
    tf.setBold(true);
    title->setFont(tf);
    title->setAlignment(Qt::AlignCenter);

    auto *sub = new QLabel(QStringLiteral("门诊患者信息管理平台  V1.0"), this);
    sub->setAlignment(Qt::AlignCenter);
    sub->setStyleSheet("color:#7A7A7A;");

    root->addWidget(title);
    root->addWidget(sub);
    root->addSpacing(22);

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(14);

    m_userEdit = new QLineEdit(this);
    m_userEdit->setPlaceholderText(QStringLiteral("请输入用户名"));
    m_userEdit->setMinimumHeight(30);
    m_pwdEdit = new QLineEdit(this);
    m_pwdEdit->setPlaceholderText(QStringLiteral("请输入密码"));
    m_pwdEdit->setEchoMode(QLineEdit::Password);
    m_pwdEdit->setMinimumHeight(30);

    form->addRow(QStringLiteral("用户名："), m_userEdit);
    form->addRow(QStringLiteral("密  码："), m_pwdEdit);
    root->addLayout(form);

    m_msgLabel = new QLabel(this);
    m_msgLabel->setStyleSheet("color:#C00000;");
    m_msgLabel->setMinimumHeight(22);
    root->addWidget(m_msgLabel);

    auto *btns = new QHBoxLayout;
    btns->addStretch();
    auto *loginBtn = new QPushButton(QStringLiteral("登  录"), this);
    auto *cancelBtn = new QPushButton(QStringLiteral("退  出"), this);
    loginBtn->setDefault(true);
    loginBtn->setMinimumSize(96, 32);
    cancelBtn->setMinimumSize(96, 32);
    btns->addWidget(loginBtn);
    btns->addWidget(cancelBtn);
    root->addLayout(btns);

    auto *hint = new QLabel(QStringLiteral("提示：演示账号 admin / 123456"), this);
    hint->setAlignment(Qt::AlignCenter);
    hint->setStyleSheet("color:#909090; font-size:11px;");
    root->addWidget(hint);

    connect(loginBtn, &QPushButton::clicked, this, &LoginDialog::doLogin);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    // 回车交给默认按钮处理，避免 returnPressed 与默认按钮重复触发一次登录
    connect(m_userEdit, &QLineEdit::returnPressed, this, [this] { m_pwdEdit->setFocus(); });

    adjustSize();
    setFixedSize(width(), height());
    m_userEdit->setFocus();
}

void LoginDialog::doLogin()
{
    const QString user = m_userEdit->text().trimmed();
    const QString pwd  = m_pwdEdit->text();

    if (user.isEmpty() || pwd.isEmpty()) {
        m_msgLabel->setText(QStringLiteral("用户名和密码不能为空"));
        return;
    }

    QString name, err;
    const int id = DatabaseManager::instance().authenticate(user, pwd, &name, &err);
    if (id < 0) {
        ++m_tryCount;
        m_msgLabel->setText(QStringLiteral("%1（第 %2 次尝试）").arg(err).arg(m_tryCount));
        m_pwdEdit->clear();
        m_pwdEdit->setFocus();
        if (m_tryCount >= 5) {
            m_msgLabel->setText(QStringLiteral("连续 5 次登录失败，程序将退出"));
            reject();
        }
        return;
    }

    m_userId   = id;
    m_userName = name;
    DatabaseManager::instance().logEvent(id, QStringLiteral("用户登录"),
                                         QStringLiteral("%1(%2)").arg(name, user));
    accept();
}
