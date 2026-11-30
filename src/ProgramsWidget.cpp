#include "ProgramsWidget.h"
#include "ui_ProgramsWidget.h"
#include "MenuBar.h"
#include "MessageDialog.h"
#include "RootController.h"
#include "EditorWidget.h"
#include "Config.h"
#include "Device.h"
#include "SystemPrefix.h"
#include "CompileProvider.h"
#include "ArchivesModel.h"
#include "ProgramWidget.h"
#include "KeyboardDialog.h"
#include "Program.h"
#include "LogDialog.h"
#include "ConcurrentCompile.h"
#include "ProgramArgsWidget.h"
#include "ProgramArguments.h"
#include "CompileHelpers.h"
#include "ListDelegate.h"
#include "UiStandards.h"

#include <QThreadPool>
#include <QTimer>
#include <QDebug>

ProgramsWidget::ProgramsWidget(Device *device, QWidget *parent)
		: StandardWidget(device, parent),
			ui(new Ui::ProgramsWidget),
			m_model(new ArchivesModel(device, this))
{
	ui->setupUi(this);
	performStandardSetup(tr("Programs"));

	ui->programs->setItemDelegate(new ListDelegate(this));
	ui->programs->setModel(m_model);
	UiStandards::setButtonIcon(ui->run, "play", 22);
	UiStandards::setButtonIcon(ui->edit, "pen");
	connect(ui->run, SIGNAL(clicked()), SLOT(run()));
	connect(ui->edit, SIGNAL(clicked()), SLOT(edit()));
	connect(ui->add, SIGNAL(clicked()), SLOT(add()));
	connect(ui->compile, SIGNAL(clicked()), SLOT(compile()));
	connect(ui->remove, SIGNAL(clicked()), SLOT(remove()));
	connect(ui->args, SIGNAL(clicked()), SLOT(args()));

	// TODO: remove these once the buttons all work
	ui->edit->setVisible(true);
	ui->add->setVisible(false);
	ui->remove->setVisible(false);
	ui->args->setVisible(false);
	ui->compile->setVisible(false);

	connect(ui->programs->selectionModel(), SIGNAL(selectionChanged(QItemSelection, QItemSelection)),
					SLOT(update()));

	QTimer *timer = new QTimer(this);
	timer->start(2500);
	connect(timer, SIGNAL(timeout()), SLOT(update()));

	update();
}

ProgramsWidget::~ProgramsWidget()
{
	delete ui;
}

