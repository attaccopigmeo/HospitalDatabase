#pragma once

#include <QDialog>
#include <QDateTimeEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QTextEdit>

class ReceptionDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ReceptionDialog(QWidget *parent = nullptr, int receptionId = -1);

private slots:
    void save();

private:
    void loadPatients();
    void loadDoctors();
    void loadData();

    int id;
    QDateTimeEdit *dateTimeEdit;
    QComboBox *patientCombo;
    QComboBox *doctorCombo;
    QSpinBox *cabinetSpin;
    QLineEdit *diagnosisEdit;
    QTextEdit *prescriptionEdit;
};
