#include "chart_RWD.h"
#include "ui_chart_RWD.h"
#include <algorithm>

#include <QtCharts>
#include <QDateTime>
#include <QDebug>
#include <QPen>
#include <QThread>


class QCustomPlotUpdaterRWD : public QObject {
public:
    QCustomPlotUpdaterRWD(QPointer<QCustomPlot> const& plot)
        : plot_(plot),
          thread_(new QThread) {
        connect(thread_, &QThread::finished, this, &QObject::deleteLater);
        connect(thread_, &QThread::started, &updater_, qOverload<>(&QTimer::start));
        connect(&updater_, &QTimer::timeout, this, &QCustomPlotUpdaterRWD::replot);
        updater_.setInterval(std::chrono::milliseconds(500));
    }
    void start() {
        thread_->start();
    }

private:
    void replot() {
        plot_->replot(QCustomPlot::rpRefreshHint);
    }

    QPointer<QCustomPlot> plot_;
    QPointer<QThread> thread_;
    QTimer updater_;
};

Chart_RWD::Chart_RWD(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Chart_rwd)
{
    ui->setupUi(this);
    customPlot = new QCustomPlot(); // Инициализируем графическое полотно

    auto* const updater = new QCustomPlotUpdaterRWD(customPlot);
    updater->start();

    ui->horizontalLayout->addWidget(customPlot);  // Устанавливаем customPlot в окно приложения

    customPlot->setInteraction(QCP::iRangeZoom,true);   // Включаем взаимодействие удаления/приближения
    customPlot->setInteraction(QCP::iRangeDrag, true);  // Включаем взаимодействие перетаскивания графика
    customPlot->axisRect()->setRangeDrag(Qt::Horizontal) ;   // Включаем перетаскивание только по горизонтальной оси
    customPlot->axisRect()->setRangeZoom(Qt::Horizontal);   // Включаем удаление/приближение только по горизонтальной оси
    customPlot->rescaleAxes(false);

    QColor col = QColorConstants::Svg::darkolivegreen;
    ui->checkBox_m_speed->setStyleSheet(QString("color: %1").arg(col.name()));

    col = QColorConstants::Svg::crimson;
    ui->checkBox_m_voltage->setStyleSheet(QString("color: %1").arg(col.name()));

    col = QColorConstants::Svg::darkred;
    ui->checkBox_m_current->setStyleSheet(QString("color: %1").arg(col.name()));

    col = QColorConstants::Svg::black;
    ui->checkBox_m_count->setStyleSheet(QString("color: %1").arg(col.name()));

    col = QColorConstants::Svg::darkslateblue;
    ui->checkBox_rwd_pos->setStyleSheet(QString("color: %1").arg(col.name()));

    col = QColorConstants::Svg::tan;
    ui->checkBox_rwd_pow_voltage->setStyleSheet(QString("color: %1").arg(col.name()));

    col = QColorConstants::Svg::coral;
    ui->checkBox_rwd_main_voltage->setStyleSheet(QString("color: %1").arg(col.name()));

    col = QColorConstants::Svg::deeppink;
    ui->checkBox_error->setStyleSheet(QString("color: %1").arg(col.name()));

    col = QColorConstants::Svg::lightgreen;
    ui->checkBox_pressure->setStyleSheet(QString("color: %1").arg(col.name()));

    col = QColorConstants::Svg::lawngreen;
    ui->checkBox_temper->setStyleSheet(QString("color: %1").arg(col.name()));

    col = QColorConstants::Svg::greenyellow;
    ui->checkBox_hummidity->setStyleSheet(QString("color: %1").arg(col.name()));

    {
        col = QColorConstants::Svg::lightgray;
        ui->vibro_x->setStyleSheet(QString("color: %1").arg(col.name()));
        ui->vibro_y->setStyleSheet(QString("color: %1").arg(col.name()));
        ui->vibro_z->setStyleSheet(QString("color: %1").arg(col.name()));
    }

    // configure bottom axis to show date instead of number:
    QSharedPointer<QCPAxisTickerDateTime> dateTicker(new QCPAxisTickerDateTime);
    dateTicker->setDateTimeFormat("hh:mm:ss");
    customPlot->xAxis->setTicker(dateTicker);

    // Добавление графиков датчиков
    for (int i = 0; i < GRAPH::COUNT; i++) {
        QCPGraph *graphic;          // Объявляем график
        if (i == GRAPH::M_count)
            graphic = new QCPGraph(customPlot->xAxis, customPlot->yAxis2);
        else
            graphic = new QCPGraph(customPlot->xAxis, customPlot->yAxis);

        graphic->setLineStyle(QCPGraph::lsLine);
        graphic->setVisible(true);
        vec_grapics.push_back(graphic);
    }

    QPen Pen;
    Pen.setWidthF(2);                //ширина линии
    Pen.setColor(QColor(QColorConstants::Svg::darkolivegreen));
    vec_grapics.at(GRAPH::M_speed)->setPen(Pen);
    vec_grapics.at(GRAPH::M_speed)->setName("Скорость, об/мин");       // Устанавливаем название
    Pen.setColor(QColor(QColorConstants::Svg::crimson));
    vec_grapics.at(GRAPH::M_voltage)->setPen(Pen);
    vec_grapics.at(GRAPH::M_voltage)->setName("Двигатель, В");       // Устанавливаем название
    Pen.setColor(QColor(QColorConstants::Svg::darkred));
    vec_grapics.at(GRAPH::M_current)->setPen(Pen);
    vec_grapics.at(GRAPH::M_current)->setName("Двигатель, мА");       // Устанавливаем название
    Pen.setColor(QColor(QColorConstants::Svg::black));
    vec_grapics.at(GRAPH::M_count)->setPen(Pen);
    vec_grapics.at(GRAPH::M_count)->setName("Ротор");       // Устанавливаем название
    Pen.setColor(QColor(QColorConstants::Svg::darkslateblue));
    vec_grapics.at(GRAPH::Rwd_pos)->setPen(Pen);
    vec_grapics.at(GRAPH::Rwd_pos)->setName("Клапан, %");       // Устанавливаем название
    Pen.setColor(QColor(QColorConstants::Svg::tan));
    vec_grapics.at(GRAPH::Rwd_driver_temperature)->setPen(Pen);
    vec_grapics.at(GRAPH::Rwd_driver_temperature)->setName("Температура driver");       // Устанавливаем название
    Pen.setColor(QColor(QColorConstants::Svg::coral));
    vec_grapics.at(GRAPH::Rwd_main_voltage)->setPen(Pen);
    vec_grapics.at(GRAPH::Rwd_main_voltage)->setName("Нагрузка, Т");       // Устанавливаем название
    Pen.setColor(QColor(QColorConstants::Svg::deeppink));
    vec_grapics.at(GRAPH::Rwd_error)->setPen(Pen);
    vec_grapics.at(GRAPH::Rwd_error)->setName("Муфта ошибки");       // Устанавливаем название
    Pen.setColor(QColor(QColorConstants::Svg::lightgreen)); // Устанавливаем цвет графика
    vec_grapics.at(GRAPH::Pressure)->setPen(Pen);
    vec_grapics.at(GRAPH::Pressure)->setName("Давление");       // Устанавливаем название
    Pen.setColor(QColor(QColorConstants::Svg::lawngreen));
    vec_grapics.at(GRAPH::Temperature)->setPen(Pen);
    vec_grapics.at(GRAPH::Temperature)->setName("Температура");       // Устанавливаем название
    Pen.setColor(QColor(QColorConstants::Svg::greenyellow));
    vec_grapics.at(GRAPH::Humidity)->setPen(Pen);
    vec_grapics.at(GRAPH::Humidity)->setName("Влажность");       // Устанавливаем название

    {
        Pen.setColor(QColor(QColorConstants::Svg::grey));
        vec_grapics.at(GRAPH::vibro_X)->setPen(Pen);
        vec_grapics.at(GRAPH::vibro_X)->setName("Вибрация X");       // Устанавливаем название
        vec_grapics.at(GRAPH::vibro_Y)->setPen(Pen);
        vec_grapics.at(GRAPH::vibro_Y)->setName("Вибрация Y");       // Устанавливаем название
        vec_grapics.at(GRAPH::vibro_Z)->setPen(Pen);
        vec_grapics.at(GRAPH::vibro_Z)->setName("Вибрация Z");       // Устанавливаем название
    }
    // Подключаем сигнал от Оси X об изменении видимого диапазона координат к СЛОТу для переустановки формата времени оси.
    //    connect(customPlot->xAxis, SIGNAL(rangeChanged(QCPRange)), this, SLOT(slotRangeChanged(QCPRange)));

    // Подключаем сигналы событий мыши от полотна графика к слотам для их обработки
    connect(customPlot, &QCustomPlot::mouseDoubleClick, this, &Chart_RWD::slotMousePress);

    // Подключаем сигналы событий мыши от полотна графика к слотам для их обработки
//    connect(customPlot, &QCustomPlot::mousePress, this, &Chart_RWD::slotRightMousePress);

    // Инициализируем трассировщики
    tracer = new QCPItemTracer(customPlot);
    tracer_2 = new QCPItemTracer(customPlot);
    tracer->setVisible(false);
    tracer_2->setVisible(false);

//    title = new QCPTextElement(customPlot);
//    title->setText("");
//    title->setFont(QFont("sans", 12, QFont::Bold));
    // then we add it to the main plot layout:
//    customPlot->plotLayout()->insertRow(0); // insert an empty row above the axis rect
//    customPlot->plotLayout()->addElement(0, 0, title); // place the title in the empty cell we've just created

//    QRegExp rx("^[A-Za-zА-Яа-я0-9.№_#()]{48}$");
//    QValidator *validator = new QRegExpValidator(rx, this);
//    ui->lineEdit_name->setValidator(validator);

    //Выключаем Легенду графика
    customPlot->legend->setVisible(true);
    ui->checkBox_legend->setVisible(true);
    QFont legendFont = font();  // start out with MainWindow's font..
    legendFont.setPointSize(7); // and make a bit smaller for legend
    customPlot->legend->setFont(legendFont);

    draggingLegend = false;

    connect(customPlot, SIGNAL(mouseMove(QMouseEvent*)), this, SLOT(mouseMoveSignal(QMouseEvent*)));
    connect(customPlot, SIGNAL(mousePress(QMouseEvent*)), this, SLOT(mousePressSignal(QMouseEvent*)));
    connect(customPlot, SIGNAL(mouseRelease(QMouseEvent*)), this, SLOT(mouseReleaseSignal(QMouseEvent*)));
    connect(customPlot, SIGNAL(beforeReplot()), this, SLOT(beforeReplot()));


    // Устанавливаем плавающую Легенду
    customPlot->axisRect()->insetLayout()->setInsetPlacement(0, QCPLayoutInset::ipFree);

    QRectF rect = customPlot->axisRect()->insetLayout()->insetRect(0);
    // since insetRect is in axisRect coordinates (0..1), we transform the mouse position:
    QPointF mousePoint((double)customPlot->axisRect()->width(),
                       (double)customPlot->axisRect()->height());
    rect.moveTopLeft(mousePoint-dragLegendOrigin);
    customPlot->axisRect()->insetLayout()->setInsetRect(0, rect);

    // первоначальное включение графиков

    if (ui->checkBox_m_speed->checkState())
        vec_grapics.at(GRAPH::M_speed)->setVisible(true);
    else
    {
        vec_grapics.at(GRAPH::M_speed)->removeFromLegend();
        vec_grapics.at(GRAPH::M_speed)->setVisible(false);
    }

    if (ui->checkBox_m_voltage->checkState())
        vec_grapics.at(GRAPH::M_voltage)->setVisible(true);
    else
    {
        vec_grapics.at(GRAPH::M_voltage)->removeFromLegend();
        vec_grapics.at(GRAPH::M_voltage)->setVisible(false);
    }

    if (ui->checkBox_m_current->checkState())
        vec_grapics.at(GRAPH::M_current)->setVisible(true);
    else
    {
        vec_grapics.at(GRAPH::M_current)->removeFromLegend();
        vec_grapics.at(GRAPH::M_current)->setVisible(false);
    }

    if (ui->checkBox_m_count->checkState())
        vec_grapics.at(GRAPH::M_count)->setVisible(true);
    else
    {
        vec_grapics.at(GRAPH::M_count)->removeFromLegend();
        vec_grapics.at(GRAPH::M_count)->setVisible(false);
    }

    if (ui->checkBox_rwd_pos->checkState())
        vec_grapics.at(GRAPH::Rwd_pos)->setVisible(true);
    else
    {
        vec_grapics.at(GRAPH::Rwd_pos)->removeFromLegend();
        vec_grapics.at(GRAPH::Rwd_pos)->setVisible(false);
    }

    if (ui->checkBox_rwd_pow_voltage->checkState())
        vec_grapics.at(GRAPH::Rwd_driver_temperature)->setVisible(true);
    else
    {
        vec_grapics.at(GRAPH::Rwd_driver_temperature)->removeFromLegend();
        vec_grapics.at(GRAPH::Rwd_driver_temperature)->setVisible(false);
    }

    if (ui->checkBox_rwd_main_voltage->checkState())
        vec_grapics.at(GRAPH::Rwd_main_voltage)->setVisible(true);
    else
    {
        vec_grapics.at(GRAPH::Rwd_main_voltage)->removeFromLegend();
        vec_grapics.at(GRAPH::Rwd_main_voltage)->setVisible(false);
    }

    if (ui->checkBox_error->checkState())
        vec_grapics.at(GRAPH::Rwd_error)->setVisible(true);
    else
    {
        vec_grapics.at(GRAPH::Rwd_error)->removeFromLegend();
        vec_grapics.at(GRAPH::Rwd_error)->setVisible(false);
    }

    if (ui->checkBox_temper->checkState())
        vec_grapics.at(GRAPH::Temperature)->setVisible(true);
    else
    {
        vec_grapics.at(GRAPH::Temperature)->removeFromLegend();
        vec_grapics.at(GRAPH::Temperature)->setVisible(false);
    }

    if (ui->checkBox_pressure->checkState())
        vec_grapics.at(GRAPH::Pressure)->setVisible(true);
    else
    {
        vec_grapics.at(GRAPH::Pressure)->removeFromLegend();
        vec_grapics.at(GRAPH::Pressure)->setVisible(false);
    }

    if (ui->checkBox_hummidity->checkState())
        vec_grapics.at(GRAPH::Humidity)->setVisible(true);
    else
    {
        vec_grapics.at(GRAPH::Humidity)->removeFromLegend();
        vec_grapics.at(GRAPH::Humidity)->setVisible(false);
    }

    {
        if (ui->vibro_x->checkState())
            vec_grapics.at(GRAPH::vibro_X)->setVisible(true);
        else
        {
            vec_grapics.at(GRAPH::vibro_X)->removeFromLegend();
            vec_grapics.at(GRAPH::vibro_X)->setVisible(false);
        }
        if (ui->vibro_y->checkState())
            vec_grapics.at(GRAPH::vibro_Y)->setVisible(true);
        else
        {
            vec_grapics.at(GRAPH::vibro_Y)->removeFromLegend();
            vec_grapics.at(GRAPH::vibro_Y)->setVisible(false);
        }
        if (ui->vibro_z->checkState())
            vec_grapics.at(GRAPH::vibro_Z)->setVisible(true);
        else
        {
            vec_grapics.at(GRAPH::vibro_Z)->removeFromLegend();
            vec_grapics.at(GRAPH::vibro_Z)->setVisible(false);
        }
    }

    newGrid();

    customPlot->rescaleAxes(true);
    allLabel = new QCPItemText(customPlot);
    allLabel->setText("");
}


