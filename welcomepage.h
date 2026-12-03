#ifndef WELCOMEPAGE_H
#define WELCOMEPAGE_H

#include <QWidget>

// 欢迎页：三个入口按钮，对应科室、医生、患者三个管理模块
class WelcomePage : public QWidget
{
    Q_OBJECT

public:
    explicit WelcomePage(QWidget *parent = nullptr);

signals:
    void navigateTo(int pageIndex);

private:
    QWidget *createEntry(const QString &title, const QString &desc, int pageIndex);
};

#endif // WELCOMEPAGE_H
