#include "Options.h"

#ifdef NETWORK_ENABLED

#include "OtherNetworkWidget.h"
#include "ui_OtherNetworkWidget.h"
#include "MenuBar.h"
#include "RootController.h"
#include "Device.h"
#include "NetworkManager.h"
#include "KeyboardDialog.h"
#include "UiStandards.h"
#include <QButtonGroup>
#include <QDebug>

const static Network::Security securityChoices[] = {
	Network::None,
	Network::Wpa,
	Network::Wep,
	Network::DynamicWep
};

OtherNetworkWidget::OtherNetworkWidget(Device *device, QWidget *parent)
	: StandardWidget(device, parent),
	ui(new Ui::OtherNetworkWidget),
	m_ssid(new KeyboardDialog("Network Name", KeyboardDialog::Normal, this)),
	m_password(new KeyboardDialog("Password", KeyboardDialog::Normal, this))
{
	ui->setupUi(this);
	performStandardSetup(tr("Other network"));
	m_security = UiStandards::setUpSegments(ui->security, { tr("None"), tr("WPA"), tr("WEP"), tr("Dynamic WEP") });
	
	ui->ssid->setInputProvider(m_ssid);
	ui->password->setInputProvider(m_password);
	
	connect(ui->join, SIGNAL(clicked()), SLOT(join()));
	connect(m_security, &QButtonGroup::idToggled, this, [this](int id, bool checked) {
		if(checked) securityChanged(id);
	});
	
	securityChanged(0);
}

OtherNetworkWidget::~OtherNetworkWidget()
{
	delete ui;
	
	delete m_ssid;
	delete m_password;
}

void OtherNetworkWidget::fillNetworkInfo(const Network &network)
{
	ui->ssid->setText(network.ssid());
	
	// This does a reverse lookup of the security choice's index for
	// a given security protocol. Maybe a map in the future?
	int index = 0;
	for(quint16 i = 0; i < 4; ++i) {
		if(securityChoices[i] == network.security()) {
			index = i;
			break;
		}
	}
	m_security->button(index)->setChecked(true);
	ui->password->setText(network.password());
}

void OtherNetworkWidget::join()
{
	Network configs;
	configs.setSsid(ui->ssid->text());
	configs.setMode(Network::Infrastructure);
	configs.setSecurity(securityChoices[m_security->checkedId()]);
	configs.setPassword(ui->password->text());
	foreach(const Network &nw, NetworkManager::ref().accessPoints())
	{
		if(nw.ssid() == ui->ssid->text()){
			configs.setAPPath(nw.apPath());
		}
	}
	NetworkManager::ref().addNetwork(configs);
	RootController::ref().dismissWidget();
}

void OtherNetworkWidget::securityChanged(int index)
{
	ui->password->setEnabled(index); // None == 0
}

#endif
