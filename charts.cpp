#include <QtCharts>
#include <QDateTime>
#include <QDebug>
#include <QPen>

#include "charts.h"
#include "ui_charts.h"



Charts::Charts(const QMap<QDateTime, QVector<float>> &db, QWidget *parent) :
  QWidget(parent),
  ui(new Ui::Form_Charts)
{
 ui->setupUi(this);
//  ui->dateTimeEditBeg->setDateTime(db.begin().key());
  auto it_end = db.end();
  it_end--;
//  ui->dateTimeEditEnd->setDateTime(it_end.key());

  std::copy(db.begin(), db.end(), _db.begin());
  customPlot = new QCustomPlot(); // Инициализируем графическое полотно
//  ui->verticalLayout_3->addWidget(customPlot);  // Устанавливаем customPlot в окно проложения

  customPlot->setInteraction(QCP::iRangeZoom,true);   // Включаем взаимодействие удаления/приближения
  customPlot->setInteraction(QCP::iRangeDrag, true);  // Включаем взаимодействие перетаскивания графика
  customPlot->axisRect()->setRangeDrag(Qt::Horizontal);   // Включаем перетаскивание только по горизонтальной оси
  customPlot->axisRect()->setRangeZoom(Qt::Horizontal);   // Включаем удаление/приближение только по горизонтальной оси

  // configure bottom axis to show date instead of number:
  QSharedPointer<QCPAxisTickerDateTime> dateTicker(new QCPAxisTickerDateTime);
  dateTicker->setDateTimeFormat("d MMMM\nyyyy");
  customPlot->xAxis->setTicker(dateTicker);

  // Настраиваем шрифт по осям координат
  customPlot->xAxis->setTickLabelFont(QFont(QFont().family(), 8));
  customPlot->yAxis->setTickLabelFont(QFont(QFont().family(), 8));

  /* Делаем видимыми оси X и Y по верхней и правой границам графика,
     * но отключаем на них тики и подписи координат
     * */
  customPlot->xAxis2->setVisible(true);
  customPlot->yAxis2->setVisible(true);
  customPlot->xAxis2->setTicks(false);
  customPlot->yAxis2->setTicks(false);
  customPlot->xAxis2->setTickLabels(false);
  customPlot->yAxis2->setTickLabels(false);

  customPlot->yAxis->setTickLabelColor(QColor(Qt::red)); // Красный цвет подписей тиков по Оси Y
  customPlot->legend->setVisible(true);   //Включаем Легенду графика
  // Устанавливаем Легенду в левый верхний угол графика
  customPlot->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignLeft|Qt::AlignTop);

  // Добавление графиков
  for (int i = 0; i < db.begin().value().size() ; i++) {
      QCPGraph *graphic;          // Объявляем график
      graphic = new QCPGraph(customPlot->xAxis, customPlot->yAxis);
      graphic->setName("Д_" + QString::number(i+1) + ", ˚C");       // Устанавливаем название
//      graphic->setAntialiased(true);         // Отключаем сглаживание, по умолчанию включено
//    graphic->setLineStyle(QCPGraph::lsImpulse); // График в виде импульсных тиков
      graphic->setLineStyle(QCPGraph::lsLine); //
      graphic->setVisible(false);
      vec_grapics.push_back(graphic);
    }

  QPen Pen;
  Pen.setColor(QColor(Qt::blue)); // Устанавливаем цвет графика
  Pen.setWidthF(2);                //ширина линии
  vec_grapics.at(0)->setPen(Pen);
  Pen.setColor(QColor(Qt::darkYellow));
  vec_grapics.at(1)->setPen(Pen);
  Pen.setColor(QColor(Qt::green));
  vec_grapics.at(2)->setPen(Pen);
  Pen.setColor(QColor(Qt::darkMagenta));
  vec_grapics.at(3)->setPen(Pen);
  Pen.setColor(QColor(Qt::red));
  vec_grapics.at(4)->setPen(Pen);


  // Подключаем сигнал от Оси X об изменении видимого диапазона координат к СЛОТу для переустановки формата времени оси.
  connect(customPlot->xAxis, SIGNAL(rangeChanged(QCPRange)), this, SLOT(slotRangeChanged(QCPRange)));

  // Подключаем сигналы событий мыши от полотна графика к слотам для их обработки
  connect(customPlot, &QCustomPlot::mouseDoubleClick, this, &Charts::slotMousePress);

  // Инициализируем трассировщик
  tracer = new QCPItemTracer(customPlot);
}
void create()
{

}

