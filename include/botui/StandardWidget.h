#ifndef _STANDARDWIDGET_H_
#define _STANDARDWIDGET_H_

#include <QWidget>

class Device;
class MenuBar;
class AboutWidget;

class StandardWidget : public QWidget
{
	Q_OBJECT
public:
	StandardWidget(Device *device, QWidget *parent = 0);
	~StandardWidget();
	void setupConnections(AboutWidget *aboutWidget);
	Device *device() const;

protected:
	void performStandardSetup(const QString &title);
	void disableMenuBar();
	void enableMenuBar();
	MenuBar *menuBar() const;

private:
	Device *m_device;
	MenuBar *m_menuBar;
};

#endif
