#include "Options.h"

#ifdef NETWORK_ENABLED

#ifndef _OTHERNETWORKWIDGET_H_
#define _OTHERNETWORKWIDGET_H_

#include "StandardWidget.h"
#include "Network.h"

namespace Ui
{
	class OtherNetworkWidget;
}

class KeyboardDialog;
class QButtonGroup;

class OtherNetworkWidget : public StandardWidget
{
Q_OBJECT
public:
	OtherNetworkWidget(Device *device, QWidget *parent = 0);
	~OtherNetworkWidget();
	
	void fillNetworkInfo(const Network &network);
	
private slots:
	void join();
	void securityChanged(int index);
	
private:
	Ui::OtherNetworkWidget *ui;
	
	KeyboardDialog *m_ssid;
	KeyboardDialog *m_password;
	QButtonGroup *m_security;
};

#endif

#endif