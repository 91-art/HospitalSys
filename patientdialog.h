#ifndef PATIENTDIALOG_H
#define PATIENTDIALOG_H

#include <QDialog>
#include <QSqlRecord>

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QSpinBox;

// 新增 / 修改患者信息的表单，负责必填校验与身份证唯一性检查
class PatientDialog : public QDialog
{
    Q_OBJECT

public:
    PatientDialog(QWidget *parent, const QSqlRecord &record, bool isNew);

    QSqlRecord record() const { return m_record; }

public slots:
    void accept() override;

private:
    void fillFrom(const QSqlRecord &record);

    bool     m_isNew = true;
    int      m_id    = -1;
    QSqlRecord m_record;

    QLineEdit      *m_name   = nullptr;
    QLineEdit      *m_idCard = nullptr;
    QComboBox      *m_sex    = nullptr;
    QDateEdit      *m_dob    = nullptr;
    QSpinBox       *m_age    = nullptr;
    QDoubleSpinBox *m_height = nullptr;
    QDoubleSpinBox *m_weight = nullptr;
    QLineEdit      *m_phone  = nullptr;
    QLabel         *m_tip    = nullptr;
};

#endif // PATIENTDIALOG_H
