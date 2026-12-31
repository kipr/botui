#include "ArchivesModel.h"
#include "Config.h"
#include "Device.h"
#include "ListDelegate.h"
#include "SystemPrefix.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QFileInfo>
#include <QLocale>
#include <QStandardItem>
#include <QFileSystemWatcher>
#include <QDebug>

namespace
{
QString builtWhen(const QDateTime &time)
{
	const QDate today = QDate::currentDate();
	// The service has no locale set, and the C locale's short format has seconds.
	const QString clock = time.time().toString(QStringLiteral("HH:mm"));
	if (time.date() == today)
		return QCoreApplication::translate("ArchivesModel", "today at %1").arg(clock);
	if (time.date() == today.addDays(-1))
		return QCoreApplication::translate("ArchivesModel", "yesterday at %1").arg(clock);
	return QCoreApplication::translate("ArchivesModel", "%1 at %2")
		.arg(QLocale().toString(time.date(), "MMM d"), clock);
}
}

// name is "<user>/<project>/", the project's path under the KISS folder.
class ArchiveItem : public QStandardItem
{
public:
	ArchiveItem(const QString &name)
		: QStandardItem(name.section('/', 1, 1)),
		m_name(name),
		m_user(name.section('/', 0, 0)),
		m_built(builtWhen(QFileInfo(botui::pathToKISS + name + "bin/botball_user_program").lastModified()))
	{
		setData(QCoreApplication::translate("ArchivesModel", "%1 \u00B7 built %2").arg(m_user, m_built),
			ListDelegate::DetailRole);
	}
	
	const QString &name() const
	{
		return m_name;
	}

	const QString &user() const
	{
		return m_user;
	}

	const QString &built() const
	{
		return m_built;
	}
	
	template<typename T>
	static ArchiveItem *cast(T *t)
	{
		return dynamic_cast<ArchiveItem *>(t);
	}
private:
	QString m_name;
	QString m_user;
	QString m_built;
};

ArchivesModel::ArchivesModel(Device *device, QObject *parent)
	: QStandardItemModel(parent),
	m_device(device)
{
	
  QFileSystemWatcher *watcher = new QFileSystemWatcher(this);

  watcher->addPath(botui::pathToKISS);
	
  connect(watcher, SIGNAL(directoryChanged(QString)), SLOT(refresh()));
	refresh();
}

ArchivesModel::~ArchivesModel()
{
}

QString ArchivesModel::name(const QModelIndex &index) const
{
  ArchiveItem *const archiveItem = ArchiveItem::cast(itemFromIndex(index));
  return archiveItem ? archiveItem->name() : QString();
}

QString ArchivesModel::user(const QModelIndex &index) const
{
  ArchiveItem *const archiveItem = ArchiveItem::cast(itemFromIndex(index));
  return archiveItem ? archiveItem->user() : QString();
}

QString ArchivesModel::built(const QModelIndex &index) const
{
  ArchiveItem *const archiveItem = ArchiveItem::cast(itemFromIndex(index));
  return archiveItem ? archiveItem->built() : QString();
}

void ArchivesModel::archiveChanged(const QString &name)
{
  int i = 0;
  for(; i < rowCount(); ++i) {
    ArchiveItem *archiveItem = ArchiveItem::cast(item(i));
    if(!archiveItem) continue;
    if(archiveItem->name() == name) break;
  }
  if(i < rowCount()) insertRow(0, takeRow(i));
  else insertRow(0, new ArchiveItem(name));
}

void ArchivesModel::archiveRemoved(const QString &name)
{
  for(int i = 0; i < rowCount(); ++i) {
    ArchiveItem *archiveItem = ArchiveItem::cast(item(i));
    if(!archiveItem) continue;
    if(archiveItem->name() == name) qDeleteAll(takeRow(i));
  }
}

void ArchivesModel::refresh()
{
  clear();
  const QDir kissDir(botui::pathToKISS);

  foreach(const QString &userName, kissDir.entryList(QDir::NoDot | QDir::NoDotDot | QDir::Dirs))
  {
    const QDir userDir(botui::pathToKISS + userName);
    foreach(const QString &projectName, userDir.entryList(QDir::NoDot | QDir::NoDotDot | QDir::Dirs))
    {
      const QString userAndProject = userName + "/" + projectName+ "/";
      const QDir projDir(kissDir.absolutePath() +  "/" + userAndProject + "/");
      const QDir binDir(projDir.absolutePath() + "/bin/");
      if (binDir.exists("botball_user_program")) appendRow(new ArchiveItem(userAndProject));
    }
  }
}
