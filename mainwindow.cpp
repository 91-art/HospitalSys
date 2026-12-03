#include "mainwindow.h"
#include "dbmanager.h"
#include "departmentpage.h"
#include "doctorpage.h"
#include "historypage.h"
#include "patientpage.h"
#include "querypage.h"
#include "schemapage.h"
#include "welcomepage.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QFileInfo>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QToolBar>

MainWindow::MainWindow(int userId, const QString &realName, QWidget *parent)
    : QMainWindow(parent), m_userId(userId), m_userName(realName)
{
    setupUi();
    setupToolBar();
    setupStatusBar();

    setWindowTitle(QStringLiteral("医院诊疗系统 V1.0 —— 门诊患者信息管理"));
    resize(1240, 780);
    switchPage(1);
}

void MainWindow::setupUi()
{
    m_stack = new QStackedWidget(this);
    setCentralWidget(m_stack);

    auto *welcome = new WelcomePage(this);
    m_patientPage = new PatientPage(m_userId, this);
    m_doctorPage  = new DoctorPage(m_userId, this);
    m_deptPage    = new DepartmentPage(m_userId, this);
    m_queryPage   = new QueryPage(this);
    m_historyPage = new HistoryPage(this);
    m_schemaPage  = new SchemaPage(this);

    m_stack->addWidget(welcome);         // 0 欢迎页
    m_stack->addWidget(m_patientPage);   // 1 患者管理
    m_stack->addWidget(m_doctorPage);    // 2 医生管理
    m_stack->addWidget(m_deptPage);      // 3 科室管理
    m_stack->addWidget(m_queryPage);     // 4 综合查询
    m_stack->addWidget(m_historyPage);   // 5 操作日志
    m_stack->addWidget(m_schemaPage);    // 6 数据库结构

    connect(welcome, &WelcomePage::navigateTo, this, &MainWindow::switchPage);
}

void MainWindow::setupToolBar()
{
    struct Item { const char *text; QStyle::StandardPixmap icon; const char *shortcut; };
    // 图标全部取自 QStyle 标准图标，工具栏完全由代码创建，不使用 .ui 文件
    const Item items[7] = {
        {"首页",       QStyle::SP_DirHomeIcon,           "Ctrl+1"},
        {"患者管理",   QStyle::SP_FileDialogDetailedView, "Ctrl+2"},
        {"医生管理",   QStyle::SP_ComputerIcon,           "Ctrl+3"},
        {"科室管理",   QStyle::SP_DirIcon,                "Ctrl+4"},
        {"综合查询",   QStyle::SP_FileDialogContentsView, "Ctrl+5"},
        {"操作日志",   QStyle::SP_FileDialogListView,     "Ctrl+6"},
        {"数据库结构", QStyle::SP_DriveHDIcon,            "Ctrl+7"},
    };

    auto *bar = addToolBar(QStringLiteral("主功能"));
    bar->setObjectName("mainToolBar");
    bar->setMovable(false);
    bar->setFloatable(false);
    bar->setIconSize(QSize(18, 18));
    bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    auto *group = new QActionGroup(this);
    group->setExclusive(true);

    for (int i = 0; i < 7; ++i) {
        auto *act = new QAction(style()->standardIcon(items[i].icon),
                                QString::fromUtf8(items[i].text), this);
        act->setCheckable(true);
        act->setShortcut(QKeySequence(QString::fromLatin1(items[i].shortcut)));
        act->setShortcutContext(Qt::ApplicationShortcut);
        act->setToolTip(QStringLiteral("%1（%2）")
                            .arg(QString::fromUtf8(items[i].text),
                                 QString::fromLatin1(items[i].shortcut)));
        connect(act, &QAction::triggered, this, [this, i] { switchPage(i); });
        group->addAction(act);
        bar->addAction(act);
        m_actions[i] = act;
    }

    bar->addSeparator();
    auto *logout = new QAction(style()->standardIcon(QStyle::SP_DialogCloseButton),
                               QStringLiteral("退出"), this);
    connect(logout, &QAction::triggered, this, [this] {
        const auto ret = QMessageBox::question(this, QStringLiteral("退出"),
                                               QStringLiteral("确定要退出医院诊疗系统吗？"),
                                               QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (ret == QMessageBox::Yes)
            close();
    });
    bar->addAction(logout);

    auto *viewMenu = menuBar()->addMenu(QStringLiteral("视图(&V)"));
    for (int i = 0; i < 7; ++i)
        viewMenu->addAction(m_actions[i]);

    auto *helpMenu = menuBar()->addMenu(QStringLiteral("帮助(&H)"));
    auto *about = new QAction(QStringLiteral("关于本系统"), this);
    connect(about, &QAction::triggered, this, &MainWindow::showAbout);
    helpMenu->addAction(about);
}

void MainWindow::setupStatusBar()
{
    const QString file = QFileInfo(DatabaseManager::instance().filePath()).fileName();
    m_pageLabel = new QLabel(this);
    statusBar()->addWidget(m_pageLabel);

    auto *dbLabel = new QLabel(
        QStringLiteral("SQLite 已连接：%1（%2 张表）　　当前用户：%3")
            .arg(file)
            .arg(DatabaseManager::instance().tableCount())
            .arg(m_userName));
    dbLabel->setStyleSheet("color:#404040;");
    statusBar()->addPermanentWidget(dbLabel);

    auto *dev = new QLabel(QStringLiteral("开发者：林怡曼　2024414290420"), this);
    dev->setStyleSheet("color:#1B4F72; font-weight:bold; padding-left:12px;");
    statusBar()->addPermanentWidget(dev);
}

void MainWindow::switchPage(int index)
{
    if (index < 0 || index >= m_stack->count())
        return;
    m_stack->setCurrentIndex(index);
    if (m_actions[index])
        m_actions[index]->setChecked(true);

    static const char *names[7] = {"首页", "患者管理", "医生管理", "科室管理",
                                   "综合查询", "操作日志", "数据库结构"};
    m_pageLabel->setText(QStringLiteral("当前位置：%1").arg(QString::fromUtf8(names[index])));

    // 切换页面时刷新数据，保证看到的是数据库最新状态
    switch (index) {
    case 1: m_patientPage->reload(); break;
    case 2: m_doctorPage->reload();  break;
    case 3: m_deptPage->reload();    break;
    case 5: m_historyPage->reload(); break;
    case 6: m_schemaPage->reload();  break;
    default: break;
    }
}

void MainWindow::showAbout()
{
    QMessageBox::about(this, QStringLiteral("关于医院诊疗系统"),
                       QStringLiteral("<h3>医院诊疗系统 V1.0</h3>"
                                      "<p>Qt 6 + Qt SQL（SQLite）实现的 MVC 示例程序。</p>"
                                      "<p>数据层：QSqlQuery / QSqlTableModel / QSqlRelationalTableModel<br>"
                                      "视图层：QTableView + 自定义代理<br>"
                                      "控制层：各页面窗口类</p>"
                                      "<p>开发者：林怡曼　学号：2024414290420<br>"
                                      "班级：24 软件 4 班</p>"));
}
