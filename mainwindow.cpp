#include "mainwindow.h"
//#include "alarmwindow.h"
#include "settingsdialog.h"
#include "ui_mainwindow.h"
#include <QDebug>
#include <QLabel>
#include <QMessageBox>
#include <QModbusRtuSerialMaster>
#include <QStringList>
#include <QTimer>
#include <string.h>
#include <fcntl.h>
#include <QSqlRecord>
#include "constants.h"

#include <QSettings>


using namespace std;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_ui(new Ui::MainWindow),
      settingsPortDevises(new SettingsDialog),
      m_status(new QLabel),
      m_serial_rwd(new QSerialPort(this))
{
    m_ui->setupUi(this);

    this->setWindowTitle(QDir::currentPath());

    dbQSql = QSqlDatabase::addDatabase("QSQLITE");

    setWindowTitle("Управление RWD");
    for (int i = 0; i < m_ui->tabWidget->count(); i++)
        m_ui->tabWidget->setTabVisible(i, false);


    m_ui->tabWidget->setTabVisible(0, true);
    timer_MBread_rwd = new QTimer();
    timer_RWD_stop = new QTimer();
    timer_RWD_calibr = new QTimer();

    auto chart = m_ui->verticalLayout_chart_RWD->layout();
    auto tabl = m_ui->verticalLayout_tab_RWD->layout();
    auto position = m_ui->verticalLayout_position_RWD->layout();

    QSettings users ("ini/position_adjustment.ini", QSettings::IniFormat);
    users.setIniCodec("UTF-8");
    QString str = users.value("pos0").toString();
    m_ui->spinBox_pos0->setValue(str.toUInt());
     str = users.value("pos1").toString();
    m_ui->spinBox_pos1->setValue(str.toUInt());
     str = users.value("pos2").toString();
    m_ui->spinBox_pos2->setValue(str.toUInt());
     str = users.value("pos3").toString();
    m_ui->spinBox_pos3->setValue(str.toUInt());

    controlRWD = new RWD(chart, tabl, position);

    m_ui->verticalLayout_RWD->addWidget(controlRWD);
    timer_display_update = new QTimer();

    timer_display_update->start(1000);
    m_ui->statusbar->addWidget(m_status);

    initActionsConnections();

    m_ui->tabWidget->setTabVisible(1, true);
    m_ui->tabWidget->setTabVisible(2, true);
    m_ui->tabWidget->setTabVisible(3, true);

    date_selection = new Date_selection(nullptr);
    date_selection->setModal(true);
    date_selection->setWindowTitle("Выбор периода отчета");
}

MainWindow::~MainWindow() { delete m_ui; }


bool MainWindow::createQueryRWDSurface(QSqlDatabase &db, QDateTime timestamp, DATA_SURFACE &data)
{
    db.close();
    db.setDatabaseName(DB_PATCH_RWD);
    if (!db.open()) {
        qDebug() << "База данных rwd не открыта";
        statusBar()->showMessage(db.lastError().text(), 10000);
    }

    QString str;
    str = strF_strTable_RWD_surface.arg(timestamp.toString("yyyy-MM-dd hh:mm:ss"))
            .arg(QString::number(data.motor_voltage))
            .arg(QString::number(data.main_current))
            .arg(QString::number(data.main_line))
            .arg(QString::number(data.power_line));


    QSqlQuery *query = new QSqlQuery(db);
    if (query->exec(strTable_RWD_surface))
        qDebug() << "В базе rwd нет таблицы Surface";

    if (!query->exec(str))
    {
        statusBar()->showMessage("Нельзя вставить запись в таблицу Surface", 10000);
        return true;
    }
    return false;
}


bool MainWindow::createQueryRWDDown(QSqlDatabase &db, QDateTime timestamp, DATA_DOWNHOLLE &data)
{
    db.close();
    db.setDatabaseName(DB_PATCH_RWD);
    if (!db.open()) {
        qDebug() << "База данных rwd не открыта";
        statusBar()->showMessage(db.lastError().text(), 10000);
    }

    QString str;
    str = strF_strTable_down.arg(timestamp.toString("yyyy-MM-dd hh:mm:ss"))
            .arg(QString::number(data.addres))
            .arg(QString::number(data.m_status))
            .arg(QString::number(data.m_speed))
            .arg(QString::number(data.m_voltage))
            .arg(QString::number(data.m_current))
            .arg(QString::number(data.m_count))
            .arg(QString::number(data.rwd_pos))
            .arg(QString::number(data.rwd_main_voltage))
            .arg(QString::number(data.rwd_driver_temperature))
            .arg(QString::number(data.temp))
            .arg(QString::number(data.pressure))
            .arg(QString::number(data.humidity))
            .arg(QString::number(data.rwd_error))
            .arg(QString::number(data.vibro_x))
            .arg(QString::number(data.vibro_y))
            .arg(QString::number(data.vibro_z));

    QSqlQuery *query = new QSqlQuery(db);
    if (query->exec(strTable_RWD_down))
        qDebug() << "В базе rwd нет таблицы Downhole";

    if (!query->exec(str))
    {
        statusBar()->showMessage("Нельзя вставить запись в таблицу Downhole", 10000);
        return true;
    }
    return false;
}


