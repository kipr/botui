#include "Options.h"

#ifdef NETWORK_ENABLED

#include "ManageNetworksWidget.h"

#include "ui_ManageNetworks.h"

#include "NetworkManager.h"
#include "NetworkItemModel.h"
#include "ListDelegate.h"
#include "UiStandards.h"
#include "MessageDialog.h"

#include <QItemSelectionModel>

ManageNetworksWidget::ManageNetworksWidget(Device *device, QWidget *parent)
	: StandardWidget(device, parent),
	ui(new Ui::ManageNetworks),
	m_device(device),
	m_model(new NetworkItemModel(this))
{
	ui->setupUi(this);
	performStandardSetup(tr("Saved networks"));
	UiStandards::setButtonIcon(ui->forget, "trash-alt");
	
	m_model->connect(&NetworkManager::ref(),
		SIGNAL(networkAdded(Network)),
		SLOT(addNetwork(Network)));
	
	m_model->connect(&NetworkManager::ref(),
		SIGNAL(networkForgotten(Network)),
		SLOT(removeNetwork(Network)));
	
	ui->networks->setItemDelegate(new ListDelegate(this));
	ui->networks->setModel(m_model);
	
	m_model->setNetworks(NetworkManager::ref().networks());
	UiStandards::setEmptyText(ui->networks, tr("No saved networks. Networks the Wombat joins are saved here."));
	
	connect(ui->forget, SIGNAL(clicked()), SLOT(forget()));
	connect(ui->networks->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this]() {
		ui->forget->setEnabled(ui->networks->selectionModel()->hasSelection());
	});
	ui->forget->setEnabled(false);
}

ManageNetworksWidget::~ManageNetworksWidget()
{
	delete ui;
}

void ManageNetworksWidget::forget()
{
	QItemSelectionModel *selectionModel = ui->networks->selectionModel();
	QItemSelection selection = selectionModel->selection();
	if(selection.indexes().size() != 1) return;
	
	const Network network = m_model->indexToNetwork(selection.indexes()[0]);
	if(!MessageDialog::confirm(tr("Forget %1?").arg(network.ssid()),
		tr("The Wombat won't join it again until you choose it in Join a network."),
		tr("Forget"), QStringLiteral("danger"))) return;
	NetworkManager::ref().forgetNetwork(network);
}

#endif