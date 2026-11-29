#include "HomeWidget.h"

#include <QApplication>
#include <QMessageBox>
#include <QLabel>
#include <QMovie>
#include <QSize>
#include <QProcess>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QTimer>
#include <QPushButton>
#include <QHBoxLayout>

#include "ui_HomeWidget.h"
#include "MenuBar.h"
#include "RootController.h"
#include "SettingsWidget.h"
#include "AboutWidget.h"
#include "UnderConstructionWidget.h"
#include "MotorsSensorsWidget.h"
#include "ProgramsWidget.h"
#include "FileManagerWidget.h"
#include "Device.h"
#include "NetworkManager.h"
#include "ProgramSelectionWidget.h"
#include "Program.h"
#include "UiStandards.h"
#include "LockScreen.h"

namespace
{
const QColor accent(0x1D, 0x4F, 0xCC);
const QColor amber(0xFF, 0xB0, 0x20);

// The tile's text and icon are labels inside the button, so the icon can be
// larger than the text and sit apart from it. Icons differ in width, so each
// is centered in the same width to line up the text.
void setUpTile(QPushButton *tile, const QString &iconName, const QString &text)
{
    QHBoxLayout *layout = new QHBoxLayout(tile);
    layout->setContentsMargins(28, 0, 28, 0);
    layout->setSpacing(22);

    QLabel *icon = new QLabel(tile);
    icon->setPixmap(UiStandards::icon(iconName, accent, 42));
    icon->setFixedWidth(42);
    icon->setAlignment(Qt::AlignCenter);
    QLabel *label = new QLabel(text, tile);
    label->setWordWrap(true);
    icon->setAttribute(Qt::WA_TransparentForMouseEvents);
    label->setAttribute(Qt::WA_TransparentForMouseEvents);

    layout->addWidget(icon);
    layout->addWidget(label, 1);
    tile->setAccessibleName(text);
}
}

HomeWidget::HomeWidget(Device *device, QWidget *parent)
    : StandardWidget(device, parent),
      ui(new Ui::HomeWidget)
{
    ui->setupUi(this);
    performStandardSetup(device->serial().isEmpty()
                             ? device->name()
                             : device->name() + "-" + device->serial());

    setUpTile(ui->programs, "file-code", tr("Programs"));
    setUpTile(ui->motorsSensors, "tachometer-alt", tr("Motors & Sensors"));
    setUpTile(ui->fileManager, "folder-open", tr("Files"));
    setUpTile(ui->settings, "cog", tr("Settings"));

    // Centered so each label stays just above its value instead of the two
    // spreading over the card's height. Designer can't align a nested layout.
    ui->wifiCardLayout->setAlignment(ui->wifiFirst, Qt::AlignVCenter);
    ui->wifiFirst->setAlignment(ui->wifiItem1, Qt::AlignVCenter);
    ui->wifiCardLayout->setAlignment(ui->wifiItem2, Qt::AlignVCenter);
    ui->wifiCardLayout->setAlignment(ui->wifiItem3, Qt::AlignVCenter);

    connect(ui->programs, SIGNAL(clicked()), SLOT(programs()));
    connect(ui->fileManager, SIGNAL(clicked()), SLOT(fileManager()));
    connect(ui->motorsSensors, SIGNAL(clicked()), SLOT(motorsSensors()));
    connect(ui->settings, SIGNAL(clicked()), SLOT(settings()));

    QAction *about = menuBar()->addIconAction("info-circle", tr("About"));
    QAction *power = menuBar()->addIconAction("power-off", tr("Power"));
    connect(about, SIGNAL(triggered()), SLOT(about()));
    connect(power, SIGNAL(triggered()), SLOT(power()));
}

HomeWidget::~HomeWidget()
{
    delete ui;
}

// NetworkManager starts after this widget is built, so the card is filled
// in when it's shown.
void HomeWidget::showEvent(QShowEvent *event)
{
    StandardWidget::showEvent(event);
    refreshWifiCard();
}

void HomeWidget::refreshWifiCard()
{
    NetworkManager &network = NetworkManager::ref();
    const bool eventMode = network.eventModeState();

    QStringList keys;
    QStringList values;
    if (eventMode) {
        keys << tr("Event Mode");
        values << tr("Wi-Fi is off");
    } else if (network.getBootUpNetworkMode() == 2 || !network.isOn()) {
        keys << tr("Wi-Fi");
        values << tr("Off");
    } else if (network.getBootUpNetworkMode() == 1) {
        const QString name = network.currentActiveConnectionName();
        keys << tr("Network") << tr("IP address");
        values << (name.isEmpty() ? tr("Not connected") : name) << network.ip4Address();
    } else {
        keys << tr("Wi-Fi") << tr("Password") << tr("IP address");
        values << network.currentActiveConnectionName()
               << network.activeConnectionPassword()
               << network.ip4Address();
    }

    ui->wifiIcon->setPixmap(eventMode ? UiStandards::icon("ban", amber, 28)
                                      : UiStandards::icon("wifi", accent, 28));
    QLabel *const keyLabels[] = {ui->wifiKey1, ui->wifiKey2, ui->wifiKey3};
    QLabel *const valueLabels[] = {ui->wifiValue1, ui->wifiValue2, ui->wifiValue3};
    for (int i = 0; i < 3; ++i) {
        const bool shown = i < keys.size() && !values[i].isEmpty();
        keyLabels[i]->setVisible(shown);
        valueLabels[i]->setVisible(shown);
        if (shown) {
            keyLabels[i]->setText(keys[i]);
            valueLabels[i]->setText(values[i]);
        }
    }
    UiStandards::setStyleProperty(ui->wifiCard, "eventMode", eventMode);
}

