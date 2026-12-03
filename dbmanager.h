#ifndef DBMANAGER_H
#define DBMANAGER_H

#include <QSqlDatabase>
#include <QString>

// 数据库访问的单例封装：负责连接、建表、初始化演示数据与写操作日志。
class DatabaseManager
{
public:
    static DatabaseManager &instance();

    bool open(const QString &filePath, QString *error = nullptr);
    QSqlDatabase db() const { return m_db; }
    QString filePath() const { return m_filePath; }
    bool isOpen() const { return m_db.isOpen(); }
    int tableCount() const;

    // 口令不存明文，统一存 SHA-256 摘要
    static QString sha256(const QString &text);

    // 成功返回用户 ID，失败返回 -1，错误原因写入 error
    int authenticate(const QString &user, const QString &password,
                     QString *realName = nullptr, QString *error = nullptr);

    void logEvent(int userId, const QString &action, const QString &detail);

private:
    DatabaseManager() = default;
    bool createSchema(QString *error);
    bool seedData(QString *error);

    QSqlDatabase m_db;
    QString      m_filePath;
};

#endif // DBMANAGER_H