void MainWindow::on_open_SQL_RWD_triggered()
{
    Date_selection::date dat{};

    date_selection->show();

    if (date_selection->exec() == QDialog::Accepted){
        dat = date_selection->getDateReport();
    }
    else
        return;

    dbQSql.setDatabaseName(DB_PATCH_RWD);

    if (!dbQSql.open()) {
        qDebug() << "База данных rwd не открыта";
        statusBar()->showMessage(dbQSql.lastError().text(), 10000);
        return;
    }

    QSqlQuery query =  QSqlQuery(dbQSql);
    QString sel_RWD_dow = "SELECT DateTime, Адрес, Статус, Скорость, Двигатель_напряжение, Двигатель_ток, Ротор, Клапан, Связь_напряжение, Температура_driver, Температура, Давление, Влажность, Ошибки, Ускорение_X, Ускорение_Y, Ускорение_Z FROM Downhole WHERE DateTime BETWEEN '" + dat.begin + "' and '" + dat.end + "'";

    if (!query.exec(sel_RWD_dow))
    {
        QString sel_RWD_dow_old = "SELECT DateTime, Адрес, Статус, Скорость, Двигатель_напряжение, Двигатель_ток, Ротор, Клапан, Связь_напряжение, Питание, Температура, Давление, Влажность, Ошибки FROM Downhole WHERE DateTime BETWEEN '" + dat.begin + "' and '" + dat.end + "'";
        if (!query.exec(sel_RWD_dow_old))
            statusBar()->showMessage("Нельзя прочитать запись из таблицы Downhole", 10000);
    }

    std::map<QDateTime, DATA_DOWNHOLLE> downholle_data{}; // время +  данные подземного RWD
    while (query.next())
    {
        QDateTime time = query.value(0).toDateTime();
        DATA_DOWNHOLLE data{};
        data.addres = query.value(1).toInt();
        data.m_status = query.value(2).toInt();
        data.m_speed = query.value(3).toInt();
        data.m_voltage = query.value(4).toInt();
        data.m_current = query.value(5).toInt();
        data.m_count = query.value(6).toInt();
        data.rwd_pos = query.value(7).toInt();
        data.rwd_main_voltage = query.value(8).toInt();
        data.rwd_driver_temperature = query.value(9).toInt();
        data.temp = query.value(10).toInt();
        data.pressure = query.value(11).toInt();
        data.humidity = query.value(12).toInt();
        data.rwd_error = query.value(13).toInt();
        data.vibro_x = query.value(14).toInt();
        data.vibro_y = query.value(15).toInt();
        data.vibro_z = query.value(16).toInt();
        downholle_data[time] = data;
    }

    dataRWDToCSV.clear();
    dataRWDToCSV = downholle_data;
    controlRWD->updateDataRWDDawnholle(downholle_data);

    dbQSql.close();
    m_ui->tabWidget->setCurrentIndex(0);
}


void MainWindow::on_actionRWD_clear_triggered()
{
    controlRWD->clearData();
}


void MainWindow::on_save_log_RWD_triggered()
{
    if (!dataRWDToCSV.empty())
        exportDataToCSV(dataRWDToCSV);
}


