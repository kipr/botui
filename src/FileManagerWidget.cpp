#include "FileManagerWidget.h"

#include "ui_FileManagerWidget.h"

#include "MenuBar.h"
#include "RootController.h"
#include "FileUtils.h"
#include "MessageDialog.h"
#include "Clipboard.h"
#include "FileActions.h"
#include "Device.h"
#include "ListDelegate.h"
#include "UiStandards.h"
#include <QAbstractFileIconProvider>
#include <QFileSystemModel>
#include <QFile>
#include <QDebug>
#include <QProcess>
#include <iostream>
#include <fstream>


#ifdef WOMBAT
#define HOME_PATH "/home/kipr/Documents/KISS"
#endif

namespace
{
// Font Awesome icons in botui's colors instead of the system's file icons.
// QFileSystemModel can ask for icons from its file-gathering thread, so they
// are drawn once, on the UI thread, and only copied after that.
class FileIconProvider : public QAbstractFileIconProvider
{
public:
	FileIconProvider()
		: m_folder(UiStandards::icon("folder", QColor(0x1D4FCC), 24)),
		  m_file(UiStandards::icon("file", QColor(0x3B434E), 24))
	{
	}

	QIcon icon(const QFileInfo &info) const override
	{
		return info.isDir() ? m_folder : m_file;
	}

private:
	QIcon m_folder;
	QIcon m_file;
};
}

FileManagerWidget::FileManagerWidget(Device *device, QWidget *parent)
	: QWidget(parent),
	  ui(new Ui::FileManagerWidget),
	  m_device(device),
	  m_menuBar(new MenuBar(device, this)),
	  m_fs(new QFileSystemModel(this))
{
	ui->setupUi(this);
	m_menuBar->addHomeAndBackButtons();
	m_menuBar->setTitle(tr("Files"));
	layout()->setMenuBar(m_menuBar);
	ui->files->setItemDelegate(new ListDelegate(this));
	UiStandards::setButtonIcon(ui->open, "folder-open");
	UiStandards::setButtonIcon(ui->up, "arrow-up");
	UiStandards::setButtonIcon(ui->home, "home");
	UiStandards::setButtonIcon(ui->remove, "trash-alt");
	static FileIconProvider icons;
	m_fs->setIconProvider(&icons);

	home();

	connect(ui->open, SIGNAL(clicked()), SLOT(open()));
	// A tap selects a folder, for Delete, so a double tap opens it.
	connect(ui->files, &QAbstractItemView::doubleClicked, this, &FileManagerWidget::open);
	connect(ui->up, SIGNAL(clicked()), SLOT(up()));
	connect(ui->remove, SIGNAL(clicked()), SLOT(remove()));
	connect(ui->home, SIGNAL(clicked()), SLOT(home()));

	connect(ui->files->selectionModel(),
			SIGNAL(selectionChanged(QItemSelection, QItemSelection)),
			SLOT(selectionChanged(QItemSelection)));
}

FileManagerWidget::~FileManagerWidget()
{
	delete ui;
}

void FileManagerWidget::up()
{
	const QModelIndex newIndex = m_fs->parent(ui->files->rootIndex());
	if (!m_fs->filePath(newIndex).startsWith(HOME_PATH))
		return;
	showFolder(newIndex);
}

void FileManagerWidget::open()
{
	QModelIndexList indexes = ui->files->selectionModel()->selection().indexes();
	if (indexes.size() != 1)
		return;

	// Open in File Manager if directory
	if (m_fs->isDir(indexes[0]))
	{
		showFolder(indexes[0]);
		return;
	}

	// Use FileActions registery to execute file
	const QString ext = QFileInfo(m_fs->filePath(indexes[0])).absoluteFilePath();
	FileAction *action = FileActions::ref().action(ext);
	if (!action)
	{
		qWarning() << "No FileAction found for" << ext;
		return;
	}
	action->act(m_fs->filePath(indexes[0]), m_device);
}

void FileManagerWidget::copy()
{
	QModelIndexList indexes = ui->files->selectionModel()->selection().indexes();
	if (indexes.size() != 1)
		return;
	Clipboard::ref().setContents(m_fs->filePath(indexes[0]),
								 m_fs->isDir(indexes[0]) ? Clipboard::Folder : Clipboard::File);
}