void update ()
{

}

Charts::~Charts()
{
}

void Charts::on_buttonBox_rejected()
{
//  QDialog::close();
}

void Charts::on_buttonBox_accepted()
{
  //  if (ui->checkBoxTepl1->checkState() == Qt::CheckState::Unchecked && ui->checkBoxTepl1_2->checkState() == Qt::CheckState::Unchecked)
  //    return;
//  QString begin_ = ui->dateTimeEditBeg->dateTime().toString("yyyy-MM-dd hh:mm:ss");
//  QString end_ = ui->dateTimeEditEnd->dateTime().toString("yyyy-MM-dd hh:mm:ss");

//  QString sel = "SELECT DateTime, Контроль_1, Контроль_2, Контроль_3, Контроль_4, Контроль_5, Контроль_6 FROM Tepl WHERE DateTime BETWEEN '" + begin_ + "' and '" + end_ + "'";
//  query.exec(sel);

//  QVector <QVector<double>> date(7);
  QVector <double> date{};
  QVector <double> data{};
  QVector <QVector <double>> data_all{};

  auto it = _db.begin();
  while (it != _db.end())
    {
      date.push_back(it.key().toTime_t());
      it++;
    }

  it = _db.begin();

  for (auto i = 0; i < it.value().size(); i++)
    {
      while (it != _db.end())
        {
          data.push_back(it.value().at(i));
          it++;
        }
      data_all.push_back(data);
      data.clear();
    }

  int i = 0;
  // Объявляем вектора графиков
  for (auto graphic : vec_grapics) {
      for (auto data : _db)
      graphic->setData(date, data_all.at(i++)); // Устанавливаем данные
    }
  customPlot->rescaleAxes();      // Масштабируем график по данным
  customPlot->replot();           // Отрисовываем график
}

void Charts::slotRangeChanged(const QCPRange &newRange)
{
  /* Если область видимости графика меньше одного дня,
     * то отображаем часы и минуты по Оси X,
     * в противном случае отображаем дату "День Месяц Год"
     * */
  QSharedPointer<QCPAxisTickerDateTime> dateTicker(new QCPAxisTickerDateTime);
  dateTicker->setDateTimeFormat((newRange.size() <= 86400)? "hh:mm" : "d MMMM\nyyyy");
  customPlot->xAxis->setTicker(dateTicker);
}

void Charts::slotMousePress(QMouseEvent *event)
{
  // Определяем координату X на графике, где был произведён клик мышью
  double coordX = customPlot->xAxis->pixelToCoord(event->pos().x());

  // По координате X клика мыши определим ближайшие координаты для трассировщика
  tracer->setGraphKey(coordX);
  tracer->updatePosition();

  // Выводим координаты точки графика, где установился трассировщик, в lineEdit
  QDateTime timestamp;
  timestamp.setTime_t(tracer->position->key());

  for (int i = 0; i < vec_grapics.size();  i++) {
      tracer->setGraph(customPlot->graph(i));   // Трассировщик будет работать с графиком i
      tracer->setGraphKey(coordX);
      tracer->updatePosition();
      customPlot->graph(i)->setName("Контроль_" + QString::number(i) + ": " + QString::number(tracer->position->value()) + "˚C");
    }
  customPlot->replot(); // Перерисовываем содержимое полотна графика
}

void Charts::on_checkBoxTepl1_stateChanged(int arg1)
{
  vec_grapics.at(0)->setVisible(arg1);
  customPlot->replot(); // Перерисовываем содержимое полотна графика
}