Chart_RWD::~Chart_RWD()
{
}

//  нажатие правой кнопкой мыши
//void Chart_RWD::slotRightMousePress(QMouseEvent *event)
//{
//    if (event->button() == Qt::MouseButton::RightButton)
//    {
//        m_menu = new QMenu;
//        QAction* exitAction = m_menu->addAction( "Добавить контрольную точку" );
//        connect(exitAction, &QAction::triggered, this, [this, event] () { slotAddPodpis(event); });

//        if (m_menu) {
//            m_menu->exec(event->globalPos());
//        }
//    }
//}

void Chart_RWD::slotAddPodpis(QMouseEvent *event) {

    ui->checkBox_controlPoints->setChecked(true);

    QCPItemTracer *tr = new QCPItemTracer(customPlot);      // Трасировщик по точкам графика
    tr->setVisible(false);
    // Определяем координату X на графике, где был произведён клик мышью
    double coordX = customPlot->xAxis->pixelToCoord(event->pos().x());
    // По координате X клика мыши определим ближайшие координаты для трассировщика
    double coordY = customPlot->yAxis->pixelToCoord(event->pos().y());
    // По координате X клика мыши определим ближайшие координаты для трассировщика
    tr->setGraphKey(coordX);
    addPodpis(tr, coordX, coordY);
}


