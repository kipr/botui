#include "ChannelConfigurationsModel.h"
#include "ListDelegate.h"

#include <QDir>
#include <QFileIconProvider>

#include <kipr/camera/camera.hpp>

// botui's lists show a configuration's name without the icon QFileSystemModel
// would give its file. Without an icon for the file, it asks for one for its
// type, so neither has one.
class FileIconProvider : public QFileIconProvider
{
public:
	virtual QIcon icon(const QFileInfo &) const
	{
		return QIcon();
	}

	virtual QIcon icon(IconType) const
	{
		return QIcon();
	}
};

ChannelConfigurationsModel::ChannelConfigurationsModel(QObject *parent)
	: QFileSystemModel(parent),
	m_iconProvider(new FileIconProvider),
	m_defaultPath(QString::fromStdString(kipr::camera::ConfigPath::defaultConfigPath()))
{
	setIconProvider(m_iconProvider);
	const QString configPath = QString::fromStdString(kipr::camera::ConfigPath::path());
	QDir().mkpath(configPath);
	setNameFilters(QStringList() << ("*." + QString::fromStdString(kipr::camera::ConfigPath::extension())));
	setNameFilterDisables(false);
	setRootPath(configPath);
}

ChannelConfigurationsModel::~ChannelConfigurationsModel()
{
	delete m_iconProvider;
}

QModelIndex ChannelConfigurationsModel::defaultConfiguration() const
{
	return index(QString::fromStdString(kipr::camera::ConfigPath::defaultConfigPath()));
}

// libkipr reads the default from a file, so it's read once when the model is
// made rather than for every row drawn. Making another configuration the
// default replaces the screen, and with it this model.
QVariant ChannelConfigurationsModel::data(const QModelIndex &index, int role) const
{
	if(role == ListDelegate::DetailRole)
		return filePath(index) == m_defaultPath ? tr("Default") : QVariant();
	return QFileSystemModel::data(index, role);
}
