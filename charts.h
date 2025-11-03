#ifndef CHARTS_H
#define CHARTS_H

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

#include "qcustomplot.h"
#include <QDebug>


QT_CHARTS_USE_NAMESPACE

namespace Ui {
  class Charts;
}

class Charts : public QWidget
{
  Q_OBJECT

public:
  explicit Charts(const QMap<QDateTime, QVector<float>> &db, QWidget *parent = nullptr);

  ~Charts();

  Ui::Charts *ui;

private slots:
  void on_buttonBox_accepted();
  void on_buttonBox_rejected();

  void slotRangeChanged (const QCPRange &newRange);
  void slotMousePress(QMouseEvent * event);

  void on_checkBoxTepl1_stateChanged(int arg1);

  void on_checkBoxTepl1_2_stateChanged(int arg1);

  void on_checkBoxTepl1_3_stateChanged(int arg1);

  void on_checkBoxTepl1_4_stateChanged(int arg1);

  void on_checkBoxTepl1_5_stateChanged(int arg1);

  void on_checkBoxTepl1_6_stateChanged(int arg1);

private:
  QChart *m_chart;
  QList<QLineSeries *> m_series;
  QMap<QDateTime, QVector<float>> _db;

  QChartView *m_chartView;
  QGridLayout *m_mainLayout;
  QGridLayout *m_fontLayout;

  QCustomPlot *customPlot;    // Объявляем графическое полотно
  QCPCurve *verticalLine;     // Объявляем объект для вертикальной линии
  QCPItemTracer *tracer;      // Трасировщик по точкам графика

  QVector <QCPGraph*> vec_grapics;

};

#endif // CHARTS_H
