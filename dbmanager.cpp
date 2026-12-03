#include "dbmanager.h"

#include <QCryptographicHash>
#include <QDate>
#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>
#include <QDebug>

DatabaseManager &DatabaseManager::instance()
{
    static DatabaseManager mgr;
    return mgr;
}

bool DatabaseManager::open(const QString &filePath, QString *error)
{
    if (m_db.isOpen())
        m_db.close();

    if (QSqlDatabase::contains("hospital_conn"))
        m_db = QSqlDatabase::database("hospital_conn", false);
    else
        m_db = QSqlDatabase::addDatabase("QSQLITE", "hospital_conn");

    m_db.setDatabaseName(filePath);
    if (!m_db.open()) {
        if (error)
            *error = m_db.lastError().text();
        return false;
    }
    m_filePath = filePath;

    // 外键约束默认关闭，显式打开才能对科室-医生、用户-日志的引用做校验
    QSqlQuery pragma(m_db);
    pragma.exec("PRAGMA foreign_keys = ON");

    if (!createSchema(error))
        return false;
    if (!seedData(error))
        return false;
    return true;
}

bool DatabaseManager::createSchema(QString *error)
{
    const QStringList ddl = {
        "CREATE TABLE IF NOT EXISTS Department ("
        "  ID   INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  NAME TEXT(50) NOT NULL UNIQUE)",

        "CREATE TABLE IF NOT EXISTS Doctor ("
        "  ID            INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  EMPLOYEENO    TEXT(20) NOT NULL UNIQUE,"
        "  NAME          TEXT(50) NOT NULL,"
        "  DEPARTMENT_ID INTEGER,"
        "  FOREIGN KEY (DEPARTMENT_ID) REFERENCES Department(ID))",

        "CREATE TABLE IF NOT EXISTS Patient ("
        "  ID               INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  ID_CARD          TEXT(20),"
        "  NAME             TEXT(50) NOT NULL,"
        "  SEX              INTEGER NOT NULL DEFAULT 1,"
        "  DOB              TEXT(10),"
        "  HEIGHT           REAL,"
        "  WEIGHT           REAL,"
        "  MOBILEPHONE      TEXT(20),"
        "  AGE              INTEGER,"
        "  CREATEDTIMESTAMP TEXT(20))",

        "CREATE TABLE IF NOT EXISTS User ("
        "  ID       INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  FULLNAME TEXT(50),"
        "  USERNAME TEXT(20) NOT NULL UNIQUE,"
        "  PASSWORD TEXT(64) NOT NULL)",

        "CREATE TABLE IF NOT EXISTS History ("
        "  ID        INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  USER_ID   INTEGER,"
        "  EVENT     TEXT(200),"
        "  TIMESTAMP TEXT(20),"
        "  FOREIGN KEY (USER_ID) REFERENCES User(ID))",

        "CREATE INDEX IF NOT EXISTS idx_patient_name  ON Patient(NAME)",
        "CREATE INDEX IF NOT EXISTS idx_patient_phone ON Patient(MOBILEPHONE)"
    };

    for (const QString &sql : ddl) {
        QSqlQuery q(m_db);
        if (!q.exec(sql)) {
            if (error)
                *error = q.lastError().text();
            return false;
        }
    }
    return true;
}

