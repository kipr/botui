#include "Options.h"
#include <QCoreApplication>
#ifdef NETWORK_ENABLED
#include "org_freedesktop_NetworkManager_Connection_Active.h"
#include "NetworkSettingsWidget.h"
#include "NetworkStatusWidget.h"
#include "ui_NetworkSettingsWidget.h"
#include "MenuBar.h"
#include "RootController.h"
#include "Device.h"
#include "ConnectWidget.h"
#include "ManageNetworksWidget.h"

#include "NetworkManager.h"
#include "SystemUtils.h"
#include "MessageDialog.h"
#include <QTimer>
#include <QDebug>
#include <QProcess>
#include <unistd.h>

#define NM_STATE_CONNECTED_GLOBAL 70;
QString RASPBERRYPI_TYPE_SETTINGS;
QString WOMBAT_NAME;
QString INITIAL_CONNECTION_CONFIG;

NetworkSettingsWidget::NetworkSettingsWidget(Device *device, QWidget *parent)
		: StandardWidget(device, parent), ui(new Ui::NetworkSettingsWidget), enableCoolOffTimer(new QTimer(this))
{
	ui->setupUi(this);
	performStandardSetup(tr("Network Settings"));

	bool initializeEventState = NetworkManager::ref().eventModeState();

	if (initializeEventState) // Event Mode Enabled
	{
		eventModeEnabledState();
	}
	else // Event Mode Disabled
	{
		eventModeDisabledState();
	}

	qDebug() << "After initializeEventState";

	enableCoolOffTimer = new QTimer(this);
	enableCoolOffTimer->setSingleShot(true);

	QObject::connect(ui->ConnectButton, SIGNAL(clicked()), SLOT(connect()));
	QObject::connect(ui->ManageButton, SIGNAL(clicked()), SLOT(manage()));
	QObject::connect(ui->toggleSwitch, SIGNAL(stateChanged(int)), this, SLOT(toggleChanged()));
	QObject::connect(&NetworkManager::ref(),
									 &NetworkManager::stateChangedBandBouncer,
									 this,
									 &NetworkSettingsWidget::onStateChanged);
	NetworkManager::ref().connect(ui->connectionModeSelect, SIGNAL(currentIndexChanged(int)), this, SLOT(indexChanged(int)));

	ui->ConnectButton->setVisible(true);
	ui->ManageButton->setVisible(true);

	// Get Network Mode

	QTimer *updateTimer = new QTimer(this);
	QObject::connect(updateTimer, SIGNAL(timeout()), SLOT(updateInformation()));
	updateTimer->start(10000);

	updateInformation();
}

void NetworkSettingsWidget::eventModeEnabledState()
{
	// Basically, turn off all interactive widgets
	ui->connectionModeSelect->clear();
	ui->connectionModeSelect->addItems({"Event Mode"});
	ui->connectionModeSelect->setEnabled(true);
	ui->connectionModeSelect->setCurrentIndex(0);
	ui->toggleSwitch->setEnabled(false);

	ui->ConnectButton->setEnabled(false);
	ui->ManageButton->setEnabled(false);
	ui->state->setText("");
	ui->ssid->setText("");
	ui->password->setText("");
	ui->security->setText("");
}

void NetworkSettingsWidget::eventModeDisabledState()
{
	// Initialize as normal
	getWombatName(); // Get Wombat name

	INITIAL_CONNECTION_CONFIG = getConnectionConfig(); // Get initial connection config
	RASPBERRYPI_TYPE_SETTINGS = getRaspberryPiType();

	if (RASPBERRYPI_TYPE_SETTINGS == "3B+") // if RaspberryPi is 3B+
	{
		ui->TwoFourGHZLabel->setEnabled(true); // Enable 2.4GHz label
		ui->FiveGHZLabel->setEnabled(true);	 // Enable 5GHz label
		if (INITIAL_CONNECTION_CONFIG.contains("band=a")) // If currently on 5GHz band
		{
			ui->toggleSwitch->setChecked(true); // 5GHz toggle side
			ui->toggleSwitch->setEnabled(true); // If 3B+, can switch between 2.4GHz and 5GHz
		}
		else if (INITIAL_CONNECTION_CONFIG.contains("band=bg"))
		{
			ui->toggleSwitch->setChecked(false); // 2.4GHz toggle side
			ui->toggleSwitch->setEnabled(true);	 // If 3B+, can switch between 2.4GHz and 5GHz
		}
	}

	else if (RASPBERRYPI_TYPE_SETTINGS == "3B")
	{
		ui->toggleSwitch->setChecked(false); // 2.4GHz toggle side
		ui->toggleSwitch->setEnabled(false); // If 3B, can only use 2.4GHz
		ui->TwoFourGHZLabel->setEnabled(false); //Grey out 2.4GHz label
		ui->FiveGHZLabel->setEnabled(false); //Grey out 5GHz label
	}

	ui->connectionModeSelect->clear();
	ui->connectionModeSelect->addItems({"AP Mode", "Client Mode", "Wifi Off"});
	ui->connectionModeSelect->setCurrentIndex(0);
	ui->connectionModeSelect->setEnabled(true);
}