/*  экспорт результата RWD в формат CSV  */
bool MainWindow::exportDataToCSV(std::map<QDateTime, DATA_DOWNHOLLE> data) {

    QDateTime timestamp = data.begin()->first;
    QString name = timestamp.toString("dd.MM.yyyy_hh.mm");
    QString fileName{};

    name = "log/CSV/" + name + "_RWD";
    fileName = QFileDialog::getSaveFileName(this, tr("Сохранить тест"), name, "CSV(*.csv);;All Files (*.*)");
    if (fileName.isNull()) {
        return false;
    }

#ifndef AVERAGE
    QString str = "Time h:mm:sec\t, Адрес\t, Статус\t, Скорость\t, Двигатель_напряжение\t, Двигатель_ток\t, Ротор\t, Клапан\t, Связь_напряжение\t, Температура_driver\t, Температура\t, Давление\t, Влажность\t, Ошибки\t, Ускорение_X\t, Ускорение_Y\t, Ускорение_Z\n";
#endif

    std::ofstream output(fileName.toLocal8Bit().constData());
    output << str.toStdString();

    str.clear();

#ifdef AVERAGE

    const float K = 0.01;
    double av_speed = std::abs(data.begin()->second.m_speed);
    double   av_cur = std::abs(data.begin()->second.m_current);

    for (const auto &[date, dat] : data) {
        av_speed = (1 - K) * av_speed + K * std::abs(dat.m_speed);
        av_cur = (1 - K) * av_cur + K * std::abs(dat.m_current);
        str += date.toString(stend::TIME_FORMAT_SEC) + "\t";
        str +=  QString::number(av_speed, 10, 0) + "\t" + QString::number(av_cur, 10, 0) + "\n";
    }
#endif

    for (const auto &[date, dat] : data) {
        str += date.toString(time_format::TIME_FORMAT_SEC) + "\t";
        str +=  QString::number(dat.addres) + "\t" + QString::number(dat.m_status) + "\t" +
                QString::number(dat.m_speed) + "\t" + QString::number(dat.m_voltage / 100.0) + "\t" +
                QString::number(dat.m_current) + "\t" + QString::number(dat.m_count) + "\t" +
                QString::number(dat.rwd_pos) + "\t" + QString::number(dat.rwd_main_voltage / 100.0) + "\t" +
                QString::number(dat.rwd_driver_temperature) + "\t" + QString::number((dat.temp - 500) / 10.0) + "\t" +
                QString::number(dat.pressure / 100.0) + "\t" + QString::number(dat.humidity) + "\t" +
                QString::number(dat.rwd_error) + "\t" + QString::number(dat.vibro_x / 10.0) + "\t" +
                QString::number(dat.vibro_y / 10.0) + "\t" + QString::number(dat.vibro_z / 10.0) + "\t" + "\n";
    }

    output << str.toStdString();
    return true;
}

/*  загрузка лога RWD и вывод графика по нему  */
void MainWindow::on_openlog_RWD_Csv_triggered()
{
    QString file_name;
    file_name = QFileDialog::getOpenFileName(this, "Выбрать тест", "log/CSV/", "CSV (*.csv);; All files (*.*);");

    if (file_name.isNull()) {
        statusBar()->showMessage(tr("Файл с данными не выбран"), 10000);
        return;
    }

    std::map<QDateTime, QVector<QString>> table = load_table_string(file_name, time_format::TIME_FORMAT_SEC);

        if (table.empty()) {
            statusBar()->showMessage(tr("Невозможно загрузить таблицу"), 10000);
            return;
        }

        for (const auto &[date, vec_value] : table) {
            if (!date.isValid()) {
                statusBar()->showMessage(tr("Неверные даты в загруженной таблице"), 10000);
                return;
            }
        }

    //        controlRWD->updateDataRWDDawnholle(table, file_name);
    std::map<QDateTime, DATA_DOWNHOLLE> downholle_data{}; // время +  данные подземного RWD       


    for  (auto [time, dat] : table)
    {
        DATA_DOWNHOLLE data{};
        data.addres = dat.at(0).toInt();
        data.m_status = dat.at(1).toInt();
        data.m_speed = dat.at(2).toInt();
        data.m_voltage = dat.at(3).toFloat() * 100;
        data.m_current = dat.at(4).toInt();
        data.m_count = dat.at(5).toInt();
        data.rwd_pos = dat.at(6).toInt();
        data.rwd_main_voltage = dat.at(7).toFloat() * 100 ;
        data.rwd_driver_temperature = dat.at(8).toInt();
        data.temp = dat.at(9).toFloat() * 10 + 500;
        data.pressure = dat.at(10).toFloat() * 100;
        data.humidity = dat.at(11).toFloat();
        data.rwd_error = dat.at(12).toInt();
        data.vibro_x = dat.at(13).toFloat() * 10;
        data.vibro_y = dat.at(14).toFloat() * 10;
        data.vibro_z = dat.at(15).toFloat() * 10;
        downholle_data[time] = data;       
    }

    controlRWD->updateDataRWDDawnholle(downholle_data);
    m_ui->tabWidget->setCurrentIndex(0);
}


