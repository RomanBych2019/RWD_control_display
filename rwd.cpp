#include "rwd.h"
#include "ui_rwd.h"

RWD::RWD(QLayout *chart, QLayout *tabl, QLayout *position, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::RWD)
{
    ui->setupUi(this);

    ui_chart = chart;
    ui_tabl = tabl;
    ui_position = position;

    chartRWD = new Chart_RWD();
    ui_chart->addWidget(chartRWD);
    setClosePort();
    QStringList l = {"RWD #1", "RWD #2", "RWD #3", "RWD #4", "RWD #5", "RWD #6", "RWD #7", "RWD #8"};
    ui->comboBox_id_RWD->addItems(l);

    {
        tab_RWD = new QTableWidget;
        ui_tabl->addWidget(tab_RWD);
        QStringList headers{"Время,\nч:м:с", "Статус", "Направ.", "Скор.,\nоб/мин", "Двиг.,\nВ", "Двиг.,\nмА", "Ротор", "Клапан,\n%", "Нагруз.,\nТ", "Уск. X,\ng", "Уск. Y,\ng", "Уск. Z,\ng", "Т. д-ра,\n˚C", "Темпер.,\n˚C", "Давл.\nмПа", "Влаж.,\n%", "Ошибки"};
        tab_RWD->setColumnCount(headers.size());
        tab_RWD->setShowGrid(true);
        tab_RWD->setHorizontalHeaderLabels(headers);
        for (int i = 0; i < headers.size(); i++)
        {
            if (i == 1 || i == 2)
                tab_RWD->setColumnWidth(i, 80);
            else
                tab_RWD->setColumnWidth(i, 55);
        }

        QFont font;
        font.setPointSize(8);
        tab_RWD->horizontalHeader()->setFont(font);
        tab_RWD->verticalHeader()->setVisible(false);
        tab_RWD->horizontalHeader()->setSectionResizeMode(headers.size()-1, QHeaderView::Stretch);
    }

    job_test_table = new Job_test("rwd", nullptr);
//    ui->verticalLayout_job->addWidget(job_test_table);
    connect(job_test_table, SIGNAL(RWD_Start(int, int)), this, SLOT(jobStartRWD(int, int)));
    connect(job_test_table, SIGNAL(Srop_job_RWD()), this, SLOT(jobStoptRWD()));

    timer_display_move_RWD = new QTimer();
    timeStart = QDateTime::currentDateTime();
    connect(timer_display_move_RWD, SIGNAL(timeout()), this, SLOT(jobStopRWD()));

    ui->groupBox_RWD_min->hide();
}


RWD::~RWD()
{
    delete ui;
}


void RWD::setOpenPort()
{
//    ui->groupBox_Control->setEnabled(true);
    ui->groupBox_surface->setEnabled(true);
}


void RWD::setClosePort()
{
//    ui->groupBox_Control->setEnabled(false);
    ui->groupBox_surface->setEnabled(false);
}


void RWD::updateDataRWDSurfase(const QModbusDataUnit &unit)
{
    DATA_SURFACE data{};
    QDateTime timestamp = QDateTime::currentDateTime();
    data.hv = unit.value(0);
    data.main_line = unit.value(1);
    data.power_line = unit.value(2);
    data.motor_voltage = unit.value(4);
    data.motor_current = unit.value(5);
    data.main_voltage = unit.value(6);
    data.main_current = unit.value(7);
    data.status = unit.value(8);

    surface_data[timestamp] = data;
}

