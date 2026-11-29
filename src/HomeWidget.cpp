#include "HomeWidget.h"

#include <QApplication>
#include <QLabel>
#include <QProcess>
#include <QTimer>
#include <QPushButton>

#include "ui_HomeWidget.h"
#include "MenuBar.h"
#include "RootController.h"
#include "SettingsWidget.h"
#include "AboutWidget.h"
#include "UnderConstructionWidget.h"
#include "MotorsSensorsWidget.h"
#include "ProgramsWidget.h"
#include "FileManagerWidget.h"
#include "Device.h"
#include "NetworkManager.h"
#include "ProgramSelectionWidget.h"
#include "Program.h"
#include "UiStandards.h"
#include "LockScreen.h"
#include "MessageDialog.h"

namespace
{
const QColor accent(0x1D, 0x4F, 0xCC);
const QColor amber(0xFF, 0xB0, 0x20);

// Shows what's happening while the command runs, since the screen would
// otherwise stay as it was until the Wombat goes dark. The delay lets the
// dialog draw before the command blocks the UI thread.
int executeBehindBusyDialog(const QString &text, const QString &program)
{
    MessageDialog busy(text);
    busy.setBusy();
    int ret = 0;
    QTimer::singleShot(2000, &busy, [&busy, &ret, program]()
                       {
        ret = QProcess::execute(program);
        busy.accept(); });
    RootController::ref().presentDialog(&busy);
    return ret;
}
}

HomeWidget::HomeWidget(Device *device, QWidget *parent)
    : StandardWidget(device, parent),
      ui(new Ui::HomeWidget)
{
    ui->setupUi(this);
    performStandardSetup(device->serial().isEmpty()
                             ? device->name()
                             : device->name() + "-" + device->serial());

    UiStandards::setUpTile(ui->programs, UiStandards::RowTile, "file-code", tr("Programs"));
    UiStandards::setUpTile(ui->motorsSensors, UiStandards::RowTile, "tachometer-alt", tr("Motors & Sensors"));
    UiStandards::setUpTile(ui->fileManager, UiStandards::RowTile, "folder-open", tr("Files"));
    UiStandards::setUpTile(ui->settings, UiStandards::RowTile, "cog", tr("Settings"));

    // Centered so each label stays just above its value instead of the two
    // spreading over the card's height. Designer can't align a nested layout.
    ui->wifiCardLayout->setAlignment(ui->wifiFirst, Qt::AlignVCenter);
    ui->wifiFirst->setAlignment(ui->wifiItem1, Qt::AlignVCenter);
    ui->wifiCardLayout->setAlignment(ui->wifiItem2, Qt::AlignVCenter);
    ui->wifiCardLayout->setAlignment(ui->wifiItem3, Qt::AlignVCenter);

    connect(ui->programs, SIGNAL(clicked()), SLOT(programs()));
    connect(ui->fileManager, SIGNAL(clicked()), SLOT(fileManager()));
    connect(ui->motorsSensors, SIGNAL(clicked()), SLOT(motorsSensors()));
    connect(ui->settings, SIGNAL(clicked()), SLOT(settings()));

    QAction *about = menuBar()->addIconAction("info-circle", tr("About"));
    QAction *power = menuBar()->addIconAction("power-off", tr("Power"));
    connect(about, SIGNAL(triggered()), SLOT(about()));
    connect(power, SIGNAL(triggered()), SLOT(power()));
}

HomeWidget::~HomeWidget()
{
    delete ui;
}

// NetworkManager starts after this widget is built, so the card is filled
// in when it's shown.
void HomeWidget::showEvent(QShowEvent *event)
{
    StandardWidget::showEvent(event);
    refreshWifiCard();
}

void HomeWidget::refreshWifiCard()
{
    NetworkManager &network = NetworkManager::ref();
    const bool eventMode = network.eventModeState();

    QStringList keys;
    QStringList values;
    if (eventMode) {
        keys << tr("Event Mode");
        values << tr("Wi-Fi is off");
    } else if (network.getBootUpNetworkMode() == 2 || !network.isOn()) {
        keys << tr("Wi-Fi");
        values << tr("Off");
    } else if (network.getBootUpNetworkMode() == 1) {
        const QString name = network.currentActiveConnectionName();
        keys << tr("Network") << tr("IP address");
        values << (name.isEmpty() ? tr("Not connected") : name) << network.ip4Address();
    } else {
        keys << tr("Wi-Fi") << tr("Password") << tr("IP address");
        values << network.currentActiveConnectionName()
               << network.activeConnectionPassword()
               << network.ip4Address();
    }

    ui->wifiIcon->setPixmap(eventMode ? UiStandards::icon("ban", amber, 28)
                                      : UiStandards::icon("wifi", accent, 28));
    QLabel *const keyLabels[] = {ui->wifiKey1, ui->wifiKey2, ui->wifiKey3};
    QLabel *const valueLabels[] = {ui->wifiValue1, ui->wifiValue2, ui->wifiValue3};
    for (int i = 0; i < 3; ++i) {
        const bool shown = i < keys.size() && !values[i].isEmpty();
        keyLabels[i]->setVisible(shown);
        valueLabels[i]->setVisible(shown);
        if (shown) {
            keyLabels[i]->setText(keys[i]);
            valueLabels[i]->setText(values[i]);
        }
    }
    UiStandards::setStyleProperty(ui->wifiCard, "eventMode", eventMode);
}

void HomeWidget::programs()
{
    RootController::ref().presentWidget(Program::instance()->isRunning()
                                            ? (QWidget *)new ProgramSelectionWidget(device())
                                            : (QWidget *)new ProgramsWidget(device()));
}

void HomeWidget::fileManager()
{
    RootController::ref().presentWidget(new FileManagerWidget(device()));
}

void HomeWidget::motorsSensors()
{
    RootController::ref().presentWidget(new MotorsSensorsWidget(device()));
}

void HomeWidget::settings()
{
    RootController::ref().presentWidget(new SettingsWidget(device()));
}

void HomeWidget::about()
{
    RootController::ref().presentWidget(new AboutWidget(device()));
}

void HomeWidget::power()
{
    MessageDialog dialog(tr("Power"));
    QPushButton *shutDownOption = dialog.addOption("power-off", tr("Shut Down"),
        tr("Then slide the power switch off or unplug the battery"), "danger");
    QPushButton *rebootOption = dialog.addOption("redo", tr("Reboot"),
        tr("Starts rebooting within 10 seconds"));
    dialog.addButton(UiStandards::cancelString(), QDialog::Rejected);
    RootController::ref().presentDialog(&dialog);

    if (dialog.clickedButton() == shutDownOption)
        shutDown();
    else if (dialog.clickedButton() == rebootOption)
        reboot();
}

void HomeWidget::shutDown()
{
#ifdef WOMBAT
    if (executeBehindBusyDialog(tr("Shutting down…"), "poweroff") < 0)
        MessageDialog::inform(tr("Shut down failed"), tr("The Wombat couldn't start shutting down."));
#else
    MessageDialog::inform(tr("Not available"), tr("Shut down isn't available on this controller."));
#endif
}

void HomeWidget::reboot()
{
#ifdef WOMBAT
    executeBehindBusyDialog(tr("Rebooting…"), "reboot");
#else
    MessageDialog::inform(tr("Not available"), tr("Reboot isn't available on this controller."));
#endif
}
void HomeWidget::lock()
{
    LockScreen::lock();
}
