#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>

class QLineEdit;
class QLabel;

// 登录对话框：校验数据库中的用户表，区分“账号不存在”与“密码错误”两类失败。
class LoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LoginDialog(QWidget *parent = nullptr);

    int     userId()   const { return m_userId; }
    QString realName() const { return m_userName; }

private slots:
    void doLogin();

private:
    QLineEdit *m_userEdit = nullptr;
    QLineEdit *m_pwdEdit  = nullptr;
    QLabel    *m_msgLabel = nullptr;
    int        m_tryCount = 0;
    int        m_userId   = -1;
    QString    m_userName;
};

#endif // LOGINDIALOG_H
