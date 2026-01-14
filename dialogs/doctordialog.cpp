#include "doctordialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>

DoctorDialog::DoctorDialog(QWidget *parent, int doctorId)
    : QDialog(parent), id(doctorId)
{
    setWindowTitle(id == -1 ? "Добавить врача" : "Редактировать врача");
    setMinimumWidth(420);

    nameEdit = new QLineEdit;
    staffEdit = new QLineEdit;
    specialtyCombo = new QComboBox;

    loadSpecialties();

    QFormLayout *form = new QFormLayout;
    form->addRow("ФИО врача:", nameEdit);
    form->addRow("Табельный номер:", staffEdit);
    form->addRow("Специальность:", specialtyCombo);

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

    connect(ok, &QPushButton::clicked, this, &DoctorDialog::save);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);

    if (id != -1)
        loadData();
}

void DoctorDialog::loadSpecialties()
{
    QSqlQuery q("SELECT specialty_id, name FROM specialties ORDER BY name");
    while (q.next())
        specialtyCombo->addItem(q.value(1).toString(), q.value(0));
}

void DoctorDialog::loadData()
{
    QSqlQuery q;
    q.prepare("SELECT full_name, staff_number, specialty_id "
              "FROM doctors WHERE doc_id=:id");
    q.bindValue(":id", id);

    if (q.exec() && q.next()) {
        nameEdit->setText(q.value(0).toString());
        staffEdit->setText(q.value(1).toString());

        int idx = specialtyCombo->findData(q.value(2));
        if (idx >= 0)
            specialtyCombo->setCurrentIndex(idx);
    }
}

void DoctorDialog::save()
{
    if (nameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Ошибка",
                            "ФИО врача не может быть пустым");
        return;
    }

    QSqlQuery q;

    if (id == -1) {
        q.prepare("INSERT INTO doctors (full_name, staff_number, specialty_id) "
                  "VALUES (:n, :s, :sp)");
    } else {
        q.prepare("UPDATE doctors SET full_name=:n, staff_number=:s, "
                  "specialty_id=:sp WHERE doc_id=:id");
        q.bindValue(":id", id);
    }

    q.bindValue(":n", nameEdit->text().trimmed());
    q.bindValue(":s", staffEdit->text().trimmed());
    q.bindValue(":sp", specialtyCombo->currentData());

    if (!q.exec()) {
        QMessageBox::critical(this, "Ошибка", q.lastError().text());
        return;
    }

    accept();
}
