#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QComboBox>

class DoctorDialog : public QDialog
{
    Q_OBJECT
public:
    explicit DoctorDialog(QWidget *parent = nullptr, int doctorId = -1);

private slots:
    void save();

private:
    void loadData();
    void loadSpecialties();

    int id;
    QLineEdit *nameEdit;
    QLineEdit *staffEdit;
    QComboBox *specialtyCombo;
};
