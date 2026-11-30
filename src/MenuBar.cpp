#include "MenuBar.h"
#include "RootController.h"

#include "UiStandards.h"
#include "Program.h"
#include "ProgramWidget.h"
#include "Device.h"
#include "BatteryLevelProvider.h"
#include "SettingsProvider.h"
#include "NetworkManager.h"

#include <QAction>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QTimer>

namespace {
// QLabel cuts long text off at its edge; this ends it with an ellipsis.
class ElidedLabel : public QLabel
{
public:
	explicit ElidedLabel(QWidget *parent = 0) : QLabel(parent) {}

	QSize minimumSizeHint() const override
	{
		return QSize(0, QLabel::minimumSizeHint().height());
	}

protected:
	void paintEvent(QPaintEvent *) override
	{
		QPainter painter(this);
		painter.setPen(palette().color(foregroundRole()));
		const QRect rect = contentsRect();
		painter.drawText(rect, alignment(), fontMetrics().elidedText(text(), Qt::ElideRight, rect.width()));
	}
};

// QPushButton sizes itself from its own text and icon, so it would squeeze
// labels laid out inside it.
class LayoutButton : public QPushButton
{
public:
	explicit LayoutButton(QWidget *parent = 0) : QPushButton(parent) {}

	QSize sizeHint() const override
	{
		const QSize own = QPushButton::sizeHint();
		return layout() ? layout()->sizeHint().expandedTo(own) : own;
	}
};

QLabel *makeDot(QWidget *parent)
{
	QLabel *dot = new QLabel(parent);
	dot->setObjectName("runningDot");
	dot->setFixedSize(10, 10);
	return dot;
}

// QPushButton puts a fixed 4px between its icon and text; the header's buttons
// have 8px, so the icon carries 4px of empty space on its right.
QPixmap withTextGap(const QPixmap &icon)
{
	QPixmap padded(icon.width() + 4, icon.height());
	padded.fill(Qt::transparent);
	QPainter(&padded).drawPixmap(0, 0, icon);
	return padded;
}

QString formatRunTime(qint64 ms)
{
	const qint64 seconds = ms / 1000;
	return QString("%1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QChar('0'));
}

const QColor barText(0xFFFFFF);
const QColor barStatusText(0xC5CBD3);
const QColor lowBattery(0xFF7A7A);
}

MenuBar::MenuBar(Device *device, QWidget *parent)
	: QWidget(parent),
	m_device(device),
	m_navigation(false),
	m_programControls(false),
	m_running(false),
	m_ticks(0),
	m_layout(new QHBoxLayout(this)),
	m_home(new QPushButton(this)),
	m_back(new QPushButton(this)),
	m_title(new ElidedLabel(this)),
	m_pill(new LayoutButton(this)),
	m_pillName(new ElidedLabel(m_pill)),
	m_pillTime(new QLabel(m_pill)),
	m_programState(new QFrame(this)),
	m_programStateDot(makeDot(m_programState)),
	m_programStateText(new QLabel(m_programState)),
	m_programStateTime(new QLabel(m_programState)),
	m_wifi(new QWidget(this)),
	m_wifiIcon(new QLabel(m_wifi)),
	m_wifiText(new ElidedLabel(m_wifi)),
	m_eventBadge(new QLabel(tr("Event Mode"), m_wifi)),
	m_batteryIcon(new QLabel(this)),
	m_batteryText(new QLabel(this)),
	m_actions(new QHBoxLayout),
	m_stop(new QPushButton(tr("Stop"), this)),
	m_runAgain(new QPushButton(tr("Run again"), this)),
	m_timer(new QTimer(this)),
	m_stopHold(new QTimer(this))
{
	QPalette pal = palette();
	pal.setColor(QPalette::Window, Qt::black);
	setAutoFillBackground(true);
	setPalette(pal);
	setFixedHeight(60);

	m_layout->setContentsMargins(6, 6, 6, 6);
	m_layout->setSpacing(10);

	const QPixmap homeIcon = UiStandards::icon("home", barText, 21);
	m_home->setIcon(homeIcon);
	m_home->setIconSize(homeIcon.size());
	m_home->setProperty("square", true);
	m_home->setAccessibleName(UiStandards::homeString());
	m_home->hide();
	connect(m_home, &QPushButton::clicked, RootController::ptr(), &RootController::dismissAllWidgets);
	m_layout->addWidget(m_home);

	const QPixmap backIcon = withTextGap(UiStandards::icon("chevron-left", barText, 16));
	m_back->setObjectName("back");
	m_back->setIcon(backIcon);
	m_back->setIconSize(backIcon.size());
	m_back->hide();
	connect(m_back, &QPushButton::clicked, RootController::ptr(), &RootController::dismissWidget);
	m_layout->addWidget(m_back);

	m_title->setObjectName("title");
	m_title->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
	m_title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
	m_layout->addWidget(m_title, 1);

	m_pill->setObjectName("runningPill");
	m_pill->setMaximumWidth(220);
	m_pillName->setObjectName("pillName");
	m_pillTime->setObjectName("pillTime");
	QHBoxLayout *pillLayout = new QHBoxLayout(m_pill);
	pillLayout->setContentsMargins(16, 0, 16, 0);
	pillLayout->setSpacing(9);
	QLabel *pillDot = makeDot(m_pill);
	pillLayout->addWidget(pillDot);
	pillLayout->addWidget(m_pillName, 1);
	pillLayout->addWidget(m_pillTime);
	pillDot->setAttribute(Qt::WA_TransparentForMouseEvents);
	m_pillName->setAttribute(Qt::WA_TransparentForMouseEvents);
	m_pillTime->setAttribute(Qt::WA_TransparentForMouseEvents);
	m_pill->hide();
	connect(m_pill, &QPushButton::clicked, this, &MenuBar::showRunningProgram);
	m_layout->addWidget(m_pill);

	m_programState->setObjectName("programState");
	m_programState->setProperty("kind", QString());
	m_programStateTime->setObjectName("programStateTime");
	QHBoxLayout *stateLayout = new QHBoxLayout(m_programState);
	stateLayout->setContentsMargins(14, 7, 14, 7);
	stateLayout->setSpacing(8);
	stateLayout->addWidget(m_programStateDot);
	stateLayout->addWidget(m_programStateText);
	stateLayout->addWidget(m_programStateTime);
	m_programState->hide();
	m_layout->addWidget(m_programState);

	QHBoxLayout *wifiLayout = new QHBoxLayout(m_wifi);
	wifiLayout->setContentsMargins(4, 0, 6, 0);
	wifiLayout->setSpacing(7);
	m_wifiIcon->setPixmap(UiStandards::icon("wifi", barStatusText, 16));
	m_wifiText->setObjectName("wifiText");
	m_wifiText->setMaximumWidth(170);
	m_eventBadge->setObjectName("eventBadge");
	wifiLayout->addWidget(m_wifiIcon);
	wifiLayout->addWidget(m_wifiText);
	wifiLayout->addWidget(m_eventBadge);
	m_eventBadge->hide();
	m_layout->addWidget(m_wifi);

	m_batteryText->setObjectName("batteryText");
	m_batteryText->setProperty("low", false);
	QHBoxLayout *batteryLayout = new QHBoxLayout;
	batteryLayout->setContentsMargins(0, 0, 4, 0);
	batteryLayout->setSpacing(7);
	batteryLayout->addWidget(m_batteryIcon);
	batteryLayout->addWidget(m_batteryText);
	m_layout->addLayout(batteryLayout);

	m_actions->setSpacing(10);
	m_layout->addLayout(m_actions);

	const QPixmap stopIcon = withTextGap(UiStandards::icon("stop", barText, 15));
	m_stop->setObjectName("stop");
	m_stop->setProperty("variant", "danger");
	m_stop->setIcon(stopIcon);
	m_stop->setIconSize(stopIcon.size());
	m_stop->hide();
	connect(m_stop, &QPushButton::clicked, this, &MenuBar::stopProgram);
	m_layout->addWidget(m_stop);

	const QPixmap runAgainIcon = withTextGap(UiStandards::icon("redo", barText, 16));
	m_runAgain->setObjectName("runAgain");
	m_runAgain->setProperty("variant", "run");
	m_runAgain->setIcon(runAgainIcon);
	m_runAgain->setIconSize(runAgainIcon.size());
	m_runAgain->hide();
	connect(m_runAgain, &QPushButton::clicked, this, &MenuBar::restartProgram);
	m_layout->addWidget(m_runAgain);

	Program *program = Program::instance();
	connect(program, &Program::started, this, &MenuBar::updateProgram);
	connect(program, &Program::finished, this, &MenuBar::updateProgram);
	connect(program, &Program::stopped, this, &MenuBar::updateProgram);

	m_timer->setInterval(1000);
	connect(m_timer, &QTimer::timeout, this, &MenuBar::tick);

	// Stopping blocks the touchscreen for up to 4 seconds while the program
	// exits, and taps made meanwhile arrive afterwards. Stop stays where it was,
	// disabled, for a moment, so a second tap on it can't land on Run again or
	// whatever moves into its place.
	m_stopHold->setSingleShot(true);
	m_stopHold->setInterval(1500);
	connect(m_stopHold, &QTimer::timeout, this, &MenuBar::updateProgram);
}

MenuBar::~MenuBar()
{
}

void MenuBar::setTitle(const QString& title)
{
	m_title->setText(title);
	m_title->update();
}

QString MenuBar::title() const
{
	return m_title->text();
}

void MenuBar::addHomeAndBackButtons()
{
	m_navigation = true;
}

void MenuBar::showProgramControls()
{
	m_programControls = true;
	updateProgram();
}

void MenuBar::addAction(QAction *const action)
{
	QPushButton *const button = new QPushButton(action->icon(), action->text(), this);

	connect(button, SIGNAL(clicked()), action, SLOT(trigger()));
	m_actions->addWidget(button);
}

QAction *MenuBar::addAction(const QString &str)
{
	QAction *const action = new QAction(str, this);
	addAction(action);
	return action;
}

QAction *MenuBar::addIconAction(const QString &iconName, const QString &name)
{
	QAction *const action = new QAction(name, this);
	QPushButton *const button = new QPushButton(this);
	const QPixmap icon = UiStandards::icon(iconName, barText, 21);
	button->setIcon(icon);
	button->setIconSize(icon.size());
	button->setProperty("square", true);
	button->setAccessibleName(name);
	connect(button, &QPushButton::clicked, action, &QAction::trigger);
	m_actions->addWidget(button);
	return action;
}

// Reads the Wi-Fi mode file and asks NetworkManager over D-Bus, so it runs
// when the bar is shown rather than on the timer: a busy NetworkManager can
// hold a D-Bus call, and with it the touchscreen, for seconds.
void MenuBar::refreshStatus()
{
	NetworkManager &network = NetworkManager::ref();
	const bool eventMode = network.eventModeState();
	bool connected = false;
	QString text;
	if (!eventMode) {
		if (network.getBootUpNetworkMode() == 2 || !network.isOn()) {
			text = tr("Wi-Fi off");
		} else {
			text = network.currentActiveConnectionName();
			connected = !text.isEmpty();
			if (!connected)
				text = tr("Not connected");
		}
	}
	m_eventBadge->setVisible(eventMode);
	m_wifiIcon->setVisible(connected);
	m_wifiText->setVisible(!eventMode);
	m_wifiText->setText(text);
	m_wifiText->updateGeometry();
	updateBattery();
}

void MenuBar::showEvent(QShowEvent *event)
{
	QWidget::showEvent(event);
	updateNavigation();
	updateProgram();
	refreshStatus();
	m_ticks = 0;
	m_timer->start();
}

void MenuBar::hideEvent(QHideEvent *event)
{
	QWidget::hideEvent(event);
	m_timer->stop();
}

void MenuBar::tick()
{
	updateTimes();
	if (++m_ticks % 5 == 0)
		updateBattery();
}

void MenuBar::updateProgram()
{
	Program *const program = Program::instance();
	const bool running = program->isRunning();
	const Program::State state = program->state();
	if (m_running && !running)
		m_stopHold->start();
	m_running = running;
	const bool holdingStop = m_stopHold->isActive();

	if (m_programControls) {
		QString text;
		QString kind;
		switch (state) {
		case Program::NotStarted:
			break;
		case Program::Running:
			text = tr("Running");
			break;
		case Program::Finished:
			text = tr("Finished");
			break;
		case Program::ExitedWithError:
			text = tr("Exit code %1").arg(program->exitCode());
			kind = "warn";
			break;
		case Program::Crashed:
			text = tr("Crashed");
			kind = "crash";
			break;
		case Program::Stopped:
			text = tr("Stopped");
			break;
		}
		m_programStateText->setText(text);
		m_programStateDot->setVisible(state == Program::Running);
		UiStandards::setStyleProperty(m_programState, "kind", kind);
		m_programState->setVisible(state != Program::NotStarted);
		m_runAgain->setVisible(!running && !holdingStop && state != Program::NotStarted);
		setTitle(program->name());
	} else {
		m_pillName->setText(program->name());
		m_pillName->updateGeometry();
		m_pill->setVisible(running);
	}

	m_stop->setVisible(running || holdingStop);
	m_stop->setEnabled(running);
	m_wifi->setVisible(!running && !holdingStop && !m_programControls);
	updateTimes();
}

void MenuBar::showRunningProgram()
{
	RootController &root = RootController::ref();
	if (root.containsWidget<ProgramWidget>())
		root.dismissUntil<ProgramWidget>();
	else
		root.presentWidget(new ProgramWidget(Program::instance(), m_device));
}

void MenuBar::stopProgram()
{
	Program::instance()->stop();
}

void MenuBar::restartProgram()
{
	Program::instance()->restart();
}

void MenuBar::updateNavigation()
{
	RootController &root = RootController::ref();
	QWidget *const below = m_navigation ? root.widgetBelow(parentWidget()) : 0;
	m_home->setVisible(below && root.widgetBelow(below));
	m_back->setVisible(below != nullptr);
	m_title->setContentsMargins(below ? 4 : 10, 0, 0, 0);
	if (!below)
		return;

	QString text = UiStandards::backString();
	if (!root.widgetBelow(below)) {
		text = UiStandards::homeString();
	} else {
		const MenuBar *const belowBar = below->findChild<MenuBar *>(QString(), Qt::FindDirectChildrenOnly);
		if (belowBar && !belowBar->title().isEmpty())
			text = belowBar->title();
	}
	// A button shows a single & as a shortcut underline, as in "Motors & Sensors".
	m_back->setText(m_back->fontMetrics().elidedText(text, Qt::ElideRight, 180)
		.replace('&', "&&"));
}

void MenuBar::updateBattery()
{
	const float level = m_device->batteryLevelProvider()->batteryLevel();
	const SettingsProvider *const settings = m_device->settingsProvider();
	const bool low = settings
		&& settings->value("battery_warning_enabled", true).toBool()
		&& level < settings->value("battery_warning_thresh", 0.1f).toFloat();

	const char *icon = "battery-empty";
	if (level >= 0.875f)
		icon = "battery-full";
	else if (level >= 0.625f)
		icon = "battery-three-quarters";
	else if (level >= 0.375f)
		icon = "battery-half";
	else if (level >= 0.125f)
		icon = "battery-quarter";

	m_batteryIcon->setPixmap(UiStandards::icon(icon, low ? lowBattery : barText, 22));
	m_batteryText->setText(QString("%1%").arg(qRound(level * 100)));
	UiStandards::setStyleProperty(m_batteryText, "low", low);
}

void MenuBar::updateTimes()
{
	const QString time = formatRunTime(Program::instance()->runTime());
	m_pillTime->setText(time);
	m_programStateTime->setText(time);
}
