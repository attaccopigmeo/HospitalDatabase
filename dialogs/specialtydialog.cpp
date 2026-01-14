#include "specialtydialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>

SpecialtyDialog::SpecialtyDialog(QWidget *parent, int specialtyId)
    : QDialog(parent), id(specialtyId)
{
    setWindowTitle(id == -1 ? "Добавить специальность"
                            : "Редактировать специальность");
    setMinimumWidth(350);

    nameEdit = new QLineEdit;

    QFormLayout *form = new QFormLayout;
    form->addRow("Название специальности:", nameEdit);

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

    connect(ok, &QPushButton::clicked, this, &SpecialtyDialog::save);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);

    if (id != -1)
        loadData();
}

void SpecialtyDialog::loadData()
{
    QSqlQuery q;
    q.prepare("SELECT name FROM specialties WHERE specialty_id=:id");
    q.bindValue(":id", id);

    if (q.exec() && q.next())
        nameEdit->setText(q.value(0).toString());
}

void SpecialtyDialog::save()
{
    if (nameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Ошибка",
                            "Название специальности не может быть пустым");
        return;
    }

    QSqlQuery q;

    if (id == -1) {
        q.prepare("INSERT INTO specialties (name) VALUES (:n)");
    } else {
        q.prepare("UPDATE specialties SET name=:n WHERE specialty_id=:id");
        q.bindValue(":id", id);
    }

    q.bindValue(":n", nameEdit->text().trimmed());

    if (!q.exec()) {
        QMessageBox::critical(this, "Ошибка", q.lastError().text());
        return;
    }

    accept();
}