//  выделение фоном времени работы таймера
void Chart_RWD::addRectangleColor(QDateTime time_stop)
{
    if (timer_start) {
        double coordXStop = (time_stop.toSecsSinceEpoch());
        if (rect.size())
        {
            delete rect.back();
            rect.pop_back();
        }

        QCPItemRect *xRect = new QCPItemRect(customPlot);
        xRect->setVisible(true);
        xRect->setPen(QPen(Qt::transparent));
        xRect->setBrush(QBrush(QColor(100,120,100,25)));
        xRect->topLeft->setType(QCPItemPosition::ptPlotCoords);
        xRect->topLeft->setCoords(coordXStart, 15000 );
        xRect->bottomRight->setType(QCPItemPosition::ptPlotCoords);
        xRect->bottomRight->setCoords(coordXStop, -15000);
        rect.push_back(xRect);
    }
}

bool Chart_RWD::getTimer_start_status()
{
    return timer_start;
}

std::vector<QString> Chart_RWD::getLegendData()
{
    std::vector<QString> res{};
    if (label_legend.size())
    {
        for (auto vstr : label_legend)
        {
            if (vstr.size() > 1)
                res.push_back(vstr.front());
        }
    }
    return res;
}


void Chart_RWD::addPodpis(QCPItemTracer *tr, double coordX, double coordY)
{
    QCPItemLine *l = new QCPItemLine(customPlot);
    QPen Pen;
    Pen.setColor(QColor(Qt::gray)); // Устанавливаем цвет линии
    if (coordY != 5.0) {
        Pen.setWidthF(2);
        Pen.setStyle(Qt::DotLine);
    }
    else {
        Pen.setWidthF(1);
        Pen.setStyle(Qt::SolidLine);
    }
    l->setPen(Pen);
    lines.push_back(l);
    l->start->setCoords(coordX, 15000);
    l->end->setCoords(coordX, -15000);

    QCPItemText *textLabel = new QCPItemText(customPlot);
    label.push_back(textLabel);
    textLabel->setBrush(QBrush(Qt::white));
    textLabel->setText(" " + QString::number(label.size()) + " ");
    textLabel->setFont(QFont("sans", 8, QFont::Bold));
    textLabel->setPen(QPen(Qt::gray)); // show gray border around text
    textLabel->position->setCoords(coordX, coordY); // place position at center/top of axis rect
    allLabel->setBrush(QBrush(Qt::white));
    allLabel->setPositionAlignment(Qt::AlignLeft | Qt::AlignTop);
    allLabel->setTextAlignment (Qt::AlignLeft);
    allLabel->position->setType(QCPItemPosition::ptAxisRectRatio);
    allLabel->position->setCoords(0.01, 0.1);

    QString text{};
    std::vector<QString> str{};
    str.push_back(QString::number(label.size()) + ". ");
    label_legend.push_back(str);

    tr->setVisible(false);
    for (int i = 0; i < GRAPH::COUNT;  i++) {
        if (customPlot->graph(i)->visible())
        {
            tr->setGraph(customPlot->graph(i));   // Трассировщик будет работать с графиком i
            tr->updatePosition();
            if (QString::number(tracer->position->value()) != "nan")
            {
                if (i == GRAPH::M_speed)
                    text += "Скорость: " + QString::number(tr->position->value(), 'f', 1) + " об/мин  ";
                else if (i == GRAPH::M_voltage)
                    text += "Двигатель: " + QString::number(tr->position->value(), 'f', 1) + " В  ";
                else if (i == GRAPH::M_current)
                    text += "Двигатель: " + QString::number(tr->position->value(), 'f', 0) + " mA  ";
                else if (i == GRAPH::M_count)
                    text += "Ротор: " + QString::number(tr->position->value(), 'f', 0) + "  ";
                else if (i == GRAPH::Rwd_pos)
                    text += "Клапан: " + QString::number(tr->position->value(), 'f', 1) + " %  ";
                else if (i == GRAPH::Rwd_driver_temperature)
                    text += "Температура driver: " + QString::number(tr->position->value(), 'f', 1) + " ˚C  ";
                else if (i == GRAPH::Rwd_main_voltage)
                    text += "Нагрузка: " + QString::number(tr->position->value(), 'f', 1) + " Т  ";
                else if (i == GRAPH::Rwd_error)
                    text += "Ошибки: " + QString::number(tr->position->value(), 'f', 0) + "  ";
                else if (i == GRAPH::Pressure)
                    text += "Давление: " + QString::number(tr->position->value(), 'f', 1) + " мПа  ";
                else if (i == GRAPH::Temperature)
                    text += "Температура: " + QString::number(tr->position->value(), 'f', 1) + " ˚C  ";
                else if (i == GRAPH::Humidity)
                    text += "Влажность: " + QString::number(tr->position->value(), 'f', 0) + " %  ";
                else if (i == GRAPH::vibro_X)
                    text += "Вибро X: " + QString::number(tr->position->value(), 'f', 0) + " g  ";
                else if (i == GRAPH::vibro_Y)
                    text += "Вибро Y: " + QString::number(tr->position->value(), 'f', 0) + " g  ";
                else if (i == GRAPH::vibro_Z)
                    text += "Вибро Z: " + QString::number(tr->position->value(), 'f', 0) + " g  ";
            }
        }
    }
    label_legend.back().push_back(text);
    allLabel->setFont(QFont("sans", 8));
    text.clear();
    for (const auto &str : label_legend){
        for (auto s : str) {
            text +=s;
        }
        text += "\n";
    }
    text.chop(1);
    allLabel->setText(text);
    allLabel->setBrush(QBrush(Qt::white));
    QLineEdit *line = new QLineEdit(QString::number(label.size()) + ". ");
//    ui->verticalLayout_legend->addWidget(line);
    connect(line, SIGNAL(textEdited(QString)), this, SLOT(slotTextLegendChanget(QString)));
}


