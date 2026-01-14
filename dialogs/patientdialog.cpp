#include "patientdialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>

PatientDialog::PatientDialog(QWidget *parent, int patientId)
    : QDialog(parent), id(patientId)
{
    setWindowTitle(id == -1 ? "Добавить пациента" : "Редактировать пациента");
    setMinimumWidth(400);

    nameEdit = new QLineEdit;
    birthdayEdit = new QDateEdit;
    birthdayEdit->setCalendarPopup(true);
    birthdayEdit->setDisplayFormat("dd.MM.yyyy");

    QFormLayout *form = new QFormLayout;
    form->addRow("ФИО:", nameEdit);
    form->addRow("Дата рождения:", birthdayEdit);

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

    connect(ok, &QPushButton::clicked, this, &PatientDialog::save);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);

    if (id != -1)
        loadData();
}

void PatientDialog::loadData()
{
    QSqlQuery q;
    q.prepare("SELECT full_name, birthday FROM patients WHERE med_id=:id");
    q.bindValue(":id", id);

    if (q.exec() && q.next()) {
        nameEdit->setText(q.value(0).toString());
        birthdayEdit->setDate(q.value(1).toDate());
    }
}

void PatientDialog::save()
{
    if (nameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Ошибка",
                            "ФИО не может быть пустым");
        return;
    }

    QSqlQuery q;

    if (id == -1) {
        q.prepare("INSERT INTO patients (full_name, birthday) VALUES (:n, :b)");
    } else {
        q.prepare("UPDATE patients SET full_name=:n, birthday=:b WHERE med_id=:id");
        q.bindValue(":id", id);
    }

    q.bindValue(":n", nameEdit->text().trimmed());
    q.bindValue(":b", birthdayEdit->date());

    if (!q.exec()) {
        QMessageBox::critical(this, "Ошибка", q.lastError().text());
        return;
    }

    accept();
}
