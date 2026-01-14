#include "receptiondialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>

ReceptionDialog::ReceptionDialog(QWidget *parent, int receptionId)
    : QDialog(parent), id(receptionId)
{
    setWindowTitle(id == -1 ? "Добавить приём" : "Редактировать приём");
    setMinimumWidth(500);

    dateTimeEdit = new QDateTimeEdit(QDateTime::currentDateTime());
    dateTimeEdit->setCalendarPopup(true);
    dateTimeEdit->setDisplayFormat("dd.MM.yyyy HH:mm");

    patientCombo = new QComboBox;
    doctorCombo = new QComboBox;
    cabinetSpin = new QSpinBox;
    cabinetSpin->setMinimum(1);
    cabinetSpin->setMaximum(999);

    diagnosisEdit = new QLineEdit;
    prescriptionEdit = new QTextEdit;
    prescriptionEdit->setFixedHeight(80);

    loadPatients();
    loadDoctors();

    QFormLayout *form = new QFormLayout;
    form->addRow("Дата и время приёма:", dateTimeEdit);
    form->addRow("Пациент:", patientCombo);
    form->addRow("Врач:", doctorCombo);
    form->addRow("Кабинет:", cabinetSpin);
    form->addRow("Диагноз:", diagnosisEdit);
    form->addRow("Назначения:", prescriptionEdit);

    QPushButton *ok = new QPushButton("Сохранить");
    QPushButton *cancel = new QPushButton("Отмена");
    ok->setDefault(true);

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(ok);
    buttons->addWidget(cancel);

    QVBoxLayout *main = new QVBoxLayout(this);
    main->addLayout(form);
    main->addStretch();
    main->addLayout(buttons);

    connect(ok, &QPushButton::clicked, this, &ReceptionDialog::save);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);

    if (id != -1)
        loadData();
}

void ReceptionDialog::loadPatients()
{
    QSqlQuery q("SELECT med_id, full_name FROM patients ORDER BY full_name");
    while (q.next())
        patientCombo->addItem(q.value(1).toString(), q.value(0));
}

void ReceptionDialog::loadDoctors()
{
    QSqlQuery q("SELECT doc_id, full_name FROM doctors ORDER BY full_name");
    while (q.next())
        doctorCombo->addItem(q.value(1).toString(), q.value(0));
}

void ReceptionDialog::loadData()
{
    QSqlQuery q;
    q.prepare("SELECT date_time, patient_id, doctor_id, cabinet, diagnosis, prescription "
              "FROM receptions WHERE reception_id=:id");
    q.bindValue(":id", id);

    if (q.exec() && q.next()) {
        dateTimeEdit->setDateTime(q.value(0).toDateTime());
        patientCombo->setCurrentIndex(
            patientCombo->findData(q.value(1)));
        doctorCombo->setCurrentIndex(
            doctorCombo->findData(q.value(2)));
        cabinetSpin->setValue(q.value(3).toInt());
        diagnosisEdit->setText(q.value(4).toString());
        prescriptionEdit->setPlainText(q.value(5).toString());
    }
}

void ReceptionDialog::save()
{
    QSqlQuery q;

    if (id == -1) {
        q.prepare("INSERT INTO receptions "
                  "(date_time, patient_id, doctor_id, cabinet, diagnosis, prescription) "
                  "VALUES (:dt, :p, :d, :c, :diag, :pres)");
    } else {
        q.prepare("UPDATE receptions SET "
                  "date_time=:dt, patient_id=:p, doctor_id=:d, cabinet=:c, "
                  "diagnosis=:diag, prescription=:pres "
                  "WHERE reception_id=:id");
        q.bindValue(":id", id);
    }

    q.bindValue(":dt", dateTimeEdit->dateTime());
    q.bindValue(":p", patientCombo->currentData());
    q.bindValue(":d", doctorCombo->currentData());
    q.bindValue(":c", cabinetSpin->value());
    q.bindValue(":diag", diagnosisEdit->text().trimmed());
    q.bindValue(":pres", prescriptionEdit->toPlainText().trimmed());

    if (!q.exec()) {
        QMessageBox::critical(this, "Ошибка", q.lastError().text());
        return;
    }

    accept();
}