QString NetworkSettingsWidget::getRaspberryPiType()
{
	QStringList arguments;
	arguments << "-c" << "cat /proc/cpuinfo | grep Revision | awk '{print $3}'";

	QProcess *myProcess = new QProcess(this);
	myProcess->start("/bin/sh", arguments); // Use /bin/sh or /bin/bash to interpret the command
	myProcess->waitForFinished();
	QByteArray output = myProcess->readAllStandardOutput();

	qDebug() << "Revision code output: " << output;
	if (output.trimmed() == "a020d3" || output.trimmed() == "a020d4")
	{
		RASPBERRYPI_TYPE_SETTINGS = "3B+";
	}
	else if (output.trimmed() == "a02082" || output.trimmed() == "a22082" || output.trimmed() == "a32082" || output.trimmed() == "a52082" || output.trimmed() == "a22083")
	{
		RASPBERRYPI_TYPE_SETTINGS = "3B";
	}
	else
	{
		RASPBERRYPI_TYPE_SETTINGS = "Unknown";
	}

	qDebug() << "RASPBERRYPI_TYPE_SETTINGS: " << RASPBERRYPI_TYPE_SETTINGS;
	return RASPBERRYPI_TYPE_SETTINGS;
}

void NetworkSettingsWidget::getWombatName()
{
	QStringList arguments;
	arguments << "-c" << "nmcli -t -f NAME connection show --active | awk '/-wombat/'";

	QProcess *myProcess = new QProcess(this);
	myProcess->start("/bin/sh", arguments); // Use /bin/sh or /bin/bash to interpret the command
	myProcess->waitForFinished();
	QByteArray output = myProcess->readAllStandardOutput();

	qDebug() << "Wombat name output: " << output;

	WOMBAT_NAME = QString(output).trimmed();
}

QString NetworkSettingsWidget::getConnectionConfig()
{
	QString command = QString("cat /etc/NetworkManager/system-connections/%1.nmconnection").arg(WOMBAT_NAME);

	QProcess *myProcess = new QProcess(this);
	myProcess->start("sudo", QStringList() << "/bin/sh" << "-c" << command);
	myProcess->waitForFinished();
	QByteArray output = myProcess->readAllStandardOutput();

	qDebug() << "Connection config output: " << output;

	return QString(output).trimmed();
}

void NetworkSettingsWidget::toggleChanged()
{

	// StandardWidget::disableMenuBar();
	ui->toggleSwitch->setEnabled(false);
	QString currentConfig = NetworkManager::ref().getAPConnectionConfig();
	QString newBand;
	int newChannel;
	qDebug() << "toggle changed";
	qDebug() << "Current Config after toggle click: " << currentConfig;

	// Puts the toggle back, blocked so it doesn't call toggleChanged() again.
	// setChecked() during the click wouldn't update the state QCheckBox last
	// reported, so the next tap wouldn't emit stateChanged().
	const auto setToggle = [this](Qt::CheckState state)
	{
		const QSignalBlocker blocker(ui->toggleSwitch);
		ui->toggleSwitch->setCheckState(state);
	};

	if (currentConfig.contains("band=a")) // Currently set to 5GHz band
	{
		if (!MessageDialog::confirm(tr("Switch Wi-Fi to 2.4 GHz?"),
															tr("Changes this Wombat's Wi-Fi band from 5 GHz to 2.4 GHz."),
															tr("Switch")))
		{

			StandardWidget::enableMenuBar();
			setToggle(Qt::Checked); // Keep on 5GHz toggle side
			ui->toggleSwitch->setEnabled(true);

			return;
		}

		newBand = "bg"; // 2.4GHz band
		newChannel = 1;
	}
	else if (currentConfig.contains("band=bg"))
	{
		if (!MessageDialog::confirm(tr("Switch Wi-Fi to 5 GHz?"),
															tr("Changes this Wombat's Wi-Fi band from 2.4 GHz to 5 GHz."),
															tr("Switch")))
		{

			StandardWidget::enableMenuBar();
			setToggle(Qt::Unchecked); // Keep on 2.4GHz toggle side
			ui->toggleSwitch->setEnabled(true);

			return;
		}
		newBand = "a"; // 5GHz band
		newChannel = 36;
	}
	else // No AP connection to change, e.g. one was never created
	{
		qWarning() << "No Wifi band in the AP config; not changing it.";
		setToggle(ui->toggleSwitch->isChecked() ? Qt::Unchecked : Qt::Checked);
		ui->toggleSwitch->setEnabled(true);
		return;
	}

	NetworkManager::ref().changeWifiBands(newBand, newChannel);
	rebootBox();
	currentConfig = NetworkManager::ref().getAPConnectionConfig();
	qDebug() << "Updated Config after toggling change: " << currentConfig;
}
void NetworkSettingsWidget::onStateChanged(const QString &oldBand, const QString &newBand, int oldChannel, int newChannel)
{

	// If old Wifi band and channel are not the updated band and channel
	if ((oldBand != newBand) || (oldChannel != newChannel))
	{

		ui->toggleSwitch->setEnabled(true); // Re-enable the toggle switch
		StandardWidget::enableMenuBar();

		qDebug() << "Wifi band change completed.";
	}
	else
	{
		qDebug() << "Wifi band change failed.";
	}
}
void NetworkSettingsWidget::rebootBox()
{
	MessageDialog busy(tr("Switching Wi-Fi bands…"));
	busy.setBusy();
	QObject::connect(&NetworkManager::ref(), &NetworkManager::stateChangedBandBouncer, &busy, &QDialog::accept);
	RootController::ref().presentDialog(&busy);
}
void NetworkSettingsWidget::editWifiConnectionMode(int newMode)
{
    QProcess process;
    QString command = QString("sudo sed -i 's/^MODE.*/MODE %1/' /home/kipr/wombat-os/configFiles/wifiConnectionMode.txt").arg(newMode);

    // Start the process
    process.start("bash", QStringList() << "-c" << command);
    process.waitForFinished();

    // Debug: Capture outputs
    qDebug() << "Standard Output:" << process.readAllStandardOutput();
    qDebug() << "Error Output:" << process.readAllStandardError();

    // Check for success
    if (process.exitCode() == 0 && process.exitStatus() == QProcess::NormalExit)
    {
        qDebug() << "Successfully set MODE to:" << newMode;
    }
    else
    {
        qDebug() << "Failed to set MODE. Exit code:" << process.exitCode()
                 << "Exit status:" << process.exitStatus();
    }
}


