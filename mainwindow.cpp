#include "mainwindow.h"

#include "dialogs/patientdialog.h"
#include "dialogs/doctordialog.h"
#include "dialogs/specialtydialog.h"
#include "dialogs/receptiondialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRelationalDelegate>
#include <QHeaderView>

class DateTimeDelegate : public QStyledItemDelegate
{
public:
    QString displayText(const QVariant &value,
                        const QLocale &) const override
    {
        return value.toDateTime().toString("dd.MM.yyyy HH:mm");
    }
};

// ====================
// Конструктор
// ====================
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    if (!connectToDb())
        return;
    setupUi();
    setupModels();
}

// ====================
// Подключение к БД
// ====================
bool MainWindow::connectToDb()
{
    QSqlDatabase db = QSqlDatabase::addDatabase("QPSQL");
    db.setHostName("localhost");
    db.setDatabaseName("postgres");
    db.setUserName("postgres");
    db.setPassword("6669");

    if (!db.open()) {
        QMessageBox::critical(this, "Ошибка подключения", db.lastError().text());
        return false;
    }
    return true;
}

// ====================
// UI
// ====================
void MainWindow::setupUi()
{
    tabs = new QTabWidget(this);
    setCentralWidget(tabs);

    setupTabSpecialties();
    setupTabPatients();
    setupTabDoctors();
    setupTabReceptions();
}

// ====================
// Модели
// ====================
void MainWindow::setupModels()
{
    // ---- Specialties
    specialtyModel = new QSqlTableModel(this);
    specialtyModel->setTable("specialties");
    specialtyModel->select();
    specialtyView->setModel(specialtyModel);
    specialtyView->hideColumn(0); // specialty_id
    specialtyModel->setHeaderData(1, Qt::Horizontal, "Специальность");
    specialtyView->setSelectionBehavior(QAbstractItemView::SelectRows);
    specialtyView->setSelectionMode(QAbstractItemView::SingleSelection);
    specialtyView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    specialtyView->horizontalHeader()->setStretchLastSection(true);
    specialtyView->setAlternatingRowColors(true);
    specialtyView->setShowGrid(false);
    specialtyView->setSelectionBehavior(QAbstractItemView::SelectRows);

    // ---- Patients
    patientModel = new QSqlTableModel(this);
    patientModel->setTable("patients");
    patientModel->select();
    patientView->setModel(patientModel);
    patientView->hideColumn(0); // med_id
    patientModel->setHeaderData(1, Qt::Horizontal, "ФИО пациента");
    patientModel->setHeaderData(2, Qt::Horizontal, "Дата рождения");
    patientView->setSelectionBehavior(QAbstractItemView::SelectRows);
    patientView->setSelectionMode(QAbstractItemView::SingleSelection);
    patientView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    patientView->horizontalHeader()->setStretchLastSection(true);
    patientView->resizeColumnsToContents();
    patientView->setAlternatingRowColors(true);
    patientView->setShowGrid(false);
    patientView->setSelectionBehavior(QAbstractItemView::SelectRows);

    // ---- Doctors
    doctorModel = new QSqlRelationalTableModel(this);
    doctorModel->setTable("doctors");
    doctorModel->setRelation(3,
        QSqlRelation("specialties", "specialty_id", "name"));
    doctorModel->select();
    doctorView->setModel(doctorModel);
    doctorView->setItemDelegate(
        new QSqlRelationalDelegate(doctorView));
    doctorView->hideColumn(0); // doc_id
    doctorModel->setHeaderData(1, Qt::Horizontal, "Табельный номер");
    doctorModel->setHeaderData(2, Qt::Horizontal, "ФИО врача");
    doctorModel->setHeaderData(3, Qt::Horizontal, "Специальность");
    doctorView->setItemDelegate(
        new QSqlRelationalDelegate(doctorView));
    doctorView->setSelectionBehavior(QAbstractItemView::SelectRows);
    doctorView->setSelectionMode(QAbstractItemView::SingleSelection);
    doctorView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    doctorView->horizontalHeader()->setStretchLastSection(true);
    doctorView->resizeColumnsToContents();
    doctorView->setAlternatingRowColors(true);
    doctorView->setShowGrid(false);
    doctorView->setSelectionBehavior(QAbstractItemView::SelectRows);

    // ---- Receptions
    receptionModel = new QSqlRelationalTableModel(this);
    receptionModel->setTable("receptions");
    receptionModel->setRelation(3,
        QSqlRelation("patients", "med_id", "full_name"));
    receptionModel->setRelation(4,
        QSqlRelation("doctors", "doc_id", "full_name"));
    receptionModel->select();
    receptionView->setModel(receptionModel);
    receptionView->setItemDelegate(
        new QSqlRelationalDelegate(receptionView));
    // Скрываем техническое
    receptionView->hideColumn(0); // reception_id
    receptionView->hideColumn(2); // appointment_range
    receptionModel->setHeaderData(1, Qt::Horizontal, "Дата и время");
    receptionModel->setHeaderData(3, Qt::Horizontal, "Пациент");
    receptionModel->setHeaderData(4, Qt::Horizontal, "Врач");
    receptionModel->setHeaderData(5, Qt::Horizontal, "Кабинет");
    receptionModel->setHeaderData(6, Qt::Horizontal, "Диагноз");
    receptionModel->setHeaderData(7, Qt::Horizontal, "Назначения");
    receptionView->setItemDelegate(
        new QSqlRelationalDelegate(receptionView));
    receptionView->setSelectionBehavior(QAbstractItemView::SelectRows);
    receptionView->setSelectionMode(QAbstractItemView::SingleSelection);
    receptionView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    receptionView->horizontalHeader()->setStretchLastSection(true);
    receptionView->resizeColumnsToContents();
    receptionView->setAlternatingRowColors(true);
    receptionView->setShowGrid(false);
    receptionView->setSelectionBehavior(QAbstractItemView::SelectRows);
    receptionView->setItemDelegateForColumn(1, new DateTimeDelegate);
}