void RWD::updateDataWB(const QVector<qint16> &unit)
{
    DATA_SURFACE res{};
    QDateTime timestamp = QDateTime::currentDateTime();

    qDebug() << "updateDataWB" << unit.size();

    for (int i = 0; i < unit.size(); i++) {
        qDebug() << i << unit.value(i);
    }

    res.hv = unit.value(0);
    res.main_line = unit.value(35);
    res.power_line = unit.value(36);
    res.motor_voltage = unit.value(2);
    res.main_current = unit.value(1);

    surface_data[timestamp] = res;

    DATA_DOWNHOLLE data{};
    qint16 valBuf[2]{};
    int offset = 16;

    switch (1) {
    case 1:
        data.pressure = unit.value(17);
        data.temp = (unit.value(18)/10.0 + chartRWD->T500);
        data.humidity = unit.value(1);
        data.m_status = unit.value(7) & 1;
        data.m_run_direct = unit.value(7) & 2;
        data.m_speed = unit.value(15);
        data.m_voltage = unit.value(16);
        data.m_current = unit.value(7);

        valBuf[0] = unit.value(9);
        valBuf[1] = unit.value(8);
        data.m_count = *(qint32 *)valBuf;

        data.rwd_pos = unit.value(10) * 100.0;
        data.rwd_main_voltage = unit.value(4);
        data.rwd_driver_temperature = unit.value(11);
        data.rwd_error = unit.value(7) >> 8;
        break;
    case 2:
        data.pressure = unit.value(17 + offset);
        data.temp = (unit.value(18 + offset)/10.0 + chartRWD->T500);
        data.humidity = unit.value(4 + offset);
        data.m_status = unit.value(12 + offset);
        unit.value(13 + offset) ? data.m_run_direct = 2: data.m_run_direct = 1;
        data.m_speed = unit.value(15 + offset);
        data.m_voltage = unit.value(16 + offset);
        data.m_current = unit.value(7 + offset);

        valBuf[0] = unit.value(9 + offset);
        valBuf[1] = unit.value(8 + offset);
        data.m_count = *(qint32 *)valBuf;

        data.rwd_pos = unit.value(10 + offset) * 100.0;
        data.rwd_main_voltage = unit.value(6 + offset);
        data.rwd_driver_temperature = unit.value(11 + offset);
        data.rwd_error = unit.value(7 + offset) >> 8;
        break;
    default:
        break;
    }

    downholle_data[timestamp] = data;
}


void RWD::updateDataRWDDawnholle(const QModbusDataUnit &unit)
{
    DATA_DOWNHOLLE data{};
    QDateTime timestamp = QDateTime::currentDateTime();
    data.addres = this->getAdressRWD();

    data.pressure = unit.value(0);
    data.temp = unit.value(1);
    data.m_status = unit.value(7) & 1;
    if (data.m_status)
        data.m_status += (powerToStart) << 1;
    if (unit.value(7) & 1)
        data.m_run_direct = ((unit.value(7) & 2) >> 1) + 1;
    else
        data.m_run_direct = 0;
    data.m_speed = unit.value(8);
    data.m_voltage = unit.value(9);
    data.m_current = unit.value(10);

    quint16 valBuf[2] = {unit.value(12), unit.value(11)};
    data.m_count = *(qint32 *)valBuf;

    data.rwd_pos = unit.value(13);
    data.rwd_main_voltage = unit.value(14);
    data.rwd_driver_temperature = unit.value(15) >> 8;

//    qDebug() << unit.value(15);

    data.rwd_error = unit.value(7) >> 8;

    {
        data.vibro_x = unit.value(3) >> 8;
        data.vibro_y = unit.value(3) & 0x00ff;
        data.vibro_z = unit.value(4) >> 8;
        data.humidity = unit.value(4) & 0x00ff;
    }

    downholle_data[timestamp] = data;

    //    if (ui->pushButton_main_power->isChecked())
    //        mbdata_downholle_display[timestamp] = data;
    //    else
    //        mbdata_downholle_display[timestamp] = {};
}


void RWD::updateDataRWDDawnholle(std::map<QDateTime, DATA_DOWNHOLLE> &data)
{
    swap(data, downholle_data);
}


//void RWD::setName(QString name)
//{
//    chartRWD->setName(name);
//}

