#ifndef CHART_RWD_H
#define CHART_RWD_H

#include <QtCharts/QChartGlobal>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtWidgets/QWidget>
#include <QtWidgets/QGraphicsWidget>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGraphicsGridLayout>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QGroupBox>
#include <QtCharts/QLineSeries>
#include <QDialog>
#include <QWidget>

#include "qcustomplot.h"

#include <QDebug>

QT_CHARTS_USE_NAMESPACE

namespace Ui {
class Chart_rwd;
}

struct DATA_DOWNHOLLE { // данные системы RWD - погружаемый модуль
    qint16 addres, pressure, temp, humidity, vibro_x, vibro_y, vibro_z, m_status, m_voltage, m_current, rwd_driver_temperature, rwd_main_voltage, m_run_direct, m_speed, rwd_error, rwd_pos;
    qint32 m_count;
};

struct DATA_SURFACE{ // данные системы RWD - наземный блок
    int hv = 0, status = 0;
    float motor_voltage = 0, motor_current = 0,  main_voltage = 0, main_current = 0;
    bool power_line = false, main_line = false;
};

class Chart_RWD : public QDialog
{
    Q_OBJECT


public:

    const int T500 = 500; // 500 453
    const int MAX_VALUE_ROTOR = 45000;

    explicit Chart_RWD(QWidget *parent = nullptr);
    void update(const DATA_DOWNHOLLE &newData, const QDateTime &timestamp);
    void replot();
//    void replot_save();
    void rescale();
    void clear();
//    QString getName();
//    void setName(QString &str);
    void timerStart(QDateTime time_start);
    void timerStop();

//    void setTimeStart(QDateTime time);
    void newGrid();
    QString get_chart_image_patch();
    void save_image_report();
    void resizeX(QDateTime time_start, QDateTime time_end);
    //  void slotAddPodpisProbe(QCPItemTracer *tracer);
    bool getTimer_start_status();
   std::vector<QString> getLegendData();

    ~Chart_RWD();

private:

    QMenu* m_menu;
    enum GRAPH{
//        M_status = 0,
//        M_run_direct = 1,
        M_speed = 0,
        M_voltage = 1,
        M_current = 2,
        M_count = 3,
        Rwd_pos = 4,
        Rwd_driver_temperature = 5,
        Rwd_main_voltage = 6,
        Rwd_error = 7,
        Pressure = 8,
        Temperature = 9,
        Humidity = 10,
        vibro_X = 11,
        vibro_Y = 12,
        vibro_Z = 13,
        COUNT = 14
    } GRAPH;



    QVector <QCPItemText*> label{};
    std::vector <std::vector<QString>>  label_legend {};
    std::vector <QCPItemLine*> lines {};
    std::vector <QCPItemTracer*> vec_tracer {};
    QCPItemText *allLabel;
    double coordXStart{};

    Ui::Chart_rwd *ui;

    quint32 counterTicks = 0;
//    quint64 timeStart = 0;
    const quint32 RANGE_TICKS_TO_DISPLAY = 300;
    const float MAX_RANGE = 600.0;
    const float MIN_RANGE = -10.0;
//    float max_range_value = MAX_RANGE;
//    float min_range_value = MIN_RANGE;
    bool timer_start = false;
    std::vector <QTime> time {};
    std::vector<QCPItemRect*> rect {};
    std::vector<QCPItemRect*> rect_big {};
    QString chart_image_patch;

    /*  двигаем легенду */
    bool draggingLegend;
    QPointF dragLegendOrigin;

    void addPodpis(QCPItemTracer *tr, double coordX, double coordY = 5.0);
//    void deleteAllLegend();
    void addRectangleColor(QDateTime time_stop);

private slots:

    void slotTextLegendChanget (const QString & text);
    void slotMousePress(QMouseEvent *event);
//    void slotRightMousePress (QMouseEvent *event);
    void slotAddPodpis(QMouseEvent *event);

    void on_pushButton_2_clicked();
//    void on_lineEdit_name_textChanged(const QString &arg1);
//    void on_pushButton_resetDuration_clicked();
//    void on_pushButton_rem_leg_clicked();

    void on_checkBox_legend_stateChanged(int arg1);

//    void on_checkBoxcontrolPoints_stateChanged(int arg1);

    /*  двигаем легенду */
    void mouseMoveSignal(QMouseEvent *event);
    void mousePressSignal(QMouseEvent *event);
    void mouseReleaseSignal(QMouseEvent *event);
    void beforeReplot();


    void on_checkBox_m_speed_stateChanged(int arg1);
    void on_checkBox_m_voltage_stateChanged(int arg1);
    void on_checkBox_m_current_stateChanged(int arg1);
    void on_checkBox_m_count_stateChanged(int arg1);
    void on_checkBox_rwd_pos_stateChanged(int arg1);
    void on_checkBox_rwd_pow_voltage_stateChanged(int arg1);
    void on_checkBox_rwd_main_voltage_stateChanged(int arg1);
    void on_checkBox_error_stateChanged(int arg1);
    void on_checkBox_temper_stateChanged(int arg1);
    void on_checkBox_pressure_stateChanged(int arg1);
    void on_checkBox_hummidity_stateChanged(int arg1);
    void on_pushButton_clear_charts_clicked();
    void on_checkBox_controlPoints_stateChanged(int arg1);
    void on_pushButton_clicked();
    void on_vibro_x_stateChanged(int arg1);
    void on_vibro_y_stateChanged(int arg1);
    void on_vibro_z_stateChanged(int arg1);

signals:
    void isAveraging(int arg);

private:
    QList<QLineSeries *> m_series;
    QMap<QDateTime, QVector<float>> db;

    QCPTextElement *title;

    QChartView *m_chartView;
    QGridLayout *m_mainLayout;
    QGridLayout *m_fontLayout;

    QCustomPlot *customPlot;    // Объявляем графическое полотно
    QCPCurve *verticalLine;     // Объявляем объект для вертикальной линии
    QCPItemTracer *tracer;      // Трасировщик1 по точкам графика
    QCPItemTracer *tracer_2;    // Трасировщик2 (пунктирная линия) по точкам графика

    QVector <QCPGraph*> vec_grapics;

    void Range (double n);

    virtual void keyReleaseEvent(QKeyEvent *event);
    virtual void keyPressEvent(QKeyEvent *event);

};

#endif // CHART_NEW_H