bool MainWindow::new_connect_tcp(const QString &addres, quint16 port, QModbusClient *modbus_devise)
{
    if (modbus_devise->state() == QModbusDevice::UnconnectedState){
        const QUrl url = QUrl::fromUserInput(addres + ":" + QString::number(port));
        modbus_devise->setConnectionParameter(QModbusDevice::NetworkPortParameter, url.port());
        modbus_devise->setConnectionParameter(QModbusDevice::NetworkAddressParameter, url.host());
        if (!modbus_devise->connectDevice()){
            delete modbus_devise;
            modbus_devise = nullptr;
            return false;
        }
    }
    return true;
}


void MainWindow::responseWB()
{
    QModbusReply *lastRequest = qobject_cast<QModbusReply *>(sender());
    if (!lastRequest) return;
    if (lastRequest->error() == QModbusDevice::TimeoutError)
    {
        statusBar()->showMessage(lastRequest->errorString(), 10000);
        return;
    }
    if (lastRequest->error() == QModbusDevice::NoError){
        if (lastRequest->serverAddress() == ADRESS_WB_RWD)
            for (uint i = 0; i < lastRequest->result().valueCount(); i++)
                dataMB_WB.push_back(lastRequest->result().value(i));
    }
    else
    {
        statusBar()->showMessage(lastRequest->errorString(), 10000);
    }
}


void MainWindow::responseWBCoils()
{
    QModbusReply *lastRequest = qobject_cast<QModbusReply *>(sender());
    if (!lastRequest) return;
    if (lastRequest->error() == QModbusDevice::TimeoutError)
    {
        statusBar()->showMessage(lastRequest->errorString(), 10000);
        return;
    }
    if (lastRequest->error() == QModbusDevice::NoError){
        if (lastRequest->serverAddress() == ADRESS_WB_RWD)
            for (uint i = 0; i < lastRequest->result().valueCount(); i++)
                dataMB_WB.push_back(lastRequest->result().value(i));
        controlRWD->updateDataWB(dataMB_WB);
        dataMB_WB.clear();
    }
    else
    {
        statusBar()->showMessage(lastRequest->errorString(), 10000);
    }
}


void MainWindow::about() {
    QMessageBox::about(this, tr("Управление RWD"), tr(""));
}


// обновление данных на дисплее
void MainWindow::slotTimerDisplayUpdate()
{
    controlRWD->updateDisplay();
}


void MainWindow::openSerialPorts() {
    const SettingsDialog::Settings p = settingsPortDevises->settings();

    if (p.connectRWDCom) {
        m_serial_rwd->setPortName(p.serialPortRWD);
        m_serial_rwd->setBaudRate(p.baudRate);
        m_serial_rwd->setDataBits(p.dataBits);
        m_serial_rwd->setParity(p.parity);
        m_serial_rwd->setStopBits(p.stopBits);
        m_serial_rwd->setFlowControl(p.flowControl);
        if (p.serialPortRWD != "Not connected") {
            m_serial_rwd->open(QIODevice::ReadWrite);
            timer_MBread_rwd->start(PERIOD_UPDATE_RWD);
            controlRWD->setOpenPort();
            MBDeviceRWD = new QModbusRtuSerialMaster(this);
            connect(MBDeviceRWD, &QModbusClient::errorOccurred, [this](QModbusDevice::Error) {statusBar()->showMessage(MBDeviceRWD->errorString(), 10000);});
            m_ui->tabWidget->setTabVisible(1, true);
        }
    }
    else if (p.serialPortRWD != "Not connected")
    {
        modbusWB = new QModbusTcpClient(this);
        new_connect_tcp(p.adresWB, MB_TCP_PORT.toInt(), modbusWB);
        controlRWD->setOpenPort();
        timer_MBread_rwd->start(PERIOD_UPDATE_RWD);
        m_ui->tabWidget->setTabVisible(1, false);
    }

    m_ui->action_connect->setEnabled(false);
    m_ui->action_disconnect->setEnabled(true);
    m_ui->action_set_mb110->setEnabled(false);
}


void MainWindow::closeSerialPorts() {

    if (m_serial_rwd->isOpen())
        m_serial_rwd->close();

    m_ui->action_connect->setEnabled(true);
    m_ui->action_disconnect->setEnabled(false);
    m_ui->action_set_mb110->setEnabled(true);

    statusBar()->showMessage(tr("Disconnected"));

    timer_MBread_rwd->stop();
    delete MBDeviceRWD;
    MBDeviceRWD = nullptr;
    controlRWD->setClosePort();
}

