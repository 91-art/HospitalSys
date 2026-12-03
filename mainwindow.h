#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QAction;
class QLabel;
class QStackedWidget;
class PatientPage;
class DoctorPage;
class DepartmentPage;
class QueryPage;
class HistoryPage;
class SchemaPage;

// 主窗口：工具栏 + QStackedWidget 页面切换 + 状态栏显示开发者信息
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(int userId, const QString &realName, QWidget *parent = nullptr);

    void switchToPatient() { switchPage(1); }

private slots:
    void switchPage(int index);
    void showAbout();

private:
    void setupUi();
    void setupToolBar();
    void setupStatusBar();

    int  m_userId = -1;
    QString m_userName;

    QStackedWidget *m_stack = nullptr;
    QLabel         *m_pageLabel = nullptr;
    QAction        *m_actions[7] = {nullptr};

    PatientPage    *m_patientPage = nullptr;
    DoctorPage     *m_doctorPage = nullptr;
    DepartmentPage *m_deptPage = nullptr;
    QueryPage      *m_queryPage = nullptr;
    HistoryPage    *m_historyPage = nullptr;
    SchemaPage     *m_schemaPage = nullptr;
};

#endif // MAINWINDOW_H