void ProgramsWidget::run()
{
	if (Program::instance()->isRunning())
		return;

	QModelIndexList currents = ui->programs->selectionModel()->selectedIndexes();
	if (currents.size() != 1)
		return;

	// ui->run->setEnabled(false);

	const QString name = m_model->name(currents[0]);

	// TODO: removed attempt to compile
	/*if(!QFileInfo(SystemPrefix::ref().rootManager()->binPath(name)).exists()) {
		qWarning() << "Could not find executable for" << name << ". Trying to compile.";
		LogDialog logger;
		const QString archivePath = SystemPrefix::ref().rootManager()->archivesPath(name);
		kiss::KarPtr archive = kiss::Kar::load(archivePath);
		ConcurrentCompile compiler(name, archive, device());
		compiler.setAutoDelete(false);
		compiler.setUserData(&logger);
		connect(&compiler, SIGNAL(compileStarted(QString, ConcurrentCompile *)),
			SLOT(compileStarted(QString, ConcurrentCompile *)),
			Qt::QueuedConnection);
		connect(&compiler, SIGNAL(compileFinished(Compiler::OutputList, ConcurrentCompile *)),
			SLOT(compileFinished(Compiler::OutputList, ConcurrentCompile *)),
			Qt::QueuedConnection);
		QThreadPool::globalInstance()->start(&compiler);
		RootController::ref().presentDialog(&logger);
		if(!Compiler::Output::isSuccess(compiler.output())) {
			ui->run->setEnabled(true);
			return;
		}
	}*/

	// Make sure binary exists for this project
	const QDir projDir(botui::pathToKISS + name);
	qDebug() << name;
	if (!projDir.exists("bin/botball_user_program"))
	{
		MessageDialog::inform(tr("Nothing to run"), tr("%1 hasn't been compiled. Compile it in the KIPR IDE first.").arg(name));
		return;
	}

	ui->run->setEnabled(false);

	// TODO: removed attempt to compile
	/*const QString archivePath = SystemPrefix::ref().rootManager()->archivesPath(name);
	ProgramWidget *programWidget = new ProgramWidget(Program::instance(), device());
	kiss::KarPtr archive = kiss::Kar::load(archivePath);
	bool success = true;
	if(!(success = Program::instance()->start(SystemPrefix::ref().rootManager()->bin(name).filePath(name),
			ProgramArguments::arguments(archive)))) {
		qWarning() << "Failed to start program" << name << ". Trying to compile.";
		LogDialog logger;
		ConcurrentCompile compiler(name, archive, device());
		compiler.setAutoDelete(false);
		compiler.setUserData(&logger);
		connect(&compiler, SIGNAL(compileStarted(QString, ConcurrentCompile *)),
			SLOT(compileStarted(QString, ConcurrentCompile *)),
			Qt::QueuedConnection);
		connect(&compiler, SIGNAL(compileFinished(Compiler::OutputList, ConcurrentCompile *)),
			SLOT(compileFinished(Compiler::OutputList, ConcurrentCompile *)),
			Qt::QueuedConnection);
		QThreadPool::globalInstance()->start(&compiler);
		RootController::ref().presentDialog(&logger);
		success = Compiler::Output::isSuccess(compiler.output());
		if(success) success = Program::instance()->start(SystemPrefix::ref().rootManager()->bin(name).filePath(name),
			ProgramArguments::arguments(archive));
	}*/
	const QString programPath = projDir.filePath("bin/botball_user_program");

	// Shell-safe single-quote escaping:  abc'd  ->  'abc'"'"'d'
	QString escaped = programPath;
	escaped.replace("'", "'\"'\"'");

	const QString cmd = QString("'%1'").arg(escaped);

	ProgramWidget *programWidget = new ProgramWidget(Program::instance(), device());
	// script gives the program a pseudo-terminal so its output isn't held in a
	// buffer. Without -e, script exits 0 whatever the program returns.
	const bool success = Program::instance()->start(
			"/usr/bin/script",
			QStringList({"-q", "-e", "-c", cmd, "/dev/null"}),
			projDir.dirName());
	if (success)
		RootController::ref().presentWidget(programWidget);
	else
		delete programWidget;

	ui->run->setEnabled(true);
}

void ProgramsWidget::edit()
{
	QModelIndexList currents = ui->programs->selectionModel()->selectedIndexes();
	if (currents.size() != 1)
		return;

	const QString name = m_model->name(currents[0]);
	qDebug() << "edit clicked for " << name;

	// const QString archivePath = SystemPrefix::ref().rootManager()->archivesPath(name);
	// qDebug() << "archivePath" << archivePath;
	// kiss::KarPtr archive = kiss::Kar::load(archivePath);
	// if(archive.isNull()) return;

	const QString projectPath = botui::pathToKISS + name;
	qDebug() << "project path: " << projectPath;

	EditorWidget *editor = new EditorWidget(device());
	editor->setProjectPath(projectPath);
	// editor->setArchive(archive);
	// editor->setSavePath(archivePath);

	RootController::ref().presentWidget(editor);
}

void ProgramsWidget::add()
{
	KeyboardDialog keyboard(tr("Program Name"), KeyboardDialog::Normal, this);
	if (RootController::ref().presentInput(&keyboard) != InputProviderWidget::Accepted)
		return;
	const QString name = keyboard.input();
	if (name.isEmpty())
		return;

	/* FIXME
	const QString archivePath = SystemPrefix::ref().rootManager()->archivesPath(name);

		if(!kiss::Kar::load(archivePath).isNull()) {
		AreYouSureDialog dialog;
		dialog.setDescription(tr("You're about to overwrite the program \"%1\". Continue?\n").arg(name));
		if(RootController::ref().presentDialog(&dialog) != QDialog::Accepted) return;
	}

	kiss::KarPtr archive = kiss::Kar::create();
	if(!archive->save(archivePath)) {
		qWarning() << "Failed to create new archive with the name" << name;
		return;
	}

	*/
	EditorWidget *editor = new EditorWidget(device());
	// FIXME: editor->setArchive(archive);
	// FIXME: editor->setSavePath(archivePath);
	RootController::ref().presentWidget(editor);
}