void HomeWidget::programs()
{
    RootController::ref().presentWidget(Program::instance()->isRunning()
                                            ? (QWidget *)new ProgramSelectionWidget(device())
                                            : (QWidget *)new ProgramsWidget(device()));
}

void HomeWidget::fileManager()
{
    RootController::ref().presentWidget(new FileManagerWidget(device()));
}

void HomeWidget::motorsSensors()
{
    RootController::ref().presentWidget(new MotorsSensorsWidget(device()));
}

void HomeWidget::settings()
{
    RootController::ref().presentWidget(new SettingsWidget(device()));
}

void HomeWidget::about()
{
    RootController::ref().presentWidget(new AboutWidget(device()));
}

void HomeWidget::power()
{
    QMessageBox box(this);
    box.setWindowTitle(tr("Power"));
    box.setText(tr("Shut Down: then slide the power switch off or unplug the battery.\n\n"
                   "Reboot: starts rebooting within 10 seconds."));
    QPushButton *shutDownButton = box.addButton(tr("Shut Down"), QMessageBox::AcceptRole);
    QPushButton *rebootButton = box.addButton(tr("Reboot"), QMessageBox::AcceptRole);
    box.addButton(QMessageBox::Cancel);
    RootController::ref().presentDialog(&box);

    if (box.clickedButton() == shutDownButton)
        shutDown();
    else if (box.clickedButton() == rebootButton)
        reboot();
}

void HomeWidget::shutDown()
{
#ifdef WOMBAT
    const int ret = QProcess::execute("poweroff");
    if (ret < 0)
        QMessageBox::information(this, "Failed", "Shut down failed.");
#else
    QMessageBox::information(this, "Not Available", "Shut down is not available on this controller.");
#endif
}

void HomeWidget::reboot()
{
#ifdef WOMBAT
    // Create the QMessageBox
    QMessageBox *msgBox = new QMessageBox(this);
    msgBox->setWindowTitle("Reboot");
    msgBox->setMaximumSize(500, 480); // Limit the size of the QMessageBox
    msgBox->setStandardButtons(QMessageBox::NoButton);

    // Create QLabel for the GIF
    QLabel *gifLabel = new QLabel();
    gifLabel->setAlignment(Qt::AlignCenter); // Center the GIF label

    // Create QLabel for the message text
    QLabel *messageLabel = new QLabel("Rebooting now...");
    messageLabel->setAlignment(Qt::AlignCenter); // Center the message label

    // Create a container widget and a new vertical layout
    QWidget *container = new QWidget();
    QVBoxLayout *vLayout = new QVBoxLayout(container);

    // Add the GIF label and message label to the vertical layout
    vLayout->addWidget(gifLabel);
    vLayout->addWidget(messageLabel);

    // Adjust the vertical layout spacing and margins
    vLayout->setSpacing(10);
    vLayout->setContentsMargins(10, 10, 10, 10);

    // Set the layout of the container
    container->setLayout(vLayout);

    // Access the internal layout of the QMessageBox
    QGridLayout *msgBoxLayout = qobject_cast<QGridLayout *>(msgBox->layout());
    if (msgBoxLayout)
    {
        msgBoxLayout->addWidget(container, 0, 0, 1, msgBoxLayout->columnCount());
    }

    // Setup and start the GIF movie
    QMovie *movie = new QMovie("://qml/botguy_noMargin.gif");
    movie->setScaledSize(QSize(200, 240));
    gifLabel->setMovie(movie);
    movie->start();

    // Show the QMessageBox non-blocking
    msgBox->setText(""); // Hide the default text to avoid duplication
    msgBox->show();

    // Debug information
    qDebug() << "Message box displayed, starting reboot sequence...";

    // Use a QTimer to delay the reboot process
    QTimer::singleShot(2000, this, [this, msgBox]()
                       {
        qDebug() << "Rebooting the system...";
        // Reboot the system
       QProcess::execute("reboot");


        msgBox->close(); });

#else
    QMessageBox::information(this, "Not Available", "Reboot is not available on this controller.");
#endif
}
void HomeWidget::lock()
{
    LockScreen::lock();
}
