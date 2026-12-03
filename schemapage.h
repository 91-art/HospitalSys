#ifndef SCHEMAPAGE_H
#define SCHEMAPAGE_H

#include <QWidget>

class QLabel;
class QTreeWidget;

// 数据库结构页：直接读取 sqlite_master 与 PRAGMA table_info，显示已建好的表与字段
class SchemaPage : public QWidget
{
    Q_OBJECT

public:
    explicit SchemaPage(QWidget *parent = nullptr);

    void reload();

private:
    QTreeWidget *m_tree = nullptr;
    QLabel      *m_info = nullptr;
};

#endif // SCHEMAPAGE_H