bool DatabaseManager::seedData(QString *error)
{
    QSqlQuery check(m_db);
    check.exec("SELECT COUNT(*) FROM Department");
    if (check.next() && check.value(0).toInt() > 0)
        return true;                      // 已经不是第一次启动，不再重复写入

    m_db.transaction();

    const QStringList depts = {"内科", "外科", "儿科", "骨科", "急诊科"};
    for (const QString &name : depts) {
        QSqlQuery q(m_db);
        q.prepare("INSERT INTO Department(NAME) VALUES(?)");
        q.addBindValue(name);
        if (!q.exec()) {
            if (error) *error = q.lastError().text();
            m_db.rollback();
            return false;
        }
    }

    struct DoctorSeed { const char *no; const char *name; int dept; };
    const DoctorSeed doctors[] = {
        {"D001", "李国强", 1}, {"D002", "王慧敏", 1},
        {"D003", "陈志远", 2}, {"D004", "刘建华", 2},
        {"D005", "赵晓梅", 3}, {"D006", "孙立新", 4},
        {"D007", "周文斌", 5}, {"D008", "吴雅琴", 5}
    };
    for (const auto &d : doctors) {
        QSqlQuery q(m_db);
        q.prepare("INSERT INTO Doctor(EMPLOYEENO, NAME, DEPARTMENT_ID) VALUES(?,?,?)");
        q.addBindValue(QString::fromUtf8(d.no));
        q.addBindValue(QString::fromUtf8(d.name));
        q.addBindValue(d.dept);
        if (!q.exec()) {
            if (error) *error = q.lastError().text();
            m_db.rollback();
            return false;
        }
    }

    struct PatientSeed {
        const char *idCard; const char *name; int sex; const char *dob;
        double height; double weight; const char *phone; int age; const char *created;
    };
    const PatientSeed patients[] = {
        {"441900198503120017", "张伟",   1, "1985-03-12", 172.0, 68.5, "13812345678", 41, "2026-09-02"},
        {"441900199008230024", "王芳",   0, "1990-08-23", 163.5, 52.0, "13922334455", 36, "2026-09-05"},
        {"441900197811050038", "李娜",   0, "1978-11-05", 158.0, 55.0, "13755667788", 48, "2026-09-11"},
        {"441900200201170051", "刘洋",   1, "2002-01-17", 178.0, 72.0, "13611223344", 24, "2026-09-18"},
        {"441900199512260046", "陈静",   0, "1995-12-26", 165.0, 50.5, "13588990011", 31, "2026-10-03"},
        {"441900198704090023", "杨帆",   1, "1987-04-09", 175.5, 70.0, "13477889900", 39, "2026-10-08"},
        {"441900196909150037", "赵磊",   1, "1969-09-15", 170.0, 74.5, "13366778899", 57, "2026-10-14"},
        {"441900199307210028", "周敏",   0, "1993-07-21", 161.0, 53.0, "13255667788", 33, "2026-10-21"},
        {"441900200009030015", "吴强",   1, "2000-09-03", 180.0, 78.0, "13144556677", 26, "2026-11-02"},
        {"441900198205180042", "徐丽",   0, "1982-05-18", 160.5, 56.5, "13033445566", 44, "2026-11-09"},
        {"441900199810300059", "孙浩",   1, "1998-10-30", 174.0, 66.0, "15911223344", 28, "2026-11-16"},
        {"441900199103080026", "马晓燕", 0, "1991-03-08", 167.0, 58.0, "15822334455", 35, "2026-11-23"}
    };
    for (const auto &p : patients) {
        QSqlQuery q(m_db);
        q.prepare("INSERT INTO Patient(ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT,"
                  " MOBILEPHONE, AGE, CREATEDTIMESTAMP) VALUES(?,?,?,?,?,?,?,?,?)");
        q.addBindValue(QString::fromUtf8(p.idCard));
        q.addBindValue(QString::fromUtf8(p.name));
        q.addBindValue(p.sex);
        q.addBindValue(QString::fromUtf8(p.dob));
        q.addBindValue(p.height);
        q.addBindValue(p.weight);
        q.addBindValue(QString::fromUtf8(p.phone));
        q.addBindValue(p.age);
        q.addBindValue(QString::fromUtf8(p.created));
        if (!q.exec()) {
            if (error) *error = q.lastError().text();
            m_db.rollback();
            return false;
        }
    }

    struct UserSeed { const char *full; const char *user; const char *pwd; };
    const UserSeed users[] = {
        {"系统管理员", "admin", "123456"},
        {"门诊医生",   "doctor", "123456"}
    };
    for (const auto &u : users) {
        QSqlQuery q(m_db);
        q.prepare("INSERT INTO User(FULLNAME, USERNAME, PASSWORD) VALUES(?,?,?)");
        q.addBindValue(QString::fromUtf8(u.full));
        q.addBindValue(QString::fromUtf8(u.user));
        q.addBindValue(sha256(QString::fromUtf8(u.pwd)));
        if (!q.exec()) {
            if (error) *error = q.lastError().text();
            m_db.rollback();
            return false;
        }
    }

    QSqlQuery log(m_db);
    log.prepare("INSERT INTO History(USER_ID, EVENT, TIMESTAMP) VALUES(?,?,?)");
    log.addBindValue(1);
    log.addBindValue(QStringLiteral("初始化数据库"));
    log.addBindValue(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    log.exec();

    m_db.commit();
    return true;
}

int DatabaseManager::tableCount() const
{
    QSqlQuery q(m_db);
    if (q.exec("SELECT COUNT(*) FROM sqlite_master WHERE type='table'"
               " AND name NOT LIKE 'sqlite_%'") && q.next())
        return q.value(0).toInt();
    return 0;
}

QString DatabaseManager::sha256(const QString &text)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(text.toUtf8(), QCryptographicHash::Sha256).toHex());
}

int DatabaseManager::authenticate(const QString &user, const QString &password,
                                  QString *realName, QString *error)
{
    QSqlQuery q(m_db);
    q.prepare("SELECT ID, FULLNAME FROM User WHERE USERNAME = ? AND PASSWORD = ?");
    q.addBindValue(user.trimmed());
    q.addBindValue(sha256(password));
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return -1;
    }
    if (!q.next()) {
        if (error)
            *error = QStringLiteral("用户名或密码错误");
        return -1;
    }
    if (realName)
        *realName = q.value(1).toString();
    return q.value(0).toInt();
}

void DatabaseManager::logEvent(int userId, const QString &action, const QString &detail)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO History(USER_ID, EVENT, TIMESTAMP) VALUES(?,?,?)");
    q.addBindValue(userId);
    q.addBindValue(action + (detail.isEmpty() ? QString() : "：" + detail));
    q.addBindValue(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    if (!q.exec())
        qWarning() << "写操作日志失败" << q.lastError().text();
}