//   обновление данных на дисплее
void RWD::updateDisplay()
{
    if (surface_data.size())
    {
        ui->groupBox_surface->setTitle("Наземный модуль. Ver: " + QString::number(surface_data.begin()->second.hv));
        ui->pushButton_main_power->setChecked(surface_data.begin()->second.main_line);
        ui->pushButton_motor_power->setChecked(surface_data.begin()->second.power_line);
        ui->label_motor_voltage->setText(QString::number(surface_data.begin()->second.motor_voltage));
        ui->label_motor_current->setText(QString::number(surface_data.begin()->second.motor_current));
    }

    if (downholle_data.size())
    {
        quint64 t{};
        float tork = 0.0;
        for (const auto [time, data] : downholle_data)
        {
//            ui->groupBox_RWD->setTitle("RWD: - текущие значения");

            tab_RWD->insertRow(tab_RWD->rowCount());

            t = time.toSecsSinceEpoch();

            auto row = tab_RWD->rowCount()-1;
            tab_RWD->setRowHeight(row, 5);

            /*  данные для таблицы  */
            tab_RWD->setItem(row, 0, createItem(time.fromSecsSinceEpoch(t).toString("hh:mm:ss")));
            tab_RWD->setItem(row, 14, createItem(QString::number(data.pressure / 100.0)));
            tab_RWD->setItem(row, 13, createItem(QString::number((data.temp) / 10.0 - chartRWD->T500 / 10)));
            tab_RWD->setItem(row, 15, createItem(QString::number(data.humidity)));
            data.m_status & 1? tab_RWD->setItem(row, 1, createItem("#" + QString::number(data.addres) + " Вращ. " + QString::number(data.m_status >> 1))) :
                               tab_RWD->setItem(row, 1, createItem("#" + QString::number(data.addres) + " Стоп"));
            data.m_run_direct == 2 ? tab_RWD->setItem(row, 2, createItem("Закр.")) : tab_RWD->setItem(row, 2, createItem("Откр."));
            tab_RWD->setItem(row, 3, createItem(QString::number(data.m_speed)));

            const float k_average = 0.05;

            if (std::abs(data.m_speed))
                tork = ((data.m_voltage / 100.0) * (data.m_current / 1000.0) * 9.55 * 170 / (std::abs(data.m_speed) * 0.260)) * k_average + (1.0 - k_average) * ui->Tork->text().toFloat();

            const float kTork = 9.8 * 1.768388;

            ui->Tork->setText(QString::number(tork / kTork, 'f', 1));

            flagMove = data.m_speed == 0 ? false: true;

            {
                if (chartRWD->getTimer_start_status())
                {
                    if (data.m_speed == 0)
                        counterStopTimer++;
                    if (counterStopTimer > 3)
                    {
                        chartRWD->timerStop();
                        counterStopTimer = 0;
                    }
                }
                else
                    counterStopTimer = 0;
            }

            tab_RWD->setItem(row, 4, createItem(QString::number(data.m_voltage / 100.0)));
            tab_RWD->setItem(row, 5, createItem(QString::number(data.m_current)));
            tab_RWD->setItem(row, 6, createItem(QString::number(data.m_count)));
            tab_RWD->setItem(row, 7, createItem(QString::number(data.rwd_pos / 100.0)));
            //            tab_RWD->setItem(row, 8, createItem(QString::number(data.rwd_main_voltage / 100.0)));
            tab_RWD->setItem(row, 8, createItem(QString::number(tork / kTork, 'f', 1)));

            bool err_max_tork = false;
            // остановка движения при высокой нагрузке
            if (ui->max_tork->value())
                if (tork / kTork > 1.0 * ui->max_tork->value())
                {
                    on_pushButton_Stop_clicked();
                    err_max_tork = true;
                }

            tab_RWD->setItem(row, 9, createItem(QString::number(data.vibro_x / 10.0, 'f', 1)));
            tab_RWD->setItem(row, 10, createItem(QString::number(data.vibro_y / 10.0, 'f', 1)));
            tab_RWD->setItem(row, 11, createItem(QString::number(data.vibro_z / 10.0, 'f', 1)));

            tab_RWD->setItem(row, 12, createItem(QString::number(data.rwd_driver_temperature)));

            QString str_err{};
            if ((data.rwd_error & 1))
                str_err += "Hardward problem (b0)";
            if ((data.rwd_error & 2) >> 1)
                str_err += "--- (b1)";
            if ((data.rwd_error & 4) >> 2)
                str_err += "Перегрев (b2)";
            if ((data.rwd_error & 8) >> 3)
                str_err += "--- (b3)";
            if ((data.rwd_error & 16) >> 4)
                str_err += "Высокий ток дв. (b4)";
            if ((data.rwd_error & 32) >> 5)
                str_err += "Низкое напряжение (b5)";
            if ((data.rwd_error & 64) >> 6)
                str_err += "Высокое напряжение (b6)";
            if ((data.rwd_error & 128) >> 7)
                str_err += "--- (b7)";
            if (err_max_tork)
                str_err += "Высокая нагрузка редуктора";

            tab_RWD->setItem(row, 16, createItem(str_err));

            tab_RWD->scrollToItem(tab_RWD->item(row, 0));

            if (ui->pushButton_start_max->isChecked())
            {
                // определение максимального значения во время теста
                max_volume.down.m_voltage = std::max(max_volume.down.m_voltage, data.m_voltage);
                max_volume.down.m_current = std::max(max_volume.down.m_current, data.m_current);
                max_volume.down.rwd_driver_temperature = std::max(max_volume.down.rwd_driver_temperature, data.rwd_driver_temperature);
                max_volume.down.temp = std::max(max_volume.down.temp, data.temp);
                max_volume.down.pressure = std::max(max_volume.down.pressure, data.pressure);
                float max_tork = std::max(tork / kTork, ui->label_max_rwd_tork->text().toFloat());

                //                ui->label_max_m_voltage->setText(QString::number(max_volume.down.m_voltage / 100));
                ui->label_max_m_current->setText(QString::number(max_volume.down.m_current));
                ui->label_max_rwd_tork->setText(QString::number(max_tork, 'f', 1));
                //                ui->label_max_rwd_pow_voltage->setText(QString::number(max_volume.down.rwd_pow_voltage / 100));
                ui->label_max_temperature->setText(QString::number(max_volume.down.rwd_driver_temperature));
                ui->label_max_press->setText(QString::number(max_volume.down.pressure / 100.0));
            }
            else
            {
                max_volume.down.m_voltage = data.m_voltage;
                max_volume.down.m_current = data.m_current;
                max_volume.down.rwd_driver_temperature = data.rwd_driver_temperature;
                max_volume.down.temp = data.temp;
                max_volume.down.pressure = data.pressure;
                ui->label_max_rwd_tork->setText("0.0");
            }

            /*  данные для графика  */
            DATA_DOWNHOLLE res{};
            res.pressure = data.pressure;
            res.temp = data.temp;
            res.humidity = data.humidity;
            res.m_status = data.m_status;
            res.m_speed = data.m_speed;
            res.m_voltage = data.m_voltage;
            res.m_current = data.m_current;
            res.rwd_pos = data.rwd_pos;
            res.rwd_driver_temperature = data.rwd_driver_temperature;
            res.rwd_main_voltage = tork / kTork * 100; // временно в график напряжение связи записать график нагрузки
            res.rwd_error = data.rwd_error;
            res.m_count = data.m_count;

            res.vibro_x = data.vibro_x;
            res.vibro_y = data.vibro_y;
            res.vibro_z = data.vibro_z;

            chartRWD->update(res, time);

            ui->progressBar_RWD_position->setValue(res.rwd_pos / 100);

        }

    }

    //   таймер работы двигателя

    if (flagMove)
    {
        auto finish = QDateTime::fromSecsSinceEpoch(QDateTime::currentDateTime().toSecsSinceEpoch() - timeStart.toSecsSinceEpoch());
        ui->label_timeMove->setText(finish.toString("mm:ss"));
    }

    downholle_data.clear();
    surface_data.clear();
}

