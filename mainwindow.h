#pragma once
#include <QMainWindow>
#include <QtSql>
#include <QTabWidget>
#include <QTableView>
#include <QPushButton>

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);
    bool connectToDb();

private:
    QTabWidget *tabs;

    // Таблицы
    QTableView *specialtyView;
    QTableView *doctorView;
    QTableView *patientView;
    QTableView *receptionView;

    // Модели
    QSqlTableModel *specialtyModel;
    QSqlRelationalTableModel *doctorModel;
    QSqlTableModel *patientModel;
    QSqlRelationalTableModel *receptionModel;

    void setupUi();
    void setupModels();
    void setupTabSpecialties();
    void setupTabDoctors();
    void setupTabPatients();
    void setupTabReceptions();

private slots:
    void refreshSpecialties();
    void refreshDoctors();
    void refreshPatients();
    void refreshReceptions();
};