void ProgramsWidget::args()
{
	QModelIndexList currents = ui->programs->selectionModel()->selectedIndexes();
	if (currents.size() != 1)
		return;
	const QString name = m_model->name(currents[0]);
	RootController::ref().presentWidget(new ProgramArgsWidget(name, device()));
}

void ProgramsWidget::compile()
{
	QModelIndexList currents = ui->programs->selectionModel()->selectedIndexes();
	if (currents.size() != 1)
		return;

	const QString name = m_model->name(currents[0]);

	qDebug() << "compile clicked for " << name;

	const QString projectPath = botui::pathToKISS + name;

	const QDir includeDir(projectPath + "/include/");
	const QDir srcDir(projectPath + "/src/");

	QString binFilePath = projectPath + "bin/botball_user_program";

	QString compileCommand = "gcc -o " + binFilePath + " -lwallaby -lpthread -lm -I " + includeDir.absolutePath() + " " + srcDir.absolutePath() + "/*.c";
	qDebug() << compileCommand;

	QByteArray ba = compileCommand.toLatin1();
	const char *compileCommandC = ba.data();

	int ret = std::system(compileCommandC);

	qDebug() << "ret = " << ret;
}

void ProgramsWidget::remove()
{
	QModelIndexList currents = ui->programs->selectionModel()->selectedIndexes();
	if (currents.size() != 1)
		return;
	SystemPrefix::ref().rootManager()->uninstall(m_model->name(currents[0]));
	update();
}

void ProgramsWidget::compileStarted(const QString &name, ConcurrentCompile *compiler)
{
	if (!compiler)
	{
		qWarning() << "sender is null";
		return;
	}

	LogDialog *log = reinterpret_cast<LogDialog *>(compiler->userData());
	log->setStatus(tr("Compiling..."));
}

void ProgramsWidget::compileFinished(const Compiler::OutputList &output, ConcurrentCompile *compiler)
{
	if (!compiler)
	{
		qWarning() << "sender is null";
		return;
	}

	LogDialog *log = reinterpret_cast<LogDialog *>(compiler->userData());
	foreach (const Compiler::Output &out, output)
	{
		log->appendText(CompileHelpers::postProcess(out.output()));
		log->appendText(CompileHelpers::postProcess(out.error()));
	}

	// This is more so something will be in the log.
	// It's disconcerting when it's entirely empty.
	log->appendText(tr("Compile finished."));

	log->setStatus(Compiler::Output::isSuccess(output) ? tr("Success!") : tr("Failure."));
	log->setDismissable(true);
}

void ProgramsWidget::update()
{
	// The card always shows a program, so the first is selected until another is.
	if (!ui->programs->selectionModel()->hasSelection() && m_model->rowCount() > 0)
		ui->programs->setCurrentIndex(m_model->index(0, 0));

	QModelIndexList currents = ui->programs->selectionModel()->selectedIndexes();
	const bool good = currents.size() == 1;
	if (good) {
		ui->name->setText(m_model->data(currents[0]).toString());
		ui->user->setText(m_model->user(currents[0]));
		ui->built->setText(tr("Built %1").arg(m_model->built(currents[0])));
	} else {
		ui->name->setText(tr("No programs"));
		ui->user->setText(tr("Programs show up here once the KIPR IDE compiles them."));
		ui->built->clear();
	}
	ui->built->setVisible(good);
	ui->run->setEnabled(good && !Program::instance()->isRunning());
	ui->edit->setEnabled(good);
	ui->remove->setEnabled(good);
	ui->args->setEnabled(good);
}
