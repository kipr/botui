#include "Program.h"
#include "SystemPrefix.h"
#include <unistd.h>
#include <QDebug>
#include <QThread>
#include <QFileInfo>
#include <signal.h>

Program::~Program()
{
	stop();
}

bool Program::start(const QString &path, const QStringList &arguments, const QString &name)
{
	if (path.isEmpty())
		return false;
	stop();
	m_path = path;
	m_arguments = arguments;
	m_name = name.isEmpty() ? QFileInfo(path).fileName() : name;
	m_process = new QProcess(this);
	QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
	const QString libPath = env.value("LD_LIBRARY_PATH");
	env.insert("LD_LIBRARY_PATH", (libPath.isEmpty() ? "" : libPath + ":") + SystemPrefix::ref().rootManager()->libDirectoryPaths().join(":"));
	m_process->setProcessEnvironment(env);
	m_process->setProcessChannelMode(QProcess::MergedChannels);
	connect(m_process, &QProcess::finished, this, &Program::processFinished);
	connect(m_process, SIGNAL(readyRead()), SIGNAL(readyRead()));

	m_process->start(path, arguments);
	if (!m_process->waitForStarted())
	{
		stop();
		m_state = NotStarted;
		return false;
	}
	m_state = Running;
	m_exitCode = 0;
	m_time.restart();
	emit started();
	return true;
}

bool Program::restart()
{
	const QString path = m_path;
	const QStringList arguments = m_arguments;
	const QString name = m_name;
	return start(path, arguments, name);
}

void Program::stop()
{
    if (!m_process) return;

    QProcess *p = m_process;
    m_process = nullptr;      // prevent re-entrancy/UAF
    p->disconnect(this);
    const bool wasRunning = p->state() != QProcess::NotRunning;

    p->terminate();
    if (!p->waitForFinished(2000)) {
        p->kill();
        p->waitForFinished(2000); // IMPORTANT: reap after kill
    }

    p->deleteLater();

    if (wasRunning) {
        m_runTime = m_time.elapsed();
        m_state = Stopped;
        emit stopped();
    }
}

// script -e reports a program killed by a signal as 128 plus the signal
// number, so a crash in the program reaches us as an ordinary exit.
void Program::processFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
	m_runTime = m_time.elapsed();
	m_exitCode = exitCode;
	if (exitStatus == QProcess::CrashExit || (exitCode > 128 && exitCode < 128 + NSIG))
		m_state = Crashed;
	else if (exitCode != 0)
		m_state = ExitedWithError;
	else
		m_state = Finished;
	emit finished(exitCode, exitStatus);
}

bool Program::isRunning()
{
	return m_process ? m_process->state() != QProcess::NotRunning : false;
}

QProcess *Program::process() const
{
	return m_process;
}

QString Program::name() const
{
	return m_name;
}

Program::State Program::state() const
{
	return m_state;
}

int Program::exitCode() const
{
	return m_exitCode;
}

qint64 Program::runTime() const
{
	return m_state == Running ? m_time.elapsed() : m_runTime;
}

Program *Program::instance()
{
	static Program s_program;
	return &s_program;
}

Program::Program()
		: m_process(0),
		m_state(NotStarted),
		m_exitCode(0),
		m_runTime(0)
{
	m_time.start();
}

Program::Program(const Program &) {}