// ==========================================================
// SPECIALTIES
// ==========================================================
void MainWindow::setupTabSpecialties()
{
    QWidget *tab = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(tab);

    specialtyView = new QTableView;
    layout->addWidget(specialtyView);

    auto *buttons = new QHBoxLayout;
    auto *add = new QPushButton("Добавить");
    auto *edit = new QPushButton("Изменить");
    auto *del = new QPushButton("Удалить");
    auto *ref = new QPushButton("Обновить");

    buttons->addWidget(add);
    buttons->addWidget(edit);
    buttons->addWidget(del);
    buttons->addWidget(ref);
    layout->addLayout(buttons);

    tabs->addTab(tab, "Специальности");

    connect(ref, &QPushButton::clicked,
            this, &MainWindow::refreshSpecialties);

    connect(add, &QPushButton::clicked, [this] {
        SpecialtyDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted)
            refreshSpecialties();
    });

    connect(edit, &QPushButton::clicked, [this] {
        auto idx = specialtyView->currentIndex();
        if (!idx.isValid()) return;
        int id = specialtyModel->record(idx.row())
                     .value("specialty_id").toInt();
        SpecialtyDialog dlg(this, id);
        if (dlg.exec() == QDialog::Accepted)
            refreshSpecialties();
    });

    connect(del, &QPushButton::clicked, [this] {
        auto idx = specialtyView->currentIndex();
        if (!idx.isValid()) return;
        int id = specialtyModel->record(idx.row())
                     .value("specialty_id").toInt();

        QSqlQuery q;
        q.prepare("DELETE FROM specialties WHERE specialty_id=:id");
        q.bindValue(":id", id);

        if (!q.exec())
            QMessageBox::critical(this, "Ошибка", q.lastError().text());

        refreshSpecialties();
    });
}

void MainWindow::refreshSpecialties()
{
    specialtyModel->select();
}

// ==========================================================
// PATIENTS
// ==========================================================
void MainWindow::setupTabPatients()
{
    QWidget *tab = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(tab);

    QLineEdit *searchEdit = new QLineEdit;
    searchEdit->setPlaceholderText("Поиск по ФИО...");
    layout->insertWidget(0, searchEdit);

    patientView = new QTableView;
    layout->addWidget(patientView);

    auto *buttons = new QHBoxLayout;
    auto *add = new QPushButton("Добавить");
    auto *edit = new QPushButton("Изменить");
    auto *del = new QPushButton("Удалить");
    auto *ref = new QPushButton("Обновить");

    buttons->addWidget(add);
    buttons->addWidget(edit);
    buttons->addWidget(del);
    buttons->addWidget(ref);
    layout->addLayout(buttons);

    tabs->addTab(tab, "Пациенты");

    connect(ref, &QPushButton::clicked,
            this, &MainWindow::refreshPatients);

    connect(add, &QPushButton::clicked, [this] {
        PatientDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted)
            refreshPatients();
    });

    connect(edit, &QPushButton::clicked, [this] {
        auto idx = patientView->currentIndex();
        if (!idx.isValid()) return;
        int id = patientModel->record(idx.row())
                     .value("med_id").toInt();
        PatientDialog dlg(this, id);
        if (dlg.exec() == QDialog::Accepted)
            refreshPatients();
    });

    connect(del, &QPushButton::clicked, [this] {
        auto idx = patientView->currentIndex();
        if (!idx.isValid()) return;
        int id = patientModel->record(idx.row())
                     .value("med_id").toInt();

        QSqlQuery q;
        q.prepare("DELETE FROM patients WHERE med_id=:id");
        q.bindValue(":id", id);

        if (!q.exec())
            QMessageBox::critical(this, "Ошибка", q.lastError().text());

        refreshPatients();
    });

    connect(searchEdit, &QLineEdit::textChanged,
            [this](const QString &text) {
        patientModel->setFilter(
            QString("full_name ILIKE '%%1%'").arg(text));
        patientModel->select();
    });
}

