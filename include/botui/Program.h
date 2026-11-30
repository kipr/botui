#ifndef _PROGRAM_H_
#define _PROGRAM_H_

#include <QString>
#include <QStringList>
#include <QProcess>
#include <QElapsedTimer>

class Program : public QObject
{
Q_OBJECT
public:
	enum State
	{
		NotStarted,
		Running,
		Finished,
		ExitedWithError,
		Crashed,
		Stopped
	};

	~Program();
	
	bool isRunning();
	
	QProcess *process() const;

	QString name() const;
	State state() const;
	int exitCode() const;
	qint64 runTime() const;
	
	static Program *instance();
	
public slots:
	bool start(const QString& path, const QStringList &arguments = QStringList(), const QString &name = QString());
	bool restart();
	void stop();
	
signals:
	void started();
	void finished(int exitCode, QProcess::ExitStatus exitStatus);
	void stopped();

private slots:
	void processFinished(int exitCode, QProcess::ExitStatus exitStatus);
	
private:
	Program();
	Program(const Program& rhs);
	
	QProcess *m_process;
	QElapsedTimer m_time;
	QString m_path;
	QStringList m_arguments;
	QString m_name;
	State m_state;
	int m_exitCode;
	qint64 m_runTime;
};

#endif
