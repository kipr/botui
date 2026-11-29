#include "CombinedMotorWidget.h"
#include "ui_CombinedMotorWidget.h"

#include "UiStandards.h"

#include <QButtonGroup>
#include <QSignalBlocker>
#include <QTimer>

#include <kipr/kipr.h>

namespace
{
const int powerLimit = 100;
const int velocityLimit = 1500;

// Negative numbers get a minus sign, which is easier to read than a hyphen.
QString signedNumber(int value)
{
	if (value > 0)
		return QStringLiteral("+%1").arg(value);
	if (value < 0)
		return QStringLiteral("−%1").arg(-value);
	return QStringLiteral("0");
}
}

CombinedMotorWidget::CombinedMotorWidget(Device *device, QWidget *parent)
	: StandardWidget(device, parent),
	ui(new Ui::CombinedMotorWidget),
	m_power{},
	m_velocity{}
{
	ui->setupUi(this);
	
	performStandardSetup(tr("Motors"));
	
	m_ports = UiStandards::setUpSegments(ui->ports,
		{ tr("Motor 0"), tr("Motor 1"), tr("Motor 2"), tr("Motor 3") });
	m_modes = UiStandards::setUpSegments(ui->modes, { tr("Power"), tr("Velocity") });
	connect(m_ports, &QButtonGroup::idToggled, this, &CombinedMotorWidget::portChanged);
	connect(m_modes, &QButtonGroup::idToggled, this, &CombinedMotorWidget::modeChanged);
	
	connect(ui->slider, &QSlider::valueChanged, this, &CombinedMotorWidget::valueChanged);
	connect(ui->stop, &QPushButton::clicked, this, &CombinedMotorWidget::stop);
	connect(ui->bigDown, &QPushButton::clicked, this, [this]() { step(-1, true); });
	connect(ui->down, &QPushButton::clicked, this, [this]() { step(-1, false); });
	connect(ui->up, &QPushButton::clicked, this, [this]() { step(1, false); });
	connect(ui->bigUp, &QPushButton::clicked, this, [this]() { step(1, true); });
	connect(ui->clearPosition, &QPushButton::clicked, this, &CombinedMotorWidget::clearPosition);
	
	QTimer *timer = new QTimer(this);
	connect(timer, SIGNAL(timeout()), SLOT(update()));
	timer->start(100);
	
	ao();
	showMotor();
}

CombinedMotorWidget::~CombinedMotorWidget()
{
	ao();

	delete ui;
}

void CombinedMotorWidget::portChanged(int port, bool checked)
{
	Q_UNUSED(port);
	if (checked)
		showMotor();
}

// Changing mode stops the motor, as switching between the Power and Velocity
// tabs did.
void CombinedMotorWidget::modeChanged(int mode, bool checked)
{
	Q_UNUSED(mode);
	if (!checked)
		return;
	stop();
	showMotor();
}

void CombinedMotorWidget::valueChanged(int value)
{
	const int port = m_ports->checkedId();
	if (m_modes->checkedId() == Power) {
		m_power[port] = value;
		m_velocity[port] = 0;
		motor_power(port, value);
	} else {
		m_velocity[port] = value;
		m_power[port] = 0;
		move_at_velocity(port, value);
	}
	showState();
}

void CombinedMotorWidget::stop()
{
	const int port = m_ports->checkedId();
	off(port);
	m_power[port] = 0;
	m_velocity[port] = 0;
	const QSignalBlocker blocker(ui->slider);
	ui->slider->setValue(0);
	showState();
}

// In Power, the outer steps go all the way, as Forward and Backward did.
void CombinedMotorWidget::step(int direction, bool big)
{
	if (m_modes->checkedId() == Power)
		ui->slider->setValue(big ? direction * powerLimit : ui->slider->value() + direction * 10);
	else
		ui->slider->setValue(ui->slider->value() + direction * (big ? 500 : 100));
}

void CombinedMotorWidget::update()
{
	ui->position->setText(QString::number(get_motor_position_counter(m_ports->checkedId())));
}

void CombinedMotorWidget::clearPosition()
{
	clear_motor_position_counter(m_ports->checkedId());
}

// Shows the selected port in the selected mode without driving the motor.
void CombinedMotorWidget::showMotor()
{
	const bool power = m_modes->checkedId() == Power;
	const int port = m_ports->checkedId();
	const int limit = power ? powerLimit : velocityLimit;
	{
		const QSignalBlocker blocker(ui->slider);
		ui->slider->setRange(-limit, limit);
		ui->slider->setValue(power ? m_power[port] : m_velocity[port]);
	}
	ui->unit->setText(power ? tr("% power") : tr("ticks per second"));
	ui->minimum->setText(signedNumber(-limit));
	ui->maximum->setText(signedNumber(limit));
	ui->bigDown->setText(power ? tr("Backward") : signedNumber(-500));
	ui->down->setText(signedNumber(power ? -10 : -100));
	ui->up->setText(signedNumber(power ? 10 : 100));
	ui->bigUp->setText(power ? tr("Forward") : signedNumber(500));
	update();
	showState();
}

void CombinedMotorWidget::showState()
{
	const int value = ui->slider->value();
	ui->value->setText(signedNumber(value));
	ui->bigDown->setEnabled(value > ui->slider->minimum());
	ui->down->setEnabled(value > ui->slider->minimum());
	ui->up->setEnabled(value < ui->slider->maximum());
	ui->bigUp->setEnabled(value < ui->slider->maximum());
	for (int i = 0; i < 4; ++i) {
		const QString state = m_power[i] ? signedNumber(m_power[i]) + "%"
			: m_velocity[i] ? signedNumber(m_velocity[i]) : tr("off");
		UiStandards::setSegmentDetail(m_ports->button(i), state, m_power[i] || m_velocity[i]);
	}
}
