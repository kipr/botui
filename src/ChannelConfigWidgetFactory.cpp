#include "ChannelConfigWidgetFactory.h"

#include "ChannelConfigWidget.h"
#include "HsvChannelConfigWidget.h"

#include <kipr/camera/camera.hpp>
ChannelConfigWidgetFactory::~ChannelConfigWidgetFactory()
{
}

bool ChannelConfigWidgetFactory::hasConfig(const QString &type)
{
	if(type == CAMERA_CHANNEL_TYPE_HSV_KEY) return true;
	
	return false;
}

ChannelConfigWidget *ChannelConfigWidgetFactory::create(Device *device, const QModelIndex &index, const QString &type)
{
	if(type == CAMERA_CHANNEL_TYPE_HSV_KEY) return new HsvChannelConfigWidget(device, index);
	return 0;
}

ChannelConfigWidgetFactory::ChannelConfigWidgetFactory()
{
}
