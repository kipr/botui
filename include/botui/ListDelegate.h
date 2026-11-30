#ifndef _LISTDELEGATE_H_
#define _LISTDELEGATE_H_

#include <QStyledItemDelegate>

// Draws a row of one of botui's lists: an optional icon, the item's text in
// bold, and an optional detail line under it. The row's background and
// selection come from the style sheet's QListView::item rules.
class ListDelegate : public QStyledItemDelegate
{
public:
	enum Role
	{
		DetailRole = Qt::UserRole + 100
	};

	explicit ListDelegate(QObject *parent = nullptr);

	void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
	QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
};

#endif