void Chart_RWD::slotTextLegendChanget (const QString &text)
{
    for (int i = 0; i < ui->gridLayout_2->count(); i++)
    {
        QLineEdit *line = qobject_cast<QLineEdit*>(ui->gridLayout_2->itemAt(i)->widget());
        if (text == line->text())
        {
            label_legend.at(i).at(0) = text + ": ";
        }
    }

    QString t{};
    for (const auto &str : label_legend){
        for (auto s : str) {
            t +=s;
        }
        t += "\n";
    }
    t.chop(1);
    allLabel->setText(t);
}


void Chart_RWD::update (const DATA_DOWNHOLLE &newData, const QDateTime &timestamp)
{

    if (newData.m_speed == 0 && newData.m_voltage == 0 && newData.m_current == 0 && newData.m_count == 0 && newData.rwd_pos == 0)
        return;

    auto t = timestamp.toSecsSinceEpoch();
    vec_grapics.at(GRAPH::Pressure)->addData(t, newData.pressure / 100.0);
    vec_grapics.at(GRAPH::Temperature)->addData(t, newData.temp / 10.0 - Chart_RWD::T500 / 10);
    vec_grapics.at(GRAPH::Humidity)->addData(t, newData.humidity);
    vec_grapics.at(GRAPH::M_speed)->addData(t, std::abs(newData.m_speed));
    vec_grapics.at(GRAPH::M_voltage)->addData(t, newData.m_voltage / 100.0);
    vec_grapics.at(GRAPH::M_current)->addData(t, newData.m_current);
    vec_grapics.at(GRAPH::M_count)->addData(t, newData.m_count);
    vec_grapics.at(GRAPH::Rwd_pos)->addData(t, newData.rwd_pos / 100.0);
    vec_grapics.at(GRAPH::Rwd_main_voltage)->addData(t, newData.rwd_main_voltage / 100.0);
    vec_grapics.at(GRAPH::Rwd_driver_temperature)->addData(t, newData.rwd_driver_temperature);
    vec_grapics.at(GRAPH::Rwd_error)->addData(t, newData.rwd_error);
    {
        vec_grapics.at(GRAPH::vibro_X)->addData(t, newData.vibro_x / 10.0);
        vec_grapics.at(GRAPH::vibro_Y)->addData(t, newData.vibro_y / 10.0);
        vec_grapics.at(GRAPH::vibro_Z)->addData(t, newData.vibro_z / 10.0);
    }

    if (ui->checkBox_autoScale->isChecked()){

        if (t > customPlot->xAxis->range().upper)
        {
            customPlot->xAxis->setRange(customPlot->xAxis->range().lower, customPlot->xAxis->range().upper + (customPlot->xAxis->range().upper - customPlot->xAxis->range().lower) / 2);
        }
        //        customPlot->yAxis->setRange(MIN_RANGE_VALUE, MAX_RANGE_VALUE);
    }
    addRectangleColor(timestamp);
}


