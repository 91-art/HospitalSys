#include "dbmanager.h"
#include "logindialog.h"
#include "mainwindow.h"

#include <QApplication>
#include <QDir>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>
#include <QFileInfo>
#include <QMessageBox>
#include <QSqlError>
#include <QStringList>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("医院诊疗系统"));
    app.setApplicationVersion(QStringLiteral("1.0"));
    app.setOrganizationName(QStringLiteral("DGUT"));

    QFont font(QStringLiteral("Microsoft YaHei UI"), 10);
    app.setFont(font);

    // 载入 Qt 自带的中文翻译，让 QMessageBox 等标准对话框显示“是/否/确定”
    QLocale::setDefault(QLocale(QLocale::Chinese, QLocale::China));
    auto *translator = new QTranslator(&app);
    if (translator->load(QLocale(), QStringLiteral("qtbase"), QStringLiteral("_"),
                         QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        app.installTranslator(translator);

    // 默认数据库放在程序目录，便于随工程一起拷贝；--db 可指定其它路径
    QString dbPath = QCoreApplication::applicationDirPath() + "/hospital.db";
    const QStringList args = app.arguments();
    const int idx = args.indexOf("--db");
    if (idx > 0 && idx + 1 < args.size())
        dbPath = args.at(idx + 1);

    QString error;
    if (!DatabaseManager::instance().open(dbPath, &error)) {
        QMessageBox box(QMessageBox::Critical,
                        QStringLiteral("数据库连接失败"),
                        QStringLiteral("无法连接数据库，程序即将退出。\n\n"
                                       "数据库文件：%1\n错误信息：%2\n\n"
                                       "请检查文件路径是否存在、磁盘是否可写，"
                                       "或确认 Qt 的 QSQLITE 驱动已正确部署。")
                            .arg(QDir::toNativeSeparators(dbPath), error));
        box.setDetailedText(QStringLiteral("QSqlDatabase::lastError() = %1").arg(error));
        box.exec();
        return 1;
    }

    LoginDialog login;
    if (login.exec() != QDialog::Accepted)
        return 0;

    MainWindow window(login.userId(), login.realName());
    window.show();

    return app.exec();
}
