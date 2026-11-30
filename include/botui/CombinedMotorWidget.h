#ifndef _COMBINEDMOTORWIDGET_H_
#define _COMBINEDMOTORWIDGET_H_

#include "StandardWidget.h"

namespace Ui
{
	class CombinedMotorWidget;
}

class QButtonGroup;

class CombinedMotorWidget : public StandardWidget
{
Q_OBJECT
public:
	CombinedMotorWidget(Device *device, QWidget *parent = 0);
	~CombinedMotorWidget();
	
private slots:
	void portChanged(int port, bool checked);
	void modeChanged(int mode, bool checked);
	void valueChanged(int value);
	
	void stop();
	void step(int direction, bool big);

	void update();
	
	void clearPosition();

private:
	enum Mode
	{
		Power,
		Velocity
	};

	void showMotor();
	void showState();

	Ui::CombinedMotorWidget *ui;
	QButtonGroup *m_ports;
	QButtonGroup *m_modes;
	// What each port was last set to, so a port shows its own setting when
	// it's selected again. At most one of the two is nonzero.
	int m_power[4];
	int m_velocity[4];
};

#endif