void Chart_RWD::replot()
{
    if (vec_grapics.size()){
        customPlot->replot(QCustomPlot::rpRefreshHint);
    }
}


void Chart_RWD::rescale()
{
    if (vec_grapics.size() > 1) {
        if (ui->checkBox_autoScale->isChecked()){
            customPlot->rescaleAxes(true);      // Масштабируем график по данным
        }
        else
            customPlot->rescaleAxes(false);
    }
}

void Chart_RWD::clear()
{
    if (vec_grapics.size())
        for (auto i = 0; i < vec_grapics.size(); i++)
            customPlot->graph(i)->data().data()->clear();

//    on_pushButton_resetDuration_clicked();

    auto timeStart = QDateTime::currentDateTime().toSecsSinceEpoch();
    customPlot->xAxis->setRange(timeStart, timeStart + RANGE_TICKS_TO_DISPLAY);

//    deleteAllLegend();

    if (rect.size())
        for (auto &r : rect)
            delete r;
    rect.clear();
    if (rect_big.size())
        for (auto &r : rect_big)
            delete r;
    rect_big.clear();
}

//QString Chart_RWD::getName()
//{
//    return ui->lineEdit_name->text();
//}

//void Chart_RWD::setName(QString &str)
//{
//    ui->lineEdit_name->setText(str);
//    title->setText(str);
//}

void Chart_RWD::timerStart(QDateTime time_start)
{
    QCPItemTracer *tracer_start_timer = new QCPItemTracer(customPlot);
    tracer_start_timer->setGraphKey(time_start.toSecsSinceEpoch());
    tracer_start_timer->setGraph(customPlot->graph(GRAPH::M_speed));
    coordXStart = tracer_start_timer->position->key();
    timer_start = true;
    addPodpis(tracer_start_timer, coordXStart);
}

void Chart_RWD::timerStop()
{
    timer_start = false;
    if (rect.size())
    {
        QCPItemRect *xRect = new QCPItemRect(customPlot);
        xRect->setVisible(true);
        xRect->setPen(QPen(Qt::transparent));
        xRect->setBrush(QBrush(QColor(100,120,100,25)));
        xRect->topLeft->setType(QCPItemPosition::ptPlotCoords);
        xRect->topLeft->setCoords(rect.back()->topLeft->coords());
        xRect->bottomRight->setType(QCPItemPosition::ptPlotCoords);
        xRect->bottomRight->setCoords(rect.back()->bottomRight->coords());

        delete rect.back();
        rect.pop_back();

        rect_big.push_back(xRect);
    }
}


