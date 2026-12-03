#ifndef DOCTORPAGE_H
#define DOCTORPAGE_H

#include <QWidget>

class QLabel;
class QSqlRelationalTableModel;
class QTableView;

// 医生管理页：用 QSqlRelationalTableModel 把 DEPARTMENT_ID 显示成科室名称
class DoctorPage : public QWidget
{
    Q_OBJECT

public:
    explicit DoctorPage(int userId, QWidget *parent = nullptr);

    void reload();

private slots:
    void onAdd();
    void onEdit();
    void onDelete();

private:
    void setupUi();

    int                       m_userId = -1;
    QSqlRelationalTableModel *m_model  = nullptr;
    QTableView               *m_view   = nullptr;
    QLabel                   *m_count  = nullptr;
};

#endif // DOCTORPAGE_H
