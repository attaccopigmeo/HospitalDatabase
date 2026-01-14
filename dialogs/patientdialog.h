#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QDateEdit>
#include <QPushButton>

class PatientDialog : public QDialog
{
    Q_OBJECT
public:
    PatientDialog(QWidget *parent = nullptr, int patientId = -1);

private:
    QLineEdit *nameEdit;
    QDateEdit *birthdayEdit;
    QPushButton *saveBtn;
    int id;

private slots:
    void save();
    void loadData();
};