void MainWindow::connecMBRWD() {
    if (settingsPortDevises->settings().connectRWDCom)
    {
        if (!MBDeviceRWD)
            return;

        if (m_serial_rwd->isOpen())
            m_serial_rwd->close();

        if (MBDeviceRWD->state() != QModbusDevice::ConnectedState) {
            MBDeviceRWD->setConnectionParameter(QModbusDevice::SerialPortNameParameter, m_serial_rwd->portName());
            MBDeviceRWD->setConnectionParameter(QModbusDevice::SerialParityParameter, m_serial_rwd->parity());
            MBDeviceRWD->setConnectionParameter(QModbusDevice::SerialBaudRateParameter, m_serial_rwd->baudRate());
            MBDeviceRWD->setConnectionParameter(QModbusDevice::SerialDataBitsParameter, m_serial_rwd->dataBits());
            MBDeviceRWD->setConnectionParameter(QModbusDevice::SerialStopBitsParameter, m_serial_rwd->stopBits());
            MBDeviceRWD->setTimeout(TIMEOUT_RWD);
            MBDeviceRWD->setNumberOfRetries(1);

            if (!MBDeviceRWD->connectDevice()) {
                statusBar()->showMessage(tr("Connect failed: ") + MBDeviceRWD->errorString(), 10000);
            }
        }
    }
    else {
        if (!modbusWB)
            return;

        if (!new_connect_tcp(settingsPortDevises->settings().adresWB, MB_TCP_PORT.toInt(), modbusWB))
        {
            new_connect_tcp(settingsPortDevises->settings().adresWB, MB_TCP_PORT.toInt(), modbusWB);
            statusBar()->showMessage(tr("Connect failed: ") + modbusWB->errorString(), 10000);
        }
    }
}


void MainWindow::sendStopRWD(int layer)
{
    writeStopRWD(layer);
}


void MainWindow::sendStartRWDPosition(int layer, int position, int power)
{
    if (settingsPortDevises->settings().connectRWDCom) {

        sendStopRWD(layer);

        quint16 c = (0x01 << 7 | 0x01 << 5 | power / 10) << 8;
        write(layer, 0x20, {c, static_cast<quint16>(position * 100)}, MBDeviceRWD);
    }
    else {}
}


void MainWindow::sendStartRWDTime(int layer, int time, int direction, int power)
{
    if (settingsPortDevises->settings().connectRWDCom) {
        //        if (m_serial_rwd->isOpen()) {
        quint16 c = (direction << 7 | 0x02 << 5 | power / 10) << 8;
        write(layer, 0x20, {c, static_cast<quint16>(time)}, MBDeviceRWD);
//        statusBar()->showMessage(QString::number(layer, 16) +  QString::number(0x20, 16) + QString::number(c, 16) + QString::number(static_cast<quint16>(time),16), 10000);
    }
    else {}
}


void MainWindow::sendDownhollePowerOff(bool main, bool power)
{
    write(ADRESS_RWD_SURFACE, 0x01, {main, power, 0x00}, MBDeviceRWD);
//    statusBar()->showMessage(QString::number(ADRESS_RWD_SURFACE, 16) +  QString::number(0x01, 16) + QString::number(main, 16) + QString::number(power, 16));
}


void MainWindow::write(quint8 layer, quint16 start_reg, const QVector<quint16> &data, QModbusClient *modbus_devise)
{
    buf_send_RWD.push_back({layer, start_reg, data, modbus_devise});
}


void MainWindow::writeStopRWD(quint8 layer)
{
    if (MBDeviceRWD == nullptr) {
        return;
    }

    if (settingsPortDevises->settings().connectRWDCom) {
        command_mb[0] = layer;
        command_mb[1] = 0x10;
        command_mb[2] = 0x00;
        command_mb[3] = 0x22;
        command_mb[4] = 0x00;
        command_mb[5] = 0x01;
        command_mb[6] = 0x02;
        command_mb[7] = 0x00;
        command_mb[8] = 0x00;
        command_mb[9] = crc(command_mb, 9);
        command_mb[10] = crc(command_mb, 9) >> 8;

        timer_MBread_rwd->stop();
        MBDeviceRWD->disconnectDevice();

        if (m_serial_rwd->isOpen())
            m_serial_rwd->close();

        timer_RWD_stop->start(1000);
    }
}


void MainWindow::slotStopRWD()
{
    if (!m_serial_rwd->isOpen())
        m_serial_rwd->open(QIODevice::ReadWrite);

    //    if (!m_serial_rwd->isOpen())
    {
        m_serial_rwd->write((char*)command_mb, 11);

        timer_MBread_rwd->start(PERIOD_UPDATE_RWD);
        timer_RWD_stop->stop();
    }
}