void MainWindow::refreshPatients()
{
    patientModel->select();
}

// ==========================================================
// DOCTORS
// ==========================================================
void MainWindow::setupTabDoctors()
{
    QWidget *tab = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(tab);

    QLineEdit *searchEdit = new QLineEdit;
    searchEdit->setPlaceholderText("Поиск по ФИО...");
    layout->insertWidget(0, searchEdit);

    doctorView = new QTableView;
    layout->addWidget(doctorView);

    auto *buttons = new QHBoxLayout;
    auto *add = new QPushButton("Добавить");
    auto *edit = new QPushButton("Изменить");
    auto *del = new QPushButton("Удалить");
    auto *ref = new QPushButton("Обновить");

    buttons->addWidget(add);
    buttons->addWidget(edit);
    buttons->addWidget(del);
    buttons->addWidget(ref);
    layout->addLayout(buttons);

    tabs->addTab(tab, "Врачи");

    connect(ref, &QPushButton::clicked,
            this, &MainWindow::refreshDoctors);

    connect(add, &QPushButton::clicked, [this] {
        DoctorDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted)
            refreshDoctors();
    });

    connect(edit, &QPushButton::clicked, [this] {
        auto idx = doctorView->currentIndex();
        if (!idx.isValid()) return;
        int id = doctorModel->record(idx.row())
                     .value("doc_id").toInt();
        DoctorDialog dlg(this, id);
        if (dlg.exec() == QDialog::Accepted)
            refreshDoctors();
    });

    connect(del, &QPushButton::clicked, [this] {
        auto idx = doctorView->currentIndex();
        if (!idx.isValid()) return;
        int id = doctorModel->record(idx.row())
                     .value("doc_id").toInt();

        QSqlQuery q;
        q.prepare("DELETE FROM doctors WHERE doc_id=:id");
        q.bindValue(":id", id);

        if (!q.exec())
            QMessageBox::critical(this, "Ошибка", q.lastError().text());

        refreshDoctors();
    });

    connect(searchEdit, &QLineEdit::textChanged,
            [this](const QString &text) {
        doctorModel->setFilter(
            QString("full_name ILIKE '%%1%'").arg(text));
        doctorModel->select();
    });
}

void MainWindow::refreshDoctors()
{
    doctorModel->select();
}

// ==========================================================
// RECEPTIONS
// ==========================================================
void MainWindow::setupTabReceptions()
{
    QWidget *tab = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(tab);

    receptionView = new QTableView;
    layout->addWidget(receptionView);

    auto *buttons = new QHBoxLayout;
    auto *add = new QPushButton("Добавить");
    auto *edit = new QPushButton("Изменить");
    auto *del = new QPushButton("Удалить");
    auto *ref = new QPushButton("Обновить");

    buttons->addWidget(add);
    buttons->addWidget(edit);
    buttons->addWidget(del);
    buttons->addWidget(ref);
    layout->addLayout(buttons);

    tabs->addTab(tab, "Приёмы");

    connect(ref, &QPushButton::clicked,
            this, &MainWindow::refreshReceptions);

    connect(add, &QPushButton::clicked, [this] {
        ReceptionDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted)
            refreshReceptions();
    });

    connect(edit, &QPushButton::clicked, [this] {
        auto idx = receptionView->currentIndex();
        if (!idx.isValid()) return;
        int id = receptionModel->record(idx.row())
                     .value("reception_id").toInt();
        ReceptionDialog dlg(this, id);
        if (dlg.exec() == QDialog::Accepted)
            refreshReceptions();
    });

    connect(del, &QPushButton::clicked, [this] {
        auto idx = receptionView->currentIndex();
        if (!idx.isValid()) return;
        int id = receptionModel->record(idx.row())
                     .value("reception_id").toInt();

        QSqlQuery q;
        q.prepare("DELETE FROM receptions WHERE reception_id=:id");
        q.bindValue(":id", id);

        if (!q.exec())
            QMessageBox::critical(this, "Ошибка", q.lastError().text());

        refreshReceptions();
    });
}

void MainWindow::refreshReceptions()
{
    receptionModel->select();
}
