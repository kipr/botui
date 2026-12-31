#include "ServosWidget.h"
#include "ui_ServosWidget.h"
#include "RootController.h"
#include "Device.h"
#include "NumpadDialog.h"
#include "UiStandards.h"

#include <kipr/servo/servo.h>

#include <QButtonGroup>
#include <QDebug>
#include <QSignalBlocker>

namespace
{
const int servoMaximum = 2047;
const int servoCenter = 1024;
}

ServosWidget::ServosWidget(Device *device, QWidget *parent)
	: StandardWidget(device, parent),
	ui(new Ui::ServosWidget),
	m_provider(new NumpadDialog(tr("Servo position"), NumpadDialog::Integer, 0, servoMaximum, this))
{
	ui->setupUi(this);
	performStandardSetup(tr("Servos"));
	
	m_ports = UiStandards::setUpSegments(ui->ports,
		{ tr("Servo 0"), tr("Servo 1"), tr("Servo 2"), tr("Servo 3") });
	ui->number->setInputProvider(m_provider);
	ui->unit->setText(tr("position, 0–%1").arg(servoMaximum));
	ui->slider->setRange(0, servoMaximum);
	
	connect(ui->slider, &QSlider::valueChanged, this, &ServosWidget::positionChanged);
	connect(ui->number, &QLineEdit::textEdited, this, &ServosWidget::manualEntry);
	connect(m_ports, &QButtonGroup::idToggled, this, &ServosWidget::activeChanged);
	connect(ui->enabled, &QCheckBox::toggled, this, &ServosWidget::enabledToggled);
	connect(ui->bigDown, &QPushButton::clicked, this, [this]() { step(-100); });
	connect(ui->down, &QPushButton::clicked, this, [this]() { step(-10); });
	connect(ui->center, &QPushButton::clicked, this, [this]() { ui->slider->setValue(servoCenter); });
	connect(ui->up, &QPushButton::clicked, this, [this]() { step(10); });
	connect(ui->bigUp, &QPushButton::clicked, this, [this]() { step(100); });
	
	activeChanged(0, true);
}

ServosWidget::~ServosWidget()
{
	delete ui;
	delete m_provider;
}

void ServosWidget::positionChanged(int value)
{
	ui->number->setText(QString::number(value));
	set_servo_position(m_ports->checkedId(), value);
}

void ServosWidget::activeChanged(int port, bool checked)
{
	if (!checked)
		return;
	// Setting the slider sends the position the servo already has.
	ui->slider->setValue(get_servo_position(port));
	ui->number->setText(QString::number(ui->slider->value()));
	showEnabled();
}

void ServosWidget::enabledToggled(bool enabled)
{
	const int port = m_ports->checkedId();
	if (enabled)
		enable_servo(port);
	else
		disable_servo(port);
	showEnabled();
}

void ServosWidget::step(int delta)
{
	ui->slider->setValue(ui->slider->value() + delta);
}

void ServosWidget::manualEntry(const QString &text)
{
	ui->slider->setValue(text.toInt());
}

void ServosWidget::showEnabled()
{
	{
		const QSignalBlocker blocker(ui->enabled);
		ui->enabled->setChecked(get_servo_enabled(m_ports->checkedId()));
	}
	for (int i = 0; i < 4; ++i) {
		const bool enabled = get_servo_enabled(i);
		UiStandards::setSegmentDetail(m_ports->button(i), enabled ? tr("on") : tr("off"), enabled);
	}
}
