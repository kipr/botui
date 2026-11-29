#include "ProgramSelectionWidget.h"
#include "ui_ProgramSelectionWidget.h"
#include "MenuBar.h"
#include "RootController.h"
#include "Device.h"
#include "ProgramWidget.h"
#include "Program.h"
#include "ProgramsWidget.h"
#include "UiStandards.h"
#include <QDebug>

ProgramSelectionWidget::ProgramSelectionWidget(Device *device, QWidget *parent)
	: QWidget(parent),
	ui(new Ui::ProgramSelectionWidget),
	m_device(device),
	m_menuBar(new MenuBar(device, this))
{
	ui->setupUi(this);
	m_menuBar->addHomeAndBackButtons();
	m_menuBar->setTitle(tr("Programs"));
	layout()->setMenuBar(m_menuBar);

	UiStandards::setUpTile(ui->runningProgram, UiStandards::ColumnTile, "play",
		Program::instance()->name(), tr("Show its output and buttons."));
	UiStandards::setUpTile(ui->otherPrograms, UiStandards::ColumnTile, "file-code",
		tr("Other programs"), tr("Pick a different program to run."));
	
	connect(ui->runningProgram, SIGNAL(clicked()), SLOT(runningProgram()));
	connect(ui->otherPrograms, SIGNAL(clicked()), SLOT(otherPrograms()));
}

ProgramSelectionWidget::~ProgramSelectionWidget()
{
	delete ui;
	delete m_menuBar;
}

void ProgramSelectionWidget::runningProgram()
{
	RootController::ref().replaceWidget(new ProgramWidget(Program::instance(), m_device));
}

void ProgramSelectionWidget::otherPrograms()
{
	RootController::ref().replaceWidget(new ProgramsWidget(m_device));
}
