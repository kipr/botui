#ifndef _SERVOSWIDGET_H_
#define _SERVOSWIDGET_H_

#include "StandardWidget.h"

namespace Ui
{
	class ServosWidget;
}

class InputProviderWidget;
class QButtonGroup;

class ServosWidget : public StandardWidget
{
Q_OBJECT
public:
	ServosWidget(Device *device, QWidget *parent = 0);
	~ServosWidget();
	
private slots:
	void positionChanged(int value);
	void activeChanged(int port, bool checked);
	
	void enabledToggled(bool enabled);
	void step(int delta);
	
	void manualEntry(const QString &text);
private:
	void showEnabled();

	Ui::ServosWidget *ui;
	InputProviderWidget *m_provider;
	QButtonGroup *m_ports;
};


#endif