void Chart_RWD::slotMousePress(QMouseEvent *event)
{
    tracer->setVisible(true);
    tracer_2->setVisible(true);
    //    // Определяем координату X на графике, где был произведён клик мышью
    double coordX = customPlot->xAxis->pixelToCoord(event->pos().x());

    //    // По координате X клика мыши определим ближайшие координаты для трассировщика
    tracer->setGraphKey(coordX);

    //    // Выводим координаты точки графика, где установился трассировщик, в lineEdit
    QDateTime timestamp;
    timestamp.setTime_t(tracer->position->key());

    for (int i = 0; i < GRAPH::COUNT;  i++) {
        if (customPlot->graph(i)->visible())
        {
            tracer->setGraph(customPlot->graph(i));   // Трассировщик будет работать с графиком i
            tracer->updatePosition();
            if (QString::number(tracer->position->value()) != "nan")
            {
                if (i == GRAPH::Pressure)
                    customPlot->graph(i)->setName("Давление: " + QString::number(tracer->position->value(), 'f', 1) + " мПа");
                else if (i == GRAPH::Temperature)
                    customPlot->graph(i)->setName("Температура: " + QString::number(tracer->position->value(), 'f', 1) + " ˚C");
                else if (i == GRAPH::Humidity)
                    customPlot->graph(i)->setName("Влажность: " + QString::number(tracer->position->value(), 'f', 0) + "%");
                else if (i == GRAPH::M_speed)
                    customPlot->graph(i)->setName("Скорость: " + QString::number(tracer->position->value(), 'f', 1) + " об/мин");
                else if (i == GRAPH::M_voltage)
                    customPlot->graph(i)->setName("Двигатель: " + QString::number(tracer->position->value(), 'f', 1) + " В");
                else if (i == GRAPH::M_current)
                    customPlot->graph(i)->setName("Двигатель: " + QString::number(tracer->position->value(), 'f', 1) + " mA");
                else if (i == GRAPH::M_count)
                    customPlot->graph(i)->setName("Ротор: " + QString::number(tracer->position->value(), 'f', 0));
                else if (i == GRAPH::Rwd_pos)
                    customPlot->graph(i)->setName("Клапан: " + QString::number(tracer->position->value(), 'f', 1) + "%");
                else if (i == GRAPH::Rwd_main_voltage)
                    customPlot->graph(i)->setName("Нагрузка: " + QString::number(tracer->position->value(), 'f', 1) + " Т");
                else if (i == GRAPH::Rwd_driver_temperature)
                    customPlot->graph(i)->setName("Температура driver: " + QString::number(tracer->position->value(), 'f', 1) + " ˚C");
                else if (i == GRAPH::vibro_X)
                    customPlot->graph(i)->setName("Вибро X: " + QString::number(tracer->position->value(), 'f', 1) + " g");
                else if (i == GRAPH::vibro_Y)
                    customPlot->graph(i)->setName("Вибро Y: " + QString::number(tracer->position->value(), 'f', 1) + " g");
                else if (i == GRAPH::vibro_Z)
                    customPlot->graph(i)->setName("Вибро Z: " + QString::number(tracer->position->value(), 'f', 1) + " g");
                if (i == GRAPH::Rwd_error)
                    customPlot->graph(i)->setName("Ошибки: " + QString::number(tracer->position->value(), 'f', 0));
            }
        }
        else
        {
            if (i == GRAPH::Pressure)
                customPlot->graph(i)->setName("Давление: ");
            else if (i == GRAPH::Temperature)
                customPlot->graph(i)->setName("Температура: ");
            else if (i == GRAPH::Humidity)
                customPlot->graph(i)->setName("Влажность: ");
            else if (i == GRAPH::M_speed)
                customPlot->graph(i)->setName("Скорость: ");
            else if (i == GRAPH::M_voltage)
                customPlot->graph(i)->setName("Двигатель: ");
            else if (i == GRAPH::M_current)
                customPlot->graph(i)->setName("Двигатель: ");
            else if (i == GRAPH::M_count)
                customPlot->graph(i)->setName("Ротор: ");
            else if (i == GRAPH::Rwd_pos)
                customPlot->graph(i)->setName("Клапан: ");
            else if (i == GRAPH::Rwd_main_voltage)
                customPlot->graph(i)->setName("Нагрузка: ");
            else if (i == GRAPH::Rwd_driver_temperature)
                customPlot->graph(i)->setName("Питание: ");
            else if (i == GRAPH::vibro_X)
                customPlot->graph(i)->setName("Вибро X: ");
            else if (i == GRAPH::vibro_Y)
                customPlot->graph(i)->setName("Вибро Y: ");
            else if (i == GRAPH::vibro_Z)
                customPlot->graph(i)->setName("Вибро Z: ");
            if (i == GRAPH::Rwd_error)
                customPlot->graph(i)->setName("Ошибки: ");
        }
    }
    auto _t = tracer->position->key();
    QTime t(0, 0, 0, 0);
    t = t.addSecs(double(_t) + 60*60*3);
}

void Chart_RWD::on_pushButton_2_clicked()
{
    QDateTime timestamp = QDateTime::currentDateTime();
    chart_image_patch = "log/BMP/";
    chart_image_patch += timestamp.toString("dd.MM.yyyy_hh.mm");
    chart_image_patch += "_RWD.bmp";
    customPlot->saveBmp(chart_image_patch, 1000, 480);
}

void Chart_RWD::save_image_report()
{
//    on_pushButton_resetDuration_clicked();
    this->replot();

    QDateTime timestamp = QDateTime::currentDateTime();
    chart_image_patch = "log/BMP/";
    chart_image_patch += timestamp.toString("dd.MM.yyyy_hh.mm");
    chart_image_patch += "_RWD_report.bmp";
    customPlot->saveBmp(chart_image_patch, 1000, 480);
}

