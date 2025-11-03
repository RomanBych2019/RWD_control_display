#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QLabel>
#include <QMainWindow>
#include <QSerialPort>
#include <QModbusDataUnit>
#include <QTcpSocket>
#include <QModbusTcpClient>
#include <fstream>
#include <istream>
#include <iostream>
#include <map>
#include <deque>

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QDir>
#include <QSqlError>
#include "date_selection.h"
#include "settingsdialog.h"

#include "rwd.h"

QT_BEGIN_NAMESPACE

class QModbusClient;
class QModbusReply;

namespace Ui {
class MainWindow;
class SettingsDialog;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:

    //   расчет контрольной суммы Modbus
    uint16_t crc(uint8_t *data, uint8_t size)
    {
        uint16_t pos;
        uint16_t crc = 0xFFFF;

        for (pos = 0; pos < size; pos++)
        {
            crc ^= (uint16_t)data[pos];          // XOR byte into least sig. byte of crc
            for (uint8_t i = 8; i != 0; i--)
            {    // Loop over each bit
                if ((crc & 0x0001) != 0)
                {      // If the LSB is set
                    crc >>= 1;                    // Shift right and XOR 0xA001
                    crc ^= 0xA001;
                }
                else                            // Else LSB is not set
                    crc >>= 1;                    // Just shift right
            }
        }
        return crc;
    }

    const quint8 ADRESS_RELAY = 29;
    const quint16 START_ADDRESS_RELAY = 50;
    const quint16 AMOUNT_RELAY = 1;

    const QString MB_TCP_PORT = "502";
    quint8 command_mb[11];

    QSqlDatabase dbQSql;

    QSerialPort *m_serial_stend = nullptr;
    QSerialPort *m_serial_tenzo = nullptr;
    QSerialPort *m_serial_rwd = nullptr;
    QSerialPort *m_serial_relay = nullptr;

    const QString DB_PATCH_RWD = "dbQSql/rwd.db";

    const quint8 ADRESS_RWD_SURFACE = 0x80;
    const quint8 ADRESS_WB_RWD = 0x09;
    quint16 START_ADDRESS_RWD_SURFACE = 0x00;
    const quint16 AMOUNT_RWD_SURFASE = 0x06;

    quint16 START_ADDRESS_RWD_DAWNHOLLE = 0x10;
    const quint16 AMOUNT_RWD_DAWNHOLLE = 16;
    bool flag_read_rwd_surface = true;
    RWD *controlRWD;

    QString strTable_RWD_surface = "CREATE TABLE Surface(DateTime DATETIME, Мотор_напряжение INT, Мотор_ток INT, Связь_состояние INT, Мотор_состояние INT, Связь_напряжение INT, Связь_ток INT)";
    QString strF_strTable_RWD_surface = "INSERT INTO Surface(DateTime, Мотор_напряжение, Мотор_ток, Связь_состояние, Мотор_состояние, , Связь_напряжение, Связь_ток)"
                                        "VALUES ('%1', '%2', '%3', '%4', '%5', '%6', '%7')";
    QString strTable_RWD_down = "CREATE TABLE Downhole(DateTime DATETIME, Адрес INT, Статус INT, Скорость INT, Двигатель_напряжение INT, Двигатель_ток INT, Ротор INT, Клапан INT, Связь_напряжение INT, Температура_driver INT, Температура INT, Давление INT, Влажность INT, Ошибки INT, Ускорение_X INT, Ускорение_Y INT, Ускорение_Z INT)";
    QString strF_strTable_down = "INSERT INTO Downhole(DateTime, Адрес, Статус, Скорость, Двигатель_напряжение, Двигатель_ток, Ротор, Клапан, Связь_напряжение, Температура_driver, Температура, Давление, Влажность, Ошибки, Ускорение_X, Ускорение_Y, Ускорение_Z)"
                                 "VALUES ('%1', '%2', '%3', '%4', '%5', '%6', '%7', '%8', '%9', '%10', '%11', '%12', '%13', '%14', '%15', '%16', '%17')";
    bool createQueryRWDSurface(QSqlDatabase &db, QDateTime timestamp, DATA_SURFACE &data);
    bool createQueryRWDDown(QSqlDatabase &db, QDateTime timestamp, DATA_DOWNHOLLE &data);
    bool exportDataToCSV(std::map<QDateTime, DATA_DOWNHOLLE> data);
    struct RWD_MB_Bufer
    {
        quint8 adress;
        quint16 start_reg;
        const QVector<quint16> data;
        QModbusClient *modbus_devise;

        friend  std::ostream &operator << (std::ostream &out, const RWD_MB_Bufer &vol)
        {
            out << QString::number(vol.adress, 16).toStdString() << " " << QString::number(vol.start_reg, 16).toStdString();
            foreach (auto var, vol.data) {
                out << var;
            }
            return out << '\n';
        }
    };
    std::deque <RWD_MB_Bufer> buf_send_RWD{};

    QModbusClient *MBDeviceRWD = nullptr;
    QTimer *timer_RWD_stop;
    QTimer *timer_RWD_calibr;
    QTimer *timer_MBwrite_relay;

    const int PERIOD_UPDATE_RWD = 2000;
    const int TIMEOUT_RWD = 1800;

    void writeStopRWD(quint8 layer);

    QVector<qint16> dataMB_WB{};    //  вектор объединенных данных от контроллера WB
    bool new_connect_tcp(const QString &addres, quint16 port, QModbusClient *modbus_devise);

    QTimer *timer_MBread_rwd;

    void connecMBRWD();

    std::map<QDateTime, DATA_DOWNHOLLE> dataRWDToCSV{};

    float mbregistr_To_float(quint16 v0, quint16 v1);

    Ui::MainWindow *m_ui = nullptr;
    SettingsDialog *settingsPortDevises = nullptr;
    QLabel *m_status = nullptr;

    QModbusDataUnit readRequest() const;
    QModbusDataUnit writeRequest() const;
    QModbusClient *modbusWB = nullptr;

    Date_selection *date_selection = nullptr;

    QTimer *timer_saveQSql;
    QTimer *timer_display_update;

    void initActionsConnections();
    void connectMB(QModbusClient *mbclient, QSerialPort *port);
    void write(quint8 layer, quint16 start_reg, const QVector<quint16> &data, QModbusClient *modbus_devise);

    std::map<QDateTime, QVector<QString>> load_table_string(QString &name, const QString &timeformat);

private slots:

    void openSerialPorts();
    void closeSerialPorts();
    void slotTimerDisplayUpdate();
    void read_search_RWD_answer();

    void slotTimerReadMBRWD();
    void slotStopRWD();

    void sendStopRWD(int layer);
    void sendStartRWDPosition(int layer, int position, int power);
    void sendStartRWDTime(int layer, int time, int direction, int power);
    void sendDownhollePowerOff(bool main, bool power);

    void readMBRWD(quint16 reg, qint16 size, quint8 server_address_rwd_surface, QModbusClient *mbclient);
    void readReadyMBRWD();
    void on_actionRWD_clear_triggered();
    void on_pushButton_set_0_clicked();
    void on_pushButton_sert_100_clicked();
    void on_open_SQL_RWD_triggered();
    void on_save_log_RWD_triggered();
    void on_openlog_RWD_Csv_triggered();

    void responseWB();
    void responseWBCoils();

    void about();
    void on_action_report_template_triggered();
    void on_search_RWD_clicked();
    void on_set_RWD_clicked();
    void on_pushButton_save_clicked();
};
#endif // MAINWINDOW_H
