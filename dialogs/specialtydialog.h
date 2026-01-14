#pragma once

#include <QDialog>
#include <QLineEdit>

class SpecialtyDialog : public QDialog
{
    Q_OBJECT
public:
    explicit SpecialtyDialog(QWidget *parent = nullptr, int specialtyId = -1);

private slots:
    void save();

private:
    void loadData();

    int id;
    QLineEdit *nameEdit;
};
