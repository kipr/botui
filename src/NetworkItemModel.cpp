#include "Options.h"

#ifdef NETWORK_ENABLED

#include "NetworkItemModel.h"
#include "NetworkManager.h"
#include "ListDelegate.h"
#include "UiStandards.h"

struct NetworkItem : QStandardItem
{
public:
	NetworkItem(const Network &network)
		: QStandardItem(network.ssid()),
		m_network(network)
	{
		setIcon(UiStandards::icon("wifi", QColor(0x1D4FCC), 24));
		setData(m_network.security() == Network::None ? QObject::tr("Open") : m_network.securityString(),
			ListDelegate::DetailRole);
	}
	
	const Network &network() const
	{
		return m_network;
	}
	
private:
	Network m_network;
};

NetworkItemModel::NetworkItemModel(QObject *parent)
	: QStandardItemModel(parent)
{
}

NetworkItemModel::~NetworkItemModel()
{
}

Network NetworkItemModel::indexToNetwork(const QModelIndex &index) const
{
	QStandardItem *item = itemFromIndex(index);
	if(!item) return Network();
	NetworkItem *networkItem = dynamic_cast<NetworkItem *>(item);
	if(!networkItem) return Network();
	return networkItem->network();
}

void NetworkItemModel::setNetworks(const NetworkList &networks)
{
	clear();
	foreach(const Network &network, networks) addNetwork(network);
}

void NetworkItemModel::addNetwork(const Network &network)
{
	appendRow(new NetworkItem(network));
}

void NetworkItemModel::removeNetwork(const Network &network)
{
	for(int i = 0; i < rowCount(); ++i) {
		NetworkItem *networkItem = dynamic_cast<NetworkItem *>(item(i));
		if(network == networkItem->network()) qDeleteAll(takeRow(i));
	}
}

#endif