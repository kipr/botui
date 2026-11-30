#ifndef _NETWORKSETTINGSWIDGET_H_
#define _NETWORKSETTINGSWIDGET_H_

#include "Options.h"

#ifdef NETWORK_ENABLED

#include "StandardWidget.h"
#include "NetworkManager.h"

#include <QProcess>

class QButtonGroup;
class QTimer;

namespace Ui
{
	class NetworkSettingsWidget;
}

class NetworkSettingsWidget : public StandardWidget
{
	Q_OBJECT
public:
	NetworkSettingsWidget(Device *device, QWidget *parent = 0);
	~NetworkSettingsWidget();
	QString getRaspberryPiType();
	void getWombatName();
	void editWifiConnectionMode(int newMode);
	void eventModeEnabledState();
	void eventModeDisabledState();
	QString getConnectionConfig();
	void setMode(int mode);
	void chooseMode(int mode, int previous);

public slots:
	void connect();
	void manage();
	void updateInformation();
	
private slots:
	void stateChanged(const NetworkManager::State &newState, const NetworkManager::State &oldState);
	void indexChanged(int index);
	void toggleChanged();
	void rebootBox();
	 void onStateChanged(const QString &oldBand, const QString &newBand, int oldChannel, int newChannel);
private:
	Ui::NetworkSettingsWidget *ui;
	QButtonGroup *m_modes;
	QButtonGroup *m_bands;
	QTimer *enableCoolOffTimer;
	QProcess proc;
};

#endif

#endif
