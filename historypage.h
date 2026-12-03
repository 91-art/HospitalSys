#ifndef HISTORYPAGE_H
#define HISTORYPAGE_H

#include <QWidget>

class QLabel;
class QSqlQueryModel;
class QTableView;

// 操作日志页：读取 History 表并关联 User 表显示操作人
class HistoryPage : public QWidget
{
    Q_OBJECT

public:
    explicit HistoryPage(QWidget *parent = nullptr);

    void reload();

private:
    QSqlQueryModel *m_model = nullptr;
    QTableView     *m_view  = nullptr;
    QLabel         *m_count = nullptr;
};

#endif // HISTORYPAGE_H
