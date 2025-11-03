#include "date_selection.h"
#include "ui_date_selection.h"

Date_selection::Date_selection(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Date_selection)
{
    ui->setupUi(this);
    ui->dateTimeEditBeg->setDateTime(QDateTime::currentDateTime());
    ui->dateTimeEditEnd->setDateTime(QDateTime::currentDateTime());
}

Date_selection::~Date_selection()
{
    delete ui;
    setWindowTitle("Выбор периода");
    setWindowFlags( Qt::Window | Qt::WindowTitleHint | Qt::CustomizeWindowHint );
}

Date_selection::date Date_selection::getDateReport()
{
    return date_report;
}

void Date_selection::on_buttonBox_accepted()
{
    date_report.begin = ui->dateTimeEditBeg->dateTime().toString("yyyy-MM-dd hh:mm:ss");
    date_report.end = ui->dateTimeEditEnd->dateTime().toString("yyyy-MM-dd hh:mm:ss");
    QDialog::accept();
}