//void Chart_RWD::on_lineEdit_name_textChanged(const QString &arg1)
//{
//    title->setText(arg1);
//}

//void Chart_RWD::on_pushButton_resetDuration_clicked()
//{
//    time.clear();
//    tracer->setVisible(false);
//    tracer_2->setVisible(false);
//    ui->label_time1->setText("");
//    ui->label_time2->setText("");
//    ui->label_durtion_2_1->setText("");
//}

void Chart_RWD::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Control){
        customPlot->axisRect()->setRangeZoom(Qt::Vertical);
        customPlot->axisRect()->setRangeDrag(Qt::Vertical) ;   // Включаем перетаскивание по Y

//        ui->pushButton_rem_leg->setText("Очистить");
    }
}

void Chart_RWD::keyReleaseEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Control)
    {
        customPlot->axisRect()->setRangeZoom(Qt::Horizontal);
        customPlot->axisRect()->setRangeDrag(Qt::Horizontal) ;   // Включаем перетаскивание по X
//        ui->pushButton_rem_leg->setText("Удалить");
    }
}

void Chart_RWD::newGrid()
{
    auto time = QDateTime::currentDateTime().toSecsSinceEpoch();
    customPlot->xAxis->setRange(time, time + RANGE_TICKS_TO_DISPLAY);

    // Настраиваем шрифт по осям координат
    customPlot->xAxis->setTickLabelFont(QFont(QFont().family(), 8));
    customPlot->yAxis->setTickLabelFont(QFont(QFont().family(), 8));
    customPlot->yAxis2->setTickLabelFont(QFont(QFont().family(), 8));
    customPlot->xAxis->setLabel("час:мин:сек");

    /* X Axis: Style */
    customPlot->xAxis->grid()->setPen(QPen(QColor(170, 170, 170, 255), 1, Qt::SolidLine));
    customPlot->xAxis->grid()->setSubGridPen(QPen(QColor(170, 170, 170, 255), 1, Qt::DotLine));
    customPlot->xAxis->grid()->setVisible(true);
    customPlot->xAxis->grid()->setSubGridVisible(true);
    customPlot->xAxis->setBasePen(QPen(QColor(170, 170, 170, 255)));
    customPlot->xAxis->setTickPen(QPen(QColor(170, 170, 170, 255)));
    customPlot->xAxis->setSubTickPen(QPen(QColor(170, 170, 170, 255)));
    //    customPlot->xAxis->setUpperEnding(QCPLineEnding::esSpikeArrow);
    customPlot->xAxis->setTickLabelColor(QColor(50, 50, 50, 255));

    customPlot->yAxis->setRange(MIN_RANGE, MAX_RANGE);

    /* Y Axis */
    customPlot->yAxis->grid()->setPen(QPen(QColor(170, 170, 170, 255), 1, Qt::SolidLine));
    customPlot->yAxis->grid()->setSubGridPen(QPen(QColor(170, 170, 170, 255), 1, Qt::DotLine));
    customPlot->yAxis->grid()->setVisible(true);
    customPlot->yAxis->grid()->setSubGridVisible(true);
    customPlot->yAxis->setBasePen(QPen(QColor(170, 170, 170, 255)));
    customPlot->yAxis->setTickPen(QPen(QColor(170, 170, 170, 255)));
    customPlot->yAxis->setSubTickPen(QPen(QColor(170, 170, 170, 255)));
    //    customPlot->yAxis->setUpperEnding(QCPLineEnding::esSpikeArrow);
    customPlot->yAxis->setTickLabelColor(QColor(50, 50, 50, 255));
    customPlot->yAxis->setLabel("");

    customPlot->yAxis2->setVisible(true);
    customPlot->yAxis2->setTickLabelColor(QColor(QColorConstants::Svg::black));
    customPlot->yAxis2->setRange(-1.0 * MAX_VALUE_ROTOR, 1.0 * MAX_VALUE_ROTOR);
    customPlot->yAxis2->setLabel("Ротор");
}

QString Chart_RWD::get_chart_image_patch()
{
    return chart_image_patch;
}

void Chart_RWD::resizeX(QDateTime time_start, QDateTime time_end)
{
    customPlot->xAxis->setRange(time_start.toSecsSinceEpoch() - 60, time_end.toSecsSinceEpoch() + 60);
    this->replot();
}

/*
void Chart_RWD::on_pushButton_rem_leg_clicked()
{
    if (ui->pushButton_rem_leg->text() == "Удалить")
    {
        if (ui->verticalLayout_legend->count() > 0)
        {
            QLineEdit *line = qobject_cast<QLineEdit*>(ui->verticalLayout_legend->itemAt(ui->verticalLayout_legend->count()-1)->widget());
            delete line;

            delete label.back();
            label.pop_back();

            delete lines.back();
            lines.pop_back();

            label_legend.pop_back();
            QString t{};
            for (const auto &str : label_legend){
                for (auto s : str) {
                    t +=s;
                }
                t += "\n";
            }
            allLabel->setText(t);
        }
    }
    else {
        deleteAllLegend();
    }
}
void Chart_RWD::deleteAllLegend()
{
    while (ui->verticalLayout_legend->count())
    {
        QLineEdit *line = qobject_cast<QLineEdit*>(ui->verticalLayout_legend->itemAt(0)->widget());
        delete line;
    }

    while (label.size())
    {
        delete label.back();
        label.pop_back();
    }
    while (lines.size())
    {
        delete lines.back();
        lines.pop_back();
    }

    label_legend.clear();
    allLabel->setText("");
}
*/

void Chart_RWD::on_checkBox_legend_stateChanged(int arg1)
{
    customPlot->legend->setVisible(arg1);
}


//void Chart_RWD::on_checkBoxcontrolPoints_stateChanged(int arg1)
//{
//    allLabel->setVisible(arg1);
//}