int RWD::getAdressRWD()
{
    return ui->comboBox_id_RWD->currentIndex() + 1;
}


std::map<QDateTime, DATA_DOWNHOLLE> RWD::getRWDDownData()
{
    return downholle_data;
}

std::map<QDateTime, DATA_SURFACE> RWD::getRWDSurfData()
{
    return surface_data;
}

int RWD::getPowerStart()
{
    return powerToStart;
}

std::vector<QString> RWD::getLegendData()
{
    return chartRWD->getLegendData();
}

//QString RWD::getNameChart()
//{
//    return chartRWD->getName();
//}

void RWD::clearChart()
{
    chartRWD->clear();
}

void RWD::resizeChartX(QDateTime time_start, QDateTime time_end)
{
    chartRWD->resizeX(time_start, time_end);
}

QTableWidgetItem *RWD::createItem(const QString &str)
{
    QFont font;
    font.setPointSize(8); // this for setting font size

    auto item = new QTableWidgetItem(str);
    item->setTextAlignment(Qt::AlignHCenter);
    item->setFont(font);
    return item;
}


void RWD::on_dial_RWD_power_sliderMoved(int position)
{
    ui->label_RWD_power->setText(QString::number(position * 10));
}


//void RWD::on_dial_RWD_position_sliderMoved(int position)
//{
//    ui->label_RWD_position->setText(QString::number(position));
//}