void NetworkSettingsWidget::indexChanged(int index)
{
	NetworkManager::ref().turnOn();
	editWifiConnectionMode(index);

	if (index == 0) // AP mode
	{

		NetworkManager::ref().enableAP();
		ui->ConnectButton->setEnabled(false);
	}
	else if (index == 1) // Wifi on (client mode)
	{

		if (NetworkManager::ref().currentActiveConnectionName() == NetworkManager::ref().getAPName())
		{
			NetworkManager::ref().disableAP();
		}

		ui->ConnectButton->setEnabled(true);
		ui->state->setText("ON");
	}
	else if (index == 2) // Wifi off
	{
		NetworkManager::ref().turnOff();
		ui->ConnectButton->setEnabled(false);
	}
}

NetworkSettingsWidget::~NetworkSettingsWidget()
{
	delete ui;
	delete enableCoolOffTimer;
}

void NetworkSettingsWidget::connect() // Connects to network
{
	RootController::ref().presentWidget(new ConnectWidget(device()));
}

void NetworkSettingsWidget::manage() // Forget or add network to history
{
	RootController::ref().presentWidget(new ManageNetworksWidget(device()));
}

void NetworkSettingsWidget::updateInformation()
{
	const bool on = NetworkManager::ref().isOn(); //
	ui->ssid->setText(NetworkManager::ref().currentActiveConnectionName());
	ui->ip->setText(NetworkManager::ref().ip4Address());

	const QString id = device()->id();
	const QString serial = device()->serial();

	if (!on) // wifi is off
	{
		ui->connectionModeSelect->setCurrentText("Wifi Off");
		ui->state->setText("OFF");
		ui->ssid->setText(" ");
		ui->ip->setText(" ");
		ui->password->setText(" ");
	}
	else if (NetworkManager::ref().isActiveConnectionOn() == true) // if there's an active connection
	{

		if (NetworkManager::ref().currentActiveConnectionName() != NetworkManager::ref().getAPName()) // if current mode isn't AP
		{
			ui->connectionModeSelect->setCurrentIndex(1);
			ui->state->setText(on ? tr("ON") : tr("OFF"));
			ui->ssid->setText(NetworkManager::ref().currentActiveConnectionName());
			ui->ip->setText(NetworkManager::ref().ip4Address());
		}
		else // if current mode is AP
		{
			ui->connectionModeSelect->setCurrentIndex(0);
			ui->state->setText(on ? tr("ON") : tr("OFF"));
			ui->ssid->setText(NetworkManager::ref().currentActiveConnectionName());
			ui->ip->setText(NetworkManager::ref().ip4Address());
		}
		ui->password->setText(NetworkManager::ref().activeConnectionPassword());
	}

	Network active = NetworkManager::ref().active();

	ui->security->setText(active.securityString());
}

void NetworkSettingsWidget::stateChanged(const NetworkManager::State &newState, const NetworkManager::State &oldState)
{
	qDebug() << "State Changed to" << newState;
	QTimer::singleShot(300, this, SLOT(updateInformation()));
}

#endif
