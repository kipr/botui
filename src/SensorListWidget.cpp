#include "SensorListWidget.h"
#include "ui_SensorListWidget.h"

#include "SensorModel.h"
#include "MenuBar.h"

#include <QItemDelegate>
#include <QHeaderView>
#include <QTimer>
#include <QDebug>
#include <QPainter>

// Draws a sensor's name, or its reading in monospace at the right, on rows
// divided like botui's other lists.
class SensorItemDelegate : public QItemDelegate
{
public:
  SensorItemDelegate(QObject *const parent = 0);
  virtual void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const;
};

SensorItemDelegate::SensorItemDelegate(QObject *const parent)
  : QItemDelegate(parent)
{
}

void SensorItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
  const bool reading = index.column() == 1;
  painter->save();
  painter->setPen(QColor(0xD6DBE1));
  painter->drawLine(option.rect.bottomLeft(), option.rect.bottomRight());
  QFont font = option.font;
  if(reading) font.setFamily("Atkinson Hyperlegible Mono");
  font.setPixelSize(reading ? 22 : 20);
  font.setWeight(reading ? QFont::Bold : QFont::DemiBold);
  painter->setFont(font);
  painter->setPen(QColor(0x07090B));
  painter->drawText(option.rect.adjusted(20, 0, -20, 0),
    (reading ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter, index.data().toString());
  painter->restore();
}

SensorListWidget::SensorListWidget(Device *device, QWidget *parent)
	: StandardWidget(device, parent)
	, ui(new Ui::SensorListWidget())
  , _model(new SensorModel(this))
{
	ui->setupUi(this);
	
	performStandardSetup(tr("Sensor List"));

	ui->sensors->setModel(_model);
  	ui->sensors->setItemDelegate(new SensorItemDelegate(this));
	ui->sensors->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
	ui->sensors->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
	ui->sensors->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
	ui->sensors->horizontalHeader()->resizeSection(1, 200);
	
  	QTimer *timer = new QTimer(this);
  	_model->connect(timer, SIGNAL(timeout()), SLOT(update()));
  	timer->start(200); // 5 FPS
}

SensorListWidget::~SensorListWidget()
{
	delete ui;
}