void RWD::on_pushButton_Stop_clicked()
{
    ui->pushButton_pos0->setChecked(false);
    ui->pushButton_pos1->setChecked(false);
    ui->pushButton_pos2->setChecked(false);
    ui->pushButton_pos3->setChecked(false);
    ui->pushButton_Forvard->setChecked(false);
    ui->pushButton_Revers->setChecked(false);
    ui->pushButton_Start->setChecked(false);
//    emit clickStop(ui->spinBox_id_RWD->value());
    emit clickStop(getAdressRWD());
}

void RWD::on_pushButton_Start_clicked()
{
    if (!flagMove)
        timeStart = QDateTime::currentDateTime();
    ui->pushButton_Start->setChecked(true);
    int pos = ui->spinBox_RWD_position->value();
//    emit clickStartPosition(ui->spinBox_id_RWD->value(), pos, ui->label_RWD_power->text().toInt());
    emit clickStartPosition(getAdressRWD(), pos, ui->label_RWD_power->text().toInt());
    powerToStart = ui->label_RWD_power->text().toInt()  / 10;
}

void RWD::jobStoptRWD()
{
    ui->dial_RWD_power->setEnabled(true);
//    ui->dial_RWD_position->setEnabled(true);
    ui->pushButton_Start->setEnabled(true);
    ui->spinBox_TimeRotation->setEnabled(true);
    ui->pushButton_Forvard->setEnabled(true);
    ui->pushButton_Revers->setEnabled(true);
//    ui->spinBox_id_RWD->setEnabled(true);
    ui->comboBox_id_RWD->setEnabled(true);
}

void RWD::jobStartRWD(int speed, int position)
{
    {
        ui->dial_RWD_power->setEnabled(false);
//        ui->dial_RWD_position->setEnabled(false);
        ui->pushButton_Start->setEnabled(false);
        ui->spinBox_TimeRotation->setEnabled(false);
        ui->pushButton_Forvard->setEnabled(false);
        ui->pushButton_Revers->setEnabled(false);
//        ui->spinBox_id_RWD->setEnabled(false);
    }

    emit clickPower(1, 1);
    timer_display_move_RWD->start(4000);
    chartRWD->timerStart(QDateTime::currentDateTime());
//    emit clickStartPosition(ui->spinBox_id_RWD->value(), position, speed);
    emit clickStartPosition(getAdressRWD(), position, speed);
    timeStart = QDateTime::currentDateTime();
}

void RWD::jobStopRWD()
{
    if (downholle_data.size())
    {
        auto it_end = downholle_data.end();
        it_end--;
        if (!it_end->second.m_status)
            chartRWD->timerStop();
    }
}

void RWD::clearData()
{
    this->clearChart();

    while (tab_RWD->rowCount())
        tab_RWD->removeRow(0);
}


//void RWD::on_pushButton_main_power_clicked()
//{
//    emit clickPower(ui->pushButton_main_power->isChecked(), ui->pushButton_motor_power->isChecked());
//}


//void RWD::on_pushButton_motor_power_clicked()
//{
//    emit clickPower(ui->pushButton_main_power->isChecked(), ui->pushButton_motor_power->isChecked());
//}


//void RWD::on_pushButton_StopTime_clicked()
//{
//    this->on_pushButton_Stop_clicked();
//}


void RWD::on_pushButton_Revers_clicked()
{
    int time = ui->spinBox_TimeRotation->text().toInt();
    int power = ui->label_RWD_power->text().toInt();
    ui->pushButton_Forvard->setChecked(false);
//    emit clickStartTime(ui->spinBox_id_RWD->value(), time, 0, power);
    emit clickStartTime(getAdressRWD(), time, 0, power);

    if (!flagMove)
        timeStart = QDateTime::currentDateTime();
}


