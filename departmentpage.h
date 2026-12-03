#ifndef DEPARTMENTPAGE_H
#define DEPARTMENTPAGE_H

#include <QWidget>

class QLabel;
class QSqlTableModel;
class QTableView;

// 科室管理页：科室的增删改，删除前检查是否仍有医生归属
class DepartmentPage : public QWidget
{
    Q_OBJECT

public:
    explicit DepartmentPage(int userId, QWidget *parent = nullptr);

    void reload();

private slots:
    void onAdd();
    void onEdit();
    void onDelete();

private:
    void setupUi();

    int             m_userId = -1;
    QSqlTableModel *m_model  = nullptr;
    QTableView     *m_view   = nullptr;
    QLabel         *m_count  = nullptr;
};

#endif // DEPARTMENTPAGE_H
