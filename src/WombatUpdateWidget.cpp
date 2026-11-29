#include "WombatUpdateWidget.h"
#include "ui_WombatUpdateWidget.h"
#include "MessageDialog.h"
#include "UiStandards.h"

#include <QDir>
#include <QProcess>
#include <QDebug>

WombatUpdateWidget::WombatUpdateWidget(Device *device, QWidget *parent)
    : StandardWidget(device, parent),
      ui(new Ui::WombatUpdateWidget)
{
  ui->setupUi(this);
  performStandardSetup("Update");

  ui->updateConsole->setVisible(false);
  ui->statusLabel->setVisible(false);
  UiStandards::setButtonIcon(ui->refresh, "sync-alt");
  UiStandards::setEmptyText(ui->updateList, tr("Plug in a USB drive with a wombat-os update, then tap Refresh."));
  connect(ui->updateList, &QListWidget::itemSelectionChanged, this, [this]()
          { ui->update->setEnabled(!ui->updateList->selectedItems().isEmpty()); });
  ui->update->setEnabled(false);

  connect(ui->update, SIGNAL(clicked()), SLOT(update()));
  connect(ui->refresh, SIGNAL(clicked()), SLOT(refresh()));
  connect(ui->ethernet, SIGNAL(clicked()), SLOT(ethernet()));
}

WombatUpdateWidget::~WombatUpdateWidget()
{
  delete ui;
}

void WombatUpdateWidget::update()
{
  // Get single selected item
  const QList<QListWidgetItem *> selected = ui->updateList->selectedItems();
  if (selected.size() != 1)
    return;
  const QString selectedName = selected.at(0)->text();

  // Verify with user that they want to do the update
  if (!MessageDialog::confirm(tr("Install this update?"),
                              tr("Updates the Wombat using %1.").arg(selectedName),
                              tr("Update")))
    return;

  // Disable buttons
  ui->update->setEnabled(false);
  ui->refresh->setEnabled(false);
  ui->ethernet->setEnabled(false);

  // Mount USB drive
  if (!this->mountUsb("/dev/sda1", WombatUpdateWidget::mountDir) && !this->mountUsb("/dev/sdb1", WombatUpdateWidget::mountDir))
    MessageDialog::inform(tr("USB drive not found"), tr("Plug in a USB drive and try again."));
  else
  {

    // Check if selectedName contains ".zip"
    if (!selectedName.contains(".zip", Qt::CaseInsensitive))
    {
      MessageDialog::inform(tr("Not an update file"), tr("%1 isn't a .zip file.").arg(selectedName));
    }
    else if (!selectedName.contains("wombat-os", Qt::CaseInsensitive))
    {
      MessageDialog::inform(tr("Not an update file"), tr("Update files have wombat-os in their name."));
    }
    else
    {
      // Change UI to show output
      ui->updateConsole->setVisible(true);
      ui->selectionWidget->setVisible(false);
      ui->statusLabel->setText("Update progress:");
      ui->statusLabel->setVisible(true);

      // Run update process
      m_updateProc = new QProcess();
      m_updateProc->setProcessChannelMode(QProcess::MergedChannels);
      m_updateProc->setWorkingDirectory("/home/kipr");
      ui->updateConsole->setProcess(m_updateProc);
      connect(m_updateProc, SIGNAL(finished(int, QProcess::ExitStatus)), SLOT(updateFinished(int, QProcess::ExitStatus)));
      QString command = QString("/home/kipr/updateMe.sh %1").arg("/media/kipr/*/" + selectedName);

      m_updateProc->start("sh", QStringList() << "-c" << command);

      // Update script will reboot the controller
    }
  }
}

void WombatUpdateWidget::refresh()
{
  ui->refresh->setEnabled(false);

  // Clear items
  ui->updateList->clear();

  // Mount USB drive
  if (!this->mountUsb("/dev/sda1", WombatUpdateWidget::mountDir) && !this->mountUsb("/dev/sdb1", WombatUpdateWidget::mountDir))
    MessageDialog::inform(tr("USB drive not found"), tr("Plug in a USB drive and try again."));
  else
  {
    // Look at each directory
    foreach (const QString &file, WombatUpdateWidget::mountDir.entryList(QDir::Files))
    {
      // Filter out files that aren't zip files
      if (!file.contains(".zip", Qt::CaseInsensitive))
        continue;

      // Add directory to the list
      ui->updateList->addItem(file);
    }

    // Unmount USB drive
    if (!this->unmountUsb(WombatUpdateWidget::mountDir.absolutePath()))
      qDebug() << "Failed to unmount USB drive";
  }

  ui->refresh->setEnabled(true);
}

void WombatUpdateWidget::updateFinished(int, QProcess::ExitStatus exitStatus)
{

  StandardWidget::enableMenuBar();

  // Check to see if the update failed
  if (m_updateProc->exitStatus() != QProcess::NormalExit)
  {
    ui->updateConsole->insertPlainText("\n Update Failed (Crashed): \n The update script has crashed with an error. \n Contact KIPR tech support for assistance if the problem persists \n");
    ui->updateConsole->moveCursor(QTextCursor::End, QTextCursor::KeepAnchor);
  }

  // Cleanup process
  ui->updateConsole->setProcess(0);
  delete m_updateProc;

  // Unmount USB drive
  if (!this->unmountUsb(WombatUpdateWidget::mountDir.absolutePath()))
    qDebug() << "Failed to unmount USB drive";

  // Re-enable buttons
  ui->refresh->setEnabled(true);
  ui->update->setEnabled(true);
}

bool WombatUpdateWidget::mountUsb(const QString device, const QDir dir)
{
  QProcess proc;
  proc.start("mount", QStringList() << device << dir.absolutePath());
  return proc.waitForFinished(5000) && proc.exitCode() == 0;
}

bool WombatUpdateWidget::unmountUsb(const QString device)
{
  QProcess proc;
  proc.start("umount", QStringList() << device);
  return proc.waitForFinished(5000) && proc.exitCode() == 0;
}

const QString WombatUpdateWidget::updateFileName = "wombat_update.sh";
const QDir WombatUpdateWidget::mountDir = QDir("/mnt");

void WombatUpdateWidget::ethernet()
{
  if (!MessageDialog::confirm(tr("Update online?"),
                              tr("Is the Wombat connected to the internet over Ethernet or Wi-Fi?"),
                              tr("It's connected, update")))
  {
    return;
  }

  // Change UI to show output
  ui->updateConsole->setVisible(true);
  ui->selectionWidget->setVisible(false);
  ui->statusLabel->setText("Update progress:");
  ui->statusLabel->setVisible(true);

  // Disables menubar (Back and Home buttons) in StandardWidget
  StandardWidget::disableMenuBar();

  // Run update process
  m_updateProc = new QProcess();
  m_updateProc->setProcessChannelMode(QProcess::MergedChannels);
  ui->updateConsole->setProcess(m_updateProc);
  connect(m_updateProc, SIGNAL(finished(int, QProcess::ExitStatus)), SLOT(updateFinished(int, QProcess::ExitStatus)));
  m_updateProc->startCommand("sudo sh /home/kipr/updateMe.sh");
}
