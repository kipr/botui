#ifndef _CHANNELCONFIGWIDGETFACTORY_H_
#define _CHANNELCONFIGWIDGETFACTORY_H_

#include <QString>
#include <QModelIndex>

class ChannelConfigWidget;
class Device;

class ChannelConfigWidgetFactory
{
public:
	~ChannelConfigWidgetFactory();
	
	static bool hasConfig(const QString &type);
	static ChannelConfigWidget *create(Device *device, const QModelIndex &index, const QString &type);
	
private:
	ChannelConfigWidgetFactory();
};

#endif