void RWD::on_pushButton_Forvard_clicked()
{
    int time = ui->spinBox_TimeRotation->text().toInt();
    int power = ui->label_RWD_power->text().toInt();
    ui->pushButton_Revers->setChecked(false);
    emit clickStartTime(getAdressRWD(), time, 1, power);

    if (!flagMove)
        timeStart = QDateTime::currentDateTime();
}


void RWD::on_dial_RWD_power_valueChanged(int value)
{
    ui->label_RWD_power->setText(QString::number(value * 10));
}


void RWD::on_pushButton_motor_power_clicked(bool checked)
{
    emit clickPower(ui->pushButton_main_power->isChecked(), checked);
}


void RWD::on_pushButton_main_power_clicked(bool checked)
{
    emit clickPower(checked, ui->pushButton_motor_power->isChecked());
}


void RWD::on_spinBox_RWD_position_valueChanged(int arg1)
{
    ui->pushButton_pos0->setChecked(false);
    ui->pushButton_pos1->setChecked(false);
    ui->pushButton_pos2->setChecked(false);
    ui->pushButton_pos3->setChecked(false);
}


void RWD::on_pushButton_pos0_clicked()
{
    for (auto i = 0; i < ui_position->count(); i++)
        if ( ui_position->itemAt(i)->widget()->objectName() == "groupBox_position")
            for (auto j = 0; j < ui_position->itemAt(i)->widget()->children().count(); j++)
                if (ui_position->itemAt(i)->widget()->children().at(j)->objectName() == "spinBox_pos0")
                {
                    auto v =  static_cast<QSpinBox*>(ui_position->itemAt(i)->widget()->children().at(j))->value();
                    ui->spinBox_RWD_position->setValue(v);
                }
    ui->pushButton_pos0->setChecked(true);
    ui->pushButton_pos1->setChecked(false);
    ui->pushButton_pos2->setChecked(false);
    ui->pushButton_pos3->setChecked(false);
}


void RWD::on_pushButton_pos1_clicked()
{
    for (auto i = 0; i < ui_position->count(); i++)
        if ( ui_position->itemAt(i)->widget()->objectName() == "groupBox_position")
            for (auto j = 0; j < ui_position->itemAt(i)->widget()->children().count(); j++)
                if (ui_position->itemAt(i)->widget()->children().at(j)->objectName() == "spinBox_pos1")
                {
                    auto v =  static_cast<QSpinBox*>(ui_position->itemAt(i)->widget()->children().at(j))->value();
                    ui->spinBox_RWD_position->setValue(v);
                }
    ui->pushButton_pos1->setChecked(true);
    ui->pushButton_pos0->setChecked(false);
    ui->pushButton_pos2->setChecked(false);
    ui->pushButton_pos3->setChecked(false);
}


void RWD::on_pushButton_pos2_clicked()
{
    for (auto i = 0; i < ui_position->count(); i++)
        if ( ui_position->itemAt(i)->widget()->objectName() == "groupBox_position")
            for (auto j = 0; j < ui_position->itemAt(i)->widget()->children().count(); j++)
                if (ui_position->itemAt(i)->widget()->children().at(j)->objectName() == "spinBox_pos2")
                {
                    auto v =  static_cast<QSpinBox*>(ui_position->itemAt(i)->widget()->children().at(j))->value();
                    ui->spinBox_RWD_position->setValue(v);
                }
    ui->pushButton_pos2->setChecked(true);
    ui->pushButton_pos1->setChecked(false);
    ui->pushButton_pos0->setChecked(false);
    ui->pushButton_pos3->setChecked(false);
}


void RWD::on_pushButton_pos3_clicked()
{
    for (auto i = 0; i < ui_position->count(); i++)
        if ( ui_position->itemAt(i)->widget()->objectName() == "groupBox_position")
            for (auto j = 0; j < ui_position->itemAt(i)->widget()->children().count(); j++)
                if (ui_position->itemAt(i)->widget()->children().at(j)->objectName() == "spinBox_pos3")
                {
                    auto v =  static_cast<QSpinBox*>(ui_position->itemAt(i)->widget()->children().at(j))->value();
                    ui->spinBox_RWD_position->setValue(v);
                }
    ui->pushButton_pos3->setChecked(true);
    ui->pushButton_pos1->setChecked(false);
    ui->pushButton_pos2->setChecked(false);
    ui->pushButton_pos0->setChecked(false);
}
