#pragma once

#include <QTimer>
#include <QWidget>
#include "QModbusDataUnit"
#include <QSqlQuery>

#include "chart_RWD.h"
#include "job_test_RWD.h"


namespace Ui {
class RWD;
}

class RWD : public QWidget
{
    Q_OBJECT

public:
    explicit RWD(QLayout *chart, QLayout *tabl, QLayout *position, QWidget *parent = nullptr);
    ~RWD();

    struct DATA_RWD {
        DATA_SURFACE sur;
        DATA_DOWNHOLLE down;
        bool timer;
    };

    void setOpenPort();
    void setClosePort();
    void updateDataRWDSurfase(const QModbusDataUnit &unit);
    void updateDataWB(const QVector<qint16> &unit);
    void updateDataRWDDawnholle(const QModbusDataUnit &unit);
    void updateDataRWDDawnholle(std::map<QDateTime, DATA_DOWNHOLLE> &data);
//    void updateDataRWDDawnholle(const QVector<QString> &unit, QDateTime time);
//    void updateDataRWDDawnholle(const std::map<QDateTime, QVector<QString>> &map, QString file_name);
    void updateDisplay();
    int getAdressRWD();
//    std::map<QDateTime, QVector<DATA_RWD>> getLogData();
//    QString getNameChart();
    void clearChart();
    void resizeChartX(QDateTime time_start, QDateTime time_end);
    std::vector<QString> getLegendData();
    void clearData();
    std::map<QDateTime, DATA_DOWNHOLLE> getRWDDownData();
    std::map<QDateTime, DATA_SURFACE> getRWDSurfData();
    int getPowerStart();

    const float MAX_TORK = 20.0;


private:



    Ui::RWD *ui;
    QLayout *ui_chart;
    QLayout *ui_tabl;
    QLayout *ui_position;

    Chart_RWD *chartRWD;

    QTableWidget *tab_RWD;
    QTableWidgetItem *createItem(const QString &str);

    Job_test *job_test_table = nullptr;

    std::map<QDateTime, DATA_SURFACE> surface_data{}; // данные наземного RWD
    std::map<QDateTime, DATA_DOWNHOLLE> downholle_data{}; // время +  данные подземного RWD
    std::map<QDateTime, DATA_RWD>  rwd_data{}; // время + общие данные RWD

//    void setName(QString name);

    DATA_RWD max_volume{};
    DATA_RWD min_volume{};
    QTimer *timer_display_move_RWD;

    QDateTime timeStart{};  // время нажатия на клавишу старт
    bool flagMove = false; // флаг наличния вращения двигателя

    int counterStopTimer = 0;
    int powerToStart = 0;

private slots:
    void on_dial_RWD_power_sliderMoved(int position);
//    void on_dial_RWD_position_sliderMoved(int position);

    void on_pushButton_Stop_clicked();

    void on_pushButton_Start_clicked();
    void jobStartRWD(int speed, int position);
    void jobStopRWD();
    void jobStoptRWD();

//    void on_pushButton_main_power_clicked();

//    void on_pushButton_motor_power_clicked();

//    void on_pushButton_StopTime_clicked();

    void on_pushButton_Revers_clicked();

    void on_pushButton_Forvard_clicked();

    void on_dial_RWD_power_valueChanged(int value);

    void on_pushButton_motor_power_clicked(bool checked);

    void on_pushButton_main_power_clicked(bool checked);

    void on_spinBox_RWD_position_valueChanged(int arg1);

    void on_pushButton_pos0_clicked();

    void on_pushButton_pos1_clicked();

    void on_pushButton_pos2_clicked();

    void on_pushButton_pos3_clicked();

signals:
    void clickStop(int layer);
    void clickStartPosition(int layer, int position, int power);
    void clickStartTime(int layer, int time, int direct, int power);
    void clickPower(bool main, bool power);
};

