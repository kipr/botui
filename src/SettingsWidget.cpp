#include "SettingsWidget.h"
#include "ui_SettingsWidget.h"
#include "MenuBar.h"
#include "RootController.h"
#include "Device.h"
#include "Calibrate.h"
#include "Options.h"

#include "ChannelConfigurationsWidget.h"
#include "LanguageWidget.h"
#include "AdvancedSettingsWidget.h"
#include "WombatUpdateWidget.h"
#include "CameraSettingsWidget.h"
#include "BackupWidget.h"
#include "UiStandards.h"

#include <QDebug>

SettingsWidget::SettingsWidget(Device *device, QWidget *parent)
	: StandardWidget(device, parent),
	  ui(new Ui::SettingsWidget)
{
	ui->setupUi(this);
        performStandardSetup(tr("Settings"));
	UiStandards::setUpTile(ui->cameraView, UiStandards::ColumnTile, "eye", tr("Camera view"));
	UiStandards::setUpTile(ui->channels, UiStandards::ColumnTile, "palette", tr("Camera channels"));
	UiStandards::setUpTile(ui->calibrate, UiStandards::ColumnTile, "crosshairs", tr("Calibrate touch"));
	UiStandards::setUpTile(ui->language, UiStandards::ColumnTile, "language", tr("Language"));
	UiStandards::setUpTile(ui->update, UiStandards::ColumnTile, "download", tr("Update"));
	UiStandards::setUpTile(ui->backup, UiStandards::ColumnTile, "save", tr("Backup"));
	UiStandards::setUpTile(ui->advanced, UiStandards::ColumnTile, "tools", tr("Advanced"));

	connect(ui->channels, SIGNAL(clicked()), SLOT(channels()));
	connect(ui->calibrate, SIGNAL(clicked()), SLOT(calibrate()));
	connect(ui->language, SIGNAL(clicked()), SLOT(language()));
        connect(ui->update, SIGNAL(clicked()), SLOT(update()));
        connect(ui->cameraView, SIGNAL(clicked()), SLOT(cameraView()));
        connect(ui->backup, SIGNAL(clicked()), SLOT(backup()));
        connect(ui->advanced, SIGNAL(clicked()), SLOT(advanced()));
	
}

SettingsWidget::~SettingsWidget()
{
	delete ui;
}

void SettingsWidget::advanced()
{
        RootController::ref().presentWidget(new AdvancedSettingsWidget(device()));
}

void SettingsWidget::channels()
{
	RootController::ref().presentWidget(new ChannelConfigurationsWidget(device()));
}

void SettingsWidget::calibrate()
{
	Calibrate::calibrate();
}

void SettingsWidget::language()
{
  RootController::ref().presentWidget(new LanguageWidget(device()));
}

void SettingsWidget::update()
{
  WombatUpdateWidget *const updateWidget = new WombatUpdateWidget(device());
  RootController::ref().presentWidget(updateWidget);
  updateWidget->refresh();
}

void SettingsWidget::cameraView()
{
  RootController::ref().presentWidget(new CameraSettingsWidget(device()));
}
void SettingsWidget::backup()
{
  RootController::ref().presentWidget(new BackupWidget(device()));
}