void MainWindow::on_pushButton_set_0_clicked()
{
    timer_MBread_rwd->stop();
    MBDeviceRWD->disconnectDevice();

    if (m_serial_rwd->isOpen())
        m_serial_rwd->close();

    command_mb[0] = m_ui->spinBox_layer_Id->value();
    command_mb[1] = 0x10;
    command_mb[2] = 0x00;
    command_mb[3] = 0x23;
    command_mb[4] = 0x00;
    command_mb[5] = 0x01;
    command_mb[6] = 0x02;
    command_mb[7] = 0x00;
    command_mb[8] = 0x00;
    command_mb[9] = crc(command_mb, 9);
    command_mb[10] = crc(command_mb, 9) >> 8;

    timer_RWD_stop->start(1000);
}


void MainWindow::on_pushButton_sert_100_clicked()
{
    timer_MBread_rwd->stop();
    MBDeviceRWD->disconnectDevice();

    if (m_serial_rwd->isOpen())
        m_serial_rwd->close();

    command_mb[0] = m_ui->spinBox_layer_Id->value();
    command_mb[1] = 0x10;
    command_mb[2] = 0x00;
    command_mb[3] = 0x23;
    command_mb[4] = 0x00;
    command_mb[5] = 0x01;
    command_mb[6] = 0x02;
    command_mb[7] = 0x00;
    command_mb[8] = 0x01;
    command_mb[9] = crc(command_mb, 9);
    command_mb[10] = crc(command_mb, 9) >> 8;

    timer_RWD_stop->start(1000);
}

/*  запрос данных RWD (Modbus) */
void MainWindow::slotTimerReadMBRWD() {

    if (!settingsPortDevises->settings().connectRWDCom)
    {
        if(!modbusWB)
            return;
        if (modbusWB->state() == QModbusDevice::ConnectedState) {
            QModbusDataUnit readInputRegisters = QModbusDataUnit(QModbusDataUnit::InputRegisters, 100, 20);
            QModbusReply *lastRequestInputRegisters = modbusWB->sendReadRequest(readInputRegisters, ADRESS_WB_RWD);
            connect(lastRequestInputRegisters, &QModbusReply::finished, this, &MainWindow::responseWB);
            QModbusDataUnit readInputCoils = QModbusDataUnit(QModbusDataUnit::Coils, 0, 9);
            QModbusReply *lastRequestCoils = modbusWB->sendReadRequest(readInputCoils, ADRESS_WB_RWD);
            connect(lastRequestCoils, &QModbusReply::finished, this, &MainWindow::responseWBCoils);
            return;
        }
    }
    else
    {
        timer_MBread_rwd->stop();
        connecMBRWD();

        {
            if (buf_send_RWD.size())
            {
                QModbusDataUnit writeUnit = QModbusDataUnit(QModbusDataUnit::HoldingRegisters, buf_send_RWD.front().start_reg, buf_send_RWD.front().data.size());
                writeUnit.setValues(buf_send_RWD.front().data);

                if (QModbusReply *lastRequest = buf_send_RWD.front().modbus_devise->sendWriteRequest(writeUnit, buf_send_RWD.front().adress)) {
                    if (!lastRequest->isFinished()) {
                        if (lastRequest->error() == QModbusDevice::ProtocolError) {
                            statusBar()->showMessage(tr("Write response error: %1 (Mobus exception: 0x%2)").
                                                     arg(lastRequest->errorString()).arg(lastRequest->rawResult().exceptionCode(), -1, 16), 5000);
                        } else if (lastRequest->error() != QModbusDevice::NoError) {
                            statusBar()->showMessage(tr("Write response error: %1 (code: 0x%2)").
                                                     arg(lastRequest->errorString()).arg(lastRequest->error(), -1, 16), 5000);
                        }
                    }
                    else lastRequest->deleteLater();
                }
                else {
                    statusBar()->showMessage(tr("Write error: ") + buf_send_RWD.front().modbus_devise->errorString(), 5000);
                }
                buf_send_RWD.pop_front();
                timer_MBread_rwd->start(PERIOD_UPDATE_RWD / 10);
                return;
            }
        }

        if (MBDeviceRWD->state() == QModbusDevice::ConnectedState) {
            if (flag_read_rwd_surface) {
                readMBRWD(START_ADDRESS_RWD_SURFACE, AMOUNT_RWD_SURFASE, ADRESS_RWD_SURFACE, MBDeviceRWD);
                timer_MBread_rwd->start(PERIOD_UPDATE_RWD / 10);
            }
            else {
                readMBRWD(START_ADDRESS_RWD_DAWNHOLLE, AMOUNT_RWD_DAWNHOLLE, controlRWD->getAdressRWD(), MBDeviceRWD);
                timer_MBread_rwd->start(PERIOD_UPDATE_RWD);
            }

            flag_read_rwd_surface = !flag_read_rwd_surface;
        } else {
            statusBar()->showMessage(tr("Connect rwd failed: ") + MBDeviceRWD->errorString(), 10000);
        }
    }
}

