#include "BusyIndicator.h"
#include "RootController.h"
#include "RootWindow.h"
#include "HomeWidget.h"
#include "WombatDevice.h"
#include "FirstRunWizard.h"
#include "FactoryWidget.h"
#include "NetworkManager.h"
#include "GuiSettingsWidget.h"
#include "ScreenInversion.h"
#include "TestWizard.h"
#include "CursorManager.h"
#include "NetworkSettingsWidget.h"
#include <QApplication>
#include <QColor>
#include <QDir>
#include <QFile>

#include <QFont>
#include <QFontDatabase>
#include <QPalette>
#include <QProxyStyle>
#include <QSettings>
#include <QStringList>
#include <QTranslator>
#include <QTimer>

namespace
{
// A tap on a slider's track moves the handle there. Fusion would step it a
// page toward the tap instead, which on a touchscreen feels like a missed tap.
class TouchStyle : public QProxyStyle
{
public:
	TouchStyle() : QProxyStyle("Fusion") {}

	int styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget,
		QStyleHintReturn *returnData) const override
	{
		if (hint == SH_Slider_AbsoluteSetButtons)
			return Qt::LeftButton;
		return QProxyStyle::styleHint(hint, option, widget, returnData);
	}
};
}

int main(int argc, char* argv[])
{
  QApplication::setOrganizationName("KIPR");
  QApplication::setApplicationName("botui");
  
	QApplication app(argc, argv);
	QString screenRecoveryError;
	const bool screenRecovered = ScreenInversion::recoverPending(&screenRecoveryError);
	if (!screenRecovered)
		qWarning() << "Unable to recover pending screen inversion:" << screenRecoveryError;
	QTimer screenSyncTimer;
	screenSyncTimer.setInterval(2000);
	QObject::connect(&screenSyncTimer, &QTimer::timeout, &app, [&screenSyncTimer]() {
		QString error;
		if (ScreenInversion::synchronizeConfiguredOutput(&error))
			screenSyncTimer.stop();
	});
	QTimer screenRecoveryTimer;
	screenRecoveryTimer.setInterval(2000);
	QObject::connect(&screenRecoveryTimer, &QTimer::timeout, &app, [&screenRecoveryTimer, &screenSyncTimer]() {
		QString error;
		if (ScreenInversion::recoverPending(&error)) {
			screenRecoveryTimer.stop();
			screenSyncTimer.start();
		}
	});
	if (!screenRecovered)
		screenRecoveryTimer.start();
	else
		screenSyncTimer.start();
  
  QTranslator translator;
  const QString trFile = "botui_" + QSettings().value("locale", "en").toString().left(2);
  qDebug() << "Trying to use translation file " << trFile;
  if(trFile != "botui_en" && translator.load(trFile, "/etc/botui/locale/"))
  {
    qDebug() << "Successfully loaded translation file " << trFile;
    app.installTranslator(&translator);
  }
	
	QDir::setCurrent(QApplication::applicationDirPath());
	qmlRegisterType<BusyIndicator>("ZapBsComponents", 1, 0, "BusyIndicator");
	
	const int sansFontId = QFontDatabase::addApplicationFont(":/fonts/AtkinsonHyperlegibleNext-Regular.ttf");
	QFontDatabase::addApplicationFont(":/fonts/AtkinsonHyperlegibleNext-SemiBold.ttf");
	QFontDatabase::addApplicationFont(":/fonts/AtkinsonHyperlegibleNext-Bold.ttf");
	QFontDatabase::addApplicationFont(":/fonts/AtkinsonHyperlegibleMono-Regular.ttf");
	QFontDatabase::addApplicationFont(":/fonts/AtkinsonHyperlegibleMono-Bold.ttf");

	// No style name is set: it would pin every widget to one face and override
	// the font-weight the stylesheet asks for.
	const QStringList sansFamilies = QFontDatabase::applicationFontFamilies(sansFontId);
	QFont appFont = QApplication::font();
	appFont.setPixelSize(18);
	if (!sansFamilies.isEmpty())
		appFont.setFamily(sansFamilies.constFirst());
	else
		qWarning() << "Unable to load bundled Atkinson Hyperlegible Next font";
	QApplication::setFont(appFont);

	// Fusion draws whatever rc/style/botui.qss doesn't style from this palette,
	// so keep the two in step. It must be set before RootWindow, which copies
	// the Window color.
	QApplication::setStyle(new TouchStyle);
	QPalette palette;
	palette.setColor(QPalette::Window, QColor(0xE3E6EA));
	palette.setColor(QPalette::WindowText, QColor(0x07090B));
	palette.setColor(QPalette::Text, QColor(0x07090B));
	palette.setColor(QPalette::ButtonText, QColor(0x07090B));
	palette.setColor(QPalette::Base, QColor(0xFFFFFF));
	palette.setColor(QPalette::Button, QColor(0xFFFFFF));
	palette.setColor(QPalette::AlternateBase, QColor(0xF1F3F5));
	palette.setColor(QPalette::Highlight, QColor(0x1D4FCC));
	palette.setColor(QPalette::HighlightedText, QColor(0xFFFFFF));
	palette.setColor(QPalette::PlaceholderText, QColor(0x5F6873));
	palette.setColor(QPalette::Link, QColor(0x1D4FCC));
	palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor(0x5F6873));
	palette.setColor(QPalette::Disabled, QPalette::Text, QColor(0x5F6873));
	palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(0x5F6873));
	palette.setColor(QPalette::Disabled, QPalette::Base, QColor(0xF1F3F5));
	palette.setColor(QPalette::Disabled, QPalette::Button, QColor(0xF1F3F5));
	QApplication::setPalette(palette);

	QFile theme(":/style/botui.qss");
	if (theme.open(QIODevice::ReadOnly))
		app.setStyleSheet(QString::fromUtf8(theme.readAll()));
	else
		qWarning() << "Unable to load stylesheet" << theme.fileName();

	srand(time(NULL));
	
	Wombat::Device device;
	CursorManager::ref().setDevice(&device);
	RootWindow rootWindow;
	RootController::ref().initialize(&rootWindow, new HomeWidget(&device));
#ifdef QT_DBUS_LIB
  NetworkManager::ref().init(&device);
#endif

	rootWindow.showFullScreen();

	return app.exec();
}
