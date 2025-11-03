#pragma once

#include <QDialog>

namespace Ui {
class Date_selection;
}

class Date_selection : public QDialog
{
    Q_OBJECT

public:
    explicit Date_selection(QWidget *parent = nullptr);
    ~Date_selection();

    struct date
    {
        QString begin{};
        QString end{};
    } date_report;

date getDateReport();

private slots:
    void on_buttonBox_accepted();

private:
    Ui::Date_selection *ui;
};