/* получение данных RWD (Modbus)   */
void MainWindow::readMBRWD(quint16 reg, qint16 size, quint8 server_address, QModbusClient *mbclient) {
    if (!mbclient)
        return;



    if (auto *lastRequest = mbclient->sendReadRequest(
                QModbusDataUnit(QModbusDataUnit::HoldingRegisters, reg, size),
                server_address)) {
        if (!lastRequest->isFinished()) {
            connect(lastRequest, &QModbusReply::finished, this, &MainWindow::readReadyMBRWD);
        }
        else
            delete lastRequest; // broadcast replies return immediately
    } else {
        statusBar()->showMessage(tr("Read error: ") + MBDeviceRWD->errorString(), 10000);
    }
}

/*  обработка ответа RWD (Modbus) */
void MainWindow::readReadyMBRWD() {

    auto lastRequest = qobject_cast<QModbusReply *>(sender());
    if (!lastRequest){
        return;
    }

    if (lastRequest->error() == QModbusDevice::NoError) {
        const QModbusDataUnit unit = lastRequest->result();
        if (lastRequest->serverAddress() == ADRESS_RWD_SURFACE)
        {
            controlRWD->updateDataRWDSurfase(unit);
            if (!controlRWD->getRWDSurfData().empty())
            {
                auto it = controlRWD->getRWDSurfData();
                auto i = it.end();
                i--;
                createQueryRWDSurface(dbQSql, i->first, i->second);
            }
        }
        if (lastRequest->serverAddress() == controlRWD->getAdressRWD())
        {
            controlRWD->updateDataRWDDawnholle(unit);
            if (!controlRWD->getRWDDownData().empty())
            {
                auto it = controlRWD->getRWDDownData();
                auto i = it.end();
                i--;
                createQueryRWDDown(dbQSql, i->first, i->second);
            }
        }

        statusBar()->clearMessage();
    } else {
        statusBar()->showMessage(tr("Read response rwd error: %1 (code: 0x%2)")
                                 .arg(lastRequest->errorString()).arg(lastRequest->error(), -1, 16), 10000);
    }

    lastRequest->deleteLater();
}


void MainWindow::connectMB(QModbusClient *mbclient, QSerialPort *port) {
    if (!mbclient)
        return;

    if (port->isOpen())
        port->close();

    if (mbclient->state() != QModbusDevice::ConnectedState) {
        mbclient->setConnectionParameter(QModbusDevice::SerialPortNameParameter, port->portName());
        mbclient->setConnectionParameter(QModbusDevice::SerialParityParameter, port->parity());
        mbclient->setConnectionParameter(QModbusDevice::SerialBaudRateParameter, port->baudRate());
        mbclient->setConnectionParameter(QModbusDevice::SerialDataBitsParameter, port->dataBits());
        mbclient->setConnectionParameter(QModbusDevice::SerialStopBitsParameter, port->stopBits());
        mbclient->setTimeout(TIMEOUT_RWD);
        mbclient->setNumberOfRetries(1);

        if (!mbclient->connectDevice()) {
            statusBar()->showMessage(tr("Connect failed: ") + mbclient->errorString(), 10000);
        }
    }
}


float MainWindow::mbregistr_To_float(quint16 v0, quint16 v1) {
    quint16 valBuf[2] = {v1, v0};
    float res = *(float *)valBuf;
    return res;
}


void MainWindow::initActionsConnections() {
    connect(m_ui->action_connect, &QAction::triggered, this, &MainWindow::openSerialPorts);
    connect(m_ui->action_disconnect, &QAction::triggered, this, &MainWindow::closeSerialPorts);
    connect(m_ui->action_set_mb110, &QAction::triggered, settingsPortDevises, &SettingsDialog::show);

    connect(timer_MBread_rwd, SIGNAL(timeout()), this, SLOT(slotTimerReadMBRWD()));
    connect(timer_RWD_stop, SIGNAL(timeout()), this, SLOT(slotStopRWD()));
    connect(controlRWD, SIGNAL(clickStop(int)), this, SLOT(sendStopRWD(int)));
    connect(controlRWD, SIGNAL(clickStartPosition(int, int, int)), this, SLOT(sendStartRWDPosition(int, int, int)));
    connect(controlRWD, SIGNAL(clickStartTime(int, int, int, int)), this, SLOT(sendStartRWDTime(int, int, int, int)));
    connect(controlRWD, SIGNAL( clickPower(bool, bool)), this, SLOT(sendDownhollePowerOff(bool, bool)));

    connect(timer_display_update, SIGNAL(timeout()), this, SLOT(slotTimerDisplayUpdate()));
    connect(m_serial_rwd, SIGNAL(readyRead()), this, SLOT(read_search_RWD_answer()));

#ifdef TEST
    connect(timer_test_chart, SIGNAL(timeout()), this, SLOT(slotTestCharts()));
#endif
}

