#include "AdvancedSettingsWidget.h"
#include "ui_AdvancedSettingsWidget.h"
#include "SettingsProvider.h"
#include "MenuBar.h"
#include "RootController.h"
#include "Device.h"
#include "Calibrate.h"
#include "Options.h"

#include "NetworkSettingsWidget.h"
#include "FactoryWidget.h"
#include "GuiSettingsWidget.h"
#include "BatterySettingsWidget.h"
#include "UiStandards.h"

#include <QDebug>


AdvancedSettingsWidget::AdvancedSettingsWidget(Device *device, QWidget *parent)
	: StandardWidget(device, parent),
        ui(new Ui::AdvancedSettingsWidget)
{
	ui->setupUi(this);
        performStandardSetup(tr("Advanced"));
	UiStandards::setUpTile(ui->network, UiStandards::RowTile, "wifi", tr("Network"));
	UiStandards::setUpTile(ui->gui, UiStandards::RowTile, "desktop", tr("Display"));
	UiStandards::setUpTile(ui->battery, UiStandards::RowTile, "battery-half", tr("Battery"));
	UiStandards::setUpTile(ui->factory, UiStandards::RowTile, "microchip", tr("Factory tools"));

  #ifdef NETWORK_ENABLED
  ui->network->setEnabled(true);
  #else
  ui->network->setEnabled(true);
  #endif
  
	connect(ui->network, SIGNAL(clicked()), SLOT(network()));
        connect(ui->factory, SIGNAL(clicked()), SLOT(factory()));
	connect(ui->gui, SIGNAL(clicked()), SLOT(gui()));
        connect(ui->battery, SIGNAL(clicked()), SLOT(battery()));
	
}

AdvancedSettingsWidget::~AdvancedSettingsWidget()
{
	delete ui;
}

void AdvancedSettingsWidget::network()
{
#ifdef NETWORK_ENABLED
RootController::ref().presentWidget(new NetworkSettingsWidget(device()));

#endif
}

void AdvancedSettingsWidget::gui()
{
	RootController::ref().presentWidget(new GuiSettingsWidget(device()));
}

void AdvancedSettingsWidget::battery()
{
  RootController::ref().presentWidget(new BatterySettingsWidget(device()));
}

void AdvancedSettingsWidget::factory()
{
  RootController::ref().presentWidget(new FactoryWidget(device()));
}