void FileManagerWidget::paste()
{
	MessageDialog::inform(tr("Not available yet"), tr("Pasting isn't available yet."));
	return;

	const QString from = Clipboard::ref().contents().toString();
	const QString to = m_fs->filePath(ui->files->rootIndex());
	const Clipboard::Type &type = Clipboard::ref().type();
	if (type == Clipboard::File || type == Clipboard::Folder)
	{
		if (QFileInfo(to).dir().exists(QFileInfo(from).fileName()))
		{
			if (!MessageDialog::confirm(tr("Replace %1?").arg(QFileInfo(from).fileName()),
										tr("The directory %1 already exists. Pasting %2 will overwrite %1.")
											.arg(QFileInfo(from).fileName())
											.arg(from),
										tr("Replace"), QStringLiteral("danger")))
				return;
			FileUtils::rm(QFileInfo(to).dir().filePath(QFileInfo(from).fileName()));
		}
		qDebug() << "Copy success?" << FileUtils::copy(from, to);
		return;
	}
	qWarning() << "FileManager doesn't know how to paste this type.";
}

void FileManagerWidget::remove()
{

	QModelIndexList indexes = ui->files->selectionModel()->selection().indexes();
	if (indexes.size() != 1)
		return;
	const QString to = m_fs->filePath(indexes[0]);

	const QFileInfo target(to);
	if (!MessageDialog::confirm(tr("Delete %1?").arg(target.fileName()),
								target.isDir() ? tr("Everything inside the folder is deleted too. This can't be undone.")
											   : tr("This can't be undone."),
								tr("Delete"), QStringLiteral("danger")))
		return;
	else
	{
		qDebug() << "Remove success?" << FileUtils::rm(to);
	}
	QStringList pathArguments;
	pathArguments << "/home/kipr/Documents/KISS/users.json";

	QProcess *myProcess = new QProcess(this);
	myProcess->start("cat", pathArguments);
	myProcess->waitForFinished();


	QByteArray output = myProcess->readAllStandardOutput();
	QByteArray output2 = output.sliced(1, output.size() - 2); //Just the users without begin/end {}
	QList<QByteArray> list = output2.split(',');
	QByteArray ba(QFileInfo(to).fileName().toLatin1());
	QByteArrayView y(ba);
	QString filename = "/home/kipr/Documents/KISS/users.json";

	QFile file(filename);
	file.open(QFile::ReadWrite | QFile::Text);
	file.resize(0); //empties the file 
	QTextStream stream(&file);
	stream << "{";
	for (int i = 0; i < list.length(); i++)
	{
	
		if ((list[i].indexOf(y) == -1))
		{

			stream << list[i];
			if (i < list.length() - 1)
			{
				stream << ",";
			}
		}
	}
	stream << "}";
}

void FileManagerWidget::home()
{

	QDir homeDir = QDir::homePath();

	homeDir.setPath(HOME_PATH);

	ui->files->setModel(this->m_fs);
	qDebug() << "homeDir.path(): " << homeDir.path();
	m_fs->setRootPath(homeDir.path());
	m_fs->setFilter(QDir::Dirs | QDir::Drives | QDir::NoDotAndDotDot | QDir::AllDirs);
	showFolder(m_fs->index(homeDir.path()));
}

void FileManagerWidget::selectionChanged(const QItemSelection &selected)
{
	Q_UNUSED(selected);
	updateOptions();
}

void FileManagerWidget::showFolder(const QModelIndex &folder)
{
	ui->files->setRootIndex(folder);
	ui->files->selectionModel()->clear();
	updateOptions();
}

void FileManagerWidget::updateOptions()
{
	const QModelIndexList indexes = ui->files->selectionModel()->selectedIndexes();
	const bool selected = indexes.size() == 1;
	ui->open->setEnabled(selected && (m_fs->isDir(indexes[0])
		|| FileActions::ref().action(QFileInfo(m_fs->filePath(indexes[0])).absoluteFilePath())));
	ui->remove->setEnabled(selected);

	const QString folder = m_fs->filePath(ui->files->rootIndex());
	ui->up->setEnabled(folder != HOME_PATH);
	// From KISS, the folder of users and projects that the KIPR IDE shows.
	QStringList path = {QStringLiteral("KISS")};
	const QString relative = QDir(HOME_PATH).relativeFilePath(folder);
	if (relative != ".")
		path += relative.split('/');
	ui->path->setText(path.join(QStringLiteral(" \u203A ")));
}
