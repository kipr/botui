#include "StandardWidget.h"
#include "AboutWidget.h"

#include "MenuBar.h"
#include "Device.h"
#include <QLayout>

StandardWidget::StandardWidget(Device *device, QWidget *parent)
		: QWidget(parent),
			m_device(device),
			m_menuBar(new MenuBar(device, this))
{
}

StandardWidget::~StandardWidget()
{
	delete m_menuBar;
}

void StandardWidget::disableMenuBar()
{
	m_menuBar->setEnabled(false);
}

void StandardWidget::enableMenuBar()
{
	m_menuBar->setEnabled(true);
}

void StandardWidget::setupConnections(AboutWidget *aboutWidget)
{
	connect(aboutWidget, &AboutWidget::eventModeEnabled, m_menuBar, &MenuBar::refreshStatus);
	connect(aboutWidget, &AboutWidget::eventModeDisabled, m_menuBar, &MenuBar::refreshStatus);
}

void StandardWidget::performStandardSetup(const QString &title)
{
	m_menuBar->addHomeAndBackButtons();
	m_menuBar->setTitle(title);
	if (layout())
		layout()->setMenuBar(m_menuBar);
}

Device *StandardWidget::device() const
{
	return m_device;
}

MenuBar *StandardWidget::menuBar() const
{
	return m_menuBar;
}