/*  парсинг загруженой таблицы String *.csv  */
std::map<QDateTime, QVector<QString>> MainWindow::load_table_string(QString &name, const QString &timeformat) {

    std::map<QDateTime, QVector<QString>> tabl;
    QString tmp_str{};
    bool flag_date = true;
    QDateTime tmp_date{};
    const int MAX = 1024;
    char buf[MAX]{};
    char buf1[MAX]{};

    std::ifstream  input(name.toLocal8Bit().constData());

    input.getline(buf1, MAX);

    while (!input.eof())
    {
        input.getline(buf, MAX);
        for (int i = 0; i < MAX; i++) {
            if ((buf[i] == '\t' || buf[i] == ';') && flag_date) {
                tmp_date = QDateTime::fromString(tmp_str, timeformat);
                flag_date = false;
                tmp_str = "";
            } else if (buf[i] == '\u0000' || buf[i] == '\t' || buf[i] == ';') {
                tabl[tmp_date].push_back(QString::fromUtf8(tmp_str.toLatin1().constData()));
                tmp_str = "";
                if (buf[i] == '\u0000') {
                    flag_date = true;
                }
            } else {
                tmp_str += buf[i];
            }

            if (!buf[i])
                break;
        }
    }
    return tabl;
}


void MainWindow::on_action_report_template_triggered()
{
//    l->show();
}

//  определение адреса RWD - запрос на адрес 0
void MainWindow::on_search_RWD_clicked()
{

    if (MBDeviceRWD != nullptr) {
        MBDeviceRWD->disconnectDevice();;
    }

    timer_MBread_rwd->stop();
    buf_send_RWD.clear();

    if (settingsPortDevises->settings().connectRWDCom) {
        command_mb[0] = 0x00;
        command_mb[1] = 0x03;
        command_mb[2] = 0x00;
        command_mb[3] = 0x01;
        command_mb[4] = 0x00;
        command_mb[5] = 0x01;
        command_mb[6] = 0xd4;
        command_mb[7] = 0x1b;

        if (!m_serial_rwd->isOpen())
            m_serial_rwd->open(QIODevice::ReadWrite);

        m_serial_rwd->write((char*)command_mb, 8);
    }
}

//  определение адреса RWD - ответ RWD
void MainWindow::read_search_RWD_answer() {
    QByteArray data = m_serial_rwd->readAll();

    if (data.size() == 7)
    {
        uint adr = data[4];
        m_ui->search_adress_RWD->setText(QString::number(adr));
    }
}

//  изменение адреса RWD
void MainWindow::on_set_RWD_clicked()
{
    timer_MBread_rwd->stop();

    command_mb[0] = 0x00;
    command_mb[1] = 0x10;
    command_mb[2] = 0x00;
    command_mb[3] = 0x01;
    command_mb[4] = 0x00;
    command_mb[5] = 0x01;
    command_mb[6] = 0x02;
    command_mb[7] = 0x00;
    command_mb[8] = m_ui->spinBox_new_layer_Id->value();
    command_mb[9] = crc(command_mb, 9);
    command_mb[10] = crc(command_mb, 9) >> 8;

    if (m_serial_rwd->isOpen())
        m_serial_rwd->write((char*)command_mb, 11);
}

//  запись настроек положения клапана
void MainWindow::on_pushButton_save_clicked()
{
    QString file_name = QFileDialog::getSaveFileName(this, tr("Сохранить настройки положения клапана"), "", "INI(*.ini);;All Files (*.*)");
    //Запись в файл настроек
    QSettings settings(file_name, QSettings::IniFormat);
    settings.setIniCodec("UTF-8");
//    settings.beginGroup("Info");
    settings.setValue("pos0", m_ui->spinBox_pos0->text());
    settings.setValue("pos1", m_ui->spinBox_pos1->text());
    settings.setValue("pos2", m_ui->spinBox_pos2->text());
    settings.setValue("pos3", m_ui->spinBox_pos3->text());
//    settings.endGroup();
}