/*  двигаем легенду */
void Chart_RWD::mouseMoveSignal(QMouseEvent *event)
{
    if (draggingLegend)
    {
        QRectF rect = customPlot->axisRect()->insetLayout()->insetRect(0);
        // since insetRect is in axisRect coordinates (0..1), we transform the mouse position:
        QPointF mousePoint((event->pos().x()-customPlot->axisRect()->left())/(double)customPlot->axisRect()->width(),
                           (event->pos().y()-customPlot->axisRect()->top())/(double)customPlot->axisRect()->height());
        rect.moveTopLeft(mousePoint-dragLegendOrigin);
        customPlot->axisRect()->insetLayout()->setInsetRect(0, rect);
        customPlot->replot();
    }

}

void Chart_RWD::mousePressSignal(QMouseEvent *event)
{
    if (customPlot->legend->selectTest(event->pos(), false) > 0)
    {
        customPlot->setInteraction(QCP::iRangeZoom,false);   // Выключаем взаимодействие удаления/приближения
        customPlot->setInteraction(QCP::iRangeDrag, false);  // Выключаем взаимодействие перетаскивания графика
        draggingLegend = true;
        // since insetRect is in axisRect coordinates (0..1), we transform the mouse position:
        QPointF mousePoint((event->pos().x()-customPlot->axisRect()->left())/(double)customPlot->axisRect()->width(),
                           (event->pos().y()-customPlot->axisRect()->top())/(double)customPlot->axisRect()->height());
        dragLegendOrigin = mousePoint-customPlot->axisRect()->insetLayout()->insetRect(0).topLeft();
    }
}

void Chart_RWD::mouseReleaseSignal(QMouseEvent *event)
{
    Q_UNUSED(event)
    draggingLegend = false;
    customPlot->setInteraction(QCP::iRangeZoom,true);   // Включаем взаимодействие удаления/приближения
    customPlot->setInteraction(QCP::iRangeDrag, true);  // Включаем взаимодействие перетаскивания графика
}

void Chart_RWD::beforeReplot()
{
    // this is to prevent the legend from stretching if the plot is stretched.
    // Since we've set the inset placement to be ipFree, the width/height of the legend
    // is also defined in axisRect coordinates (0..1) and thus would stretch.
    // This is due to change in a future release (probably QCP 2.0) since it's basically a design mistake.
    customPlot->legend->setMaximumSize(customPlot->legend->minimumOuterSizeHint());
}



void Chart_RWD::on_checkBox_m_speed_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::M_speed)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::M_speed)->addToLegend(): vec_grapics.at(GRAPH::M_speed)->removeFromLegend();
}


void Chart_RWD::on_checkBox_m_voltage_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::M_voltage)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::M_voltage)->addToLegend(): vec_grapics.at(GRAPH::M_voltage)->removeFromLegend();
}


void Chart_RWD::on_checkBox_m_current_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::M_current)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::M_current)->addToLegend(): vec_grapics.at(GRAPH::M_current)->removeFromLegend();
}


void Chart_RWD::on_checkBox_m_count_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::M_count)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::M_count)->addToLegend(): vec_grapics.at(GRAPH::M_count)->removeFromLegend();
}


void Chart_RWD::on_checkBox_rwd_pos_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::Rwd_pos)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::Rwd_pos)->addToLegend(): vec_grapics.at(GRAPH::Rwd_pos)->removeFromLegend();
}


void Chart_RWD::on_checkBox_rwd_pow_voltage_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::Rwd_driver_temperature)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::Rwd_driver_temperature)->addToLegend(): vec_grapics.at(GRAPH::Rwd_driver_temperature)->removeFromLegend();
}


void Chart_RWD::on_checkBox_rwd_main_voltage_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::Rwd_main_voltage)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::Rwd_main_voltage)->addToLegend(): vec_grapics.at(GRAPH::Rwd_main_voltage)->removeFromLegend();
}


void Chart_RWD::on_checkBox_error_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::Rwd_error)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::Rwd_error)->addToLegend(): vec_grapics.at(GRAPH::Rwd_error)->removeFromLegend();
}


void Chart_RWD::on_checkBox_temper_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::Temperature)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::Temperature)->addToLegend(): vec_grapics.at(GRAPH::Temperature)->removeFromLegend();
}


void Chart_RWD::on_checkBox_pressure_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::Pressure)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::Pressure)->addToLegend(): vec_grapics.at(GRAPH::Pressure)->removeFromLegend();
}


void Chart_RWD::on_checkBox_hummidity_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::Humidity)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::Humidity)->addToLegend(): vec_grapics.at(GRAPH::Humidity)->removeFromLegend();
}


void Chart_RWD::on_pushButton_clear_charts_clicked()
{
    clear();
}


void Chart_RWD::on_checkBox_controlPoints_stateChanged(int arg1)
{
    allLabel->setVisible(arg1);
}

void Chart_RWD::on_pushButton_clicked()
{
    customPlot->rescaleAxes(true);
    customPlot->yAxis2->setRange(-1.0 * MAX_VALUE_ROTOR, 1.0 * MAX_VALUE_ROTOR);
    customPlot->replot();
}

void Chart_RWD::on_vibro_x_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::vibro_X)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::vibro_X)->addToLegend(): vec_grapics.at(GRAPH::vibro_X)->removeFromLegend();
}


void Chart_RWD::on_vibro_y_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::vibro_Y)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::vibro_Y)->addToLegend(): vec_grapics.at(GRAPH::vibro_Y)->removeFromLegend();
}


void Chart_RWD::on_vibro_z_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::vibro_Z)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::vibro_Z)->addToLegend(): vec_grapics.at(GRAPH::vibro_Z)->removeFromLegend();
}

