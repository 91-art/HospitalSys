#ifndef PATIENTPAGE_H
#define PATIENTPAGE_H

#include <QWidget>

class QLabel;
class QLineEdit;
class QSqlTableModel;
class QTableView;

// 患者信息管理页：条件查找 + 表格显示 + 增删改
class PatientPage : public QWidget
{
    Q_OBJECT

public:
    explicit PatientPage(int userId, QWidget *parent = nullptr);

    void reload();

private slots:
    void onSearch();
    void onReset();
    void onAdd();
    void onEdit();
    void onDelete();

private:
    void setupUi();
    void setupModel();
    int  currentId() const;
    int  rowOfId(int id) const;
    void selectRowById(int id);

    int             m_userId = -1;
    QSqlTableModel *m_model  = nullptr;
    QTableView     *m_view   = nullptr;
    QLineEdit      *m_search = nullptr;
    QLabel         *m_count  = nullptr;
};

#endif // PATIENTPAGE_H
