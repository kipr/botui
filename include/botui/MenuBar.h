#ifndef _MENUBAR_H_
#define _MENUBAR_H_

#include <QWidget>

class QAction;
class QFrame;
class QHBoxLayout;
class QLabel;
class QPushButton;
class QTimer;
class Device;

// The black bar at the top of every screen: Home and Back, the title, the
// running program, Wi-Fi and battery status, the screen's own actions, and
// Stop. It finds the screens below it on RootController's stack when it's
// shown, so it needs no setup when a screen is pushed or popped.
class MenuBar : public QWidget
{
Q_OBJECT
Q_PROPERTY(QString title READ title WRITE setTitle)
public:
	MenuBar(Device *device, QWidget *parent = 0);
	~MenuBar();

	void setTitle(const QString& title);
	QString title() const;

	void addHomeAndBackButtons();
	void showProgramControls();

	void addAction(QAction *const action);
	QAction *addAction(const QString &str);
	QAction *addIconAction(const QString &iconName, const QString &name);

public slots:
	void refreshStatus();

protected:
	void showEvent(QShowEvent *event);
	void hideEvent(QHideEvent *event);

private slots:
	void tick();
	void updateProgram();
	void showRunningProgram();
	void stopProgram();
	void restartProgram();

private:
	void updateNavigation();
	void updateBattery();
	void updateTimes();

	Device *m_device;
	bool m_navigation;
	bool m_programControls;
	bool m_running;
	int m_ticks;

	QHBoxLayout *m_layout;
	QPushButton *m_home;
	QPushButton *m_back;
	QLabel *m_title;
	QPushButton *m_pill;
	QLabel *m_pillName;
	QLabel *m_pillTime;
	QFrame *m_programState;
	QLabel *m_programStateDot;
	QLabel *m_programStateText;
	QLabel *m_programStateTime;
	QWidget *m_wifi;
	QLabel *m_wifiIcon;
	QLabel *m_wifiText;
	QLabel *m_eventBadge;
	QLabel *m_batteryIcon;
	QLabel *m_batteryText;
	QHBoxLayout *m_actions;
	QPushButton *m_stop;
	QPushButton *m_runAgain;
	QTimer *m_timer;
	QTimer *m_stopHold;
};

#endif
