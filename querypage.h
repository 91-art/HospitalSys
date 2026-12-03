#ifndef QUERYPAGE_H
#define QUERYPAGE_H

#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QSqlQueryModel;
class QTableView;

// 综合查询页：用 QSqlQuery 按条件动态拼装 SQL，展示通用查询与结果集绑定
class QueryPage : public QWidget
{
    Q_OBJECT

public:
    explicit QueryPage(QWidget *parent = nullptr);

public slots:
    void onQuery();

protected:
    void showEvent(QShowEvent *event) override;

private slots:
    void onReset();

private:
    void setupUi();

    QLineEdit      *m_name  = nullptr;
    QComboBox      *m_sex   = nullptr;
    QSpinBox       *m_ageFrom = nullptr;
    QSpinBox       *m_ageTo   = nullptr;
    QLineEdit      *m_phone = nullptr;
    QTableView     *m_view  = nullptr;
    QLabel         *m_sql   = nullptr;
    QLabel         *m_state = nullptr;
    QSqlQueryModel *m_model = nullptr;
};

#endif // QUERYPAGE_H
