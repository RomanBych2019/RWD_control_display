#include <QString>
#include <QDebug>

#include "alarmwindow.h"
#include "ui_alarmwindow.h"

Alarmwindow::Alarmwindow(QWidget *parent) :
  QDialog(parent),
  ui(new Ui::Alarmwindow)
{
  ui->setupUi(this);
  setWindowTitle("Окончание работы таймера");
  setWindowFlags( Qt::Window | Qt::WindowTitleHint | Qt::CustomizeWindowHint );
  sound = new SoundPlayer();
  sound->play();
}

void Alarmwindow::setText(QString str)
{
  ui->label_2->setText(str);
}

Alarmwindow::~Alarmwindow()
{
    delete ui;
}

void Alarmwindow::on_buttonBox_accepted()
{
    sound->stopPlay();
    emit press_ok();
    QDialog::accept();
}




