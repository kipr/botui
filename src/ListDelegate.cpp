#include "ListDelegate.h"

#include "UiStandards.h"

#include <QApplication>
#include <QPainter>

namespace
{
const int rowHeight = 68;
const int padding = 20;
const int iconSize = 24;
const int chevronSize = 20;
const QColor detailColor(0x3B434E);
}

ListDelegate::ListDelegate(QObject *parent)
	: QStyledItemDelegate(parent)
{
}

void ListDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
	QStyleOptionViewItem opt(option);
	initStyleOption(&opt, index);
	const QString title = opt.text;
	const QIcon icon = opt.icon;
	opt.text.clear();
	opt.icon = QIcon();
	const QWidget *widget = opt.widget;
	QStyle *style = widget ? widget->style() : QApplication::style();
	style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, widget);

	painter->save();
	QRect rect = opt.rect.adjusted(padding, 0, -padding, 0);
	if (!icon.isNull()) {
		const QRect iconRect(rect.left(), rect.center().y() - iconSize / 2, iconSize, iconSize);
		icon.paint(painter, iconRect);
		rect.setLeft(iconRect.right() + 1 + 16);
	}
	if (index.model()->hasChildren(index)) {
		static const QPixmap chevron = UiStandards::icon("chevron-right", detailColor, chevronSize);
		painter->drawPixmap(rect.right() + 1 - chevronSize, rect.center().y() - chevronSize / 2, chevron);
		rect.setRight(rect.right() - chevronSize - 16);
	}

	QFont titleFont = opt.font;
	titleFont.setPixelSize(21);
	titleFont.setBold(true);
	QFont detailFont = opt.font;
	detailFont.setPixelSize(16);
	const QFontMetrics titleMetrics(titleFont);
	const QFontMetrics detailMetrics(detailFont);

	const QString detail = index.data(DetailRole).toString();
	const int gap = 3;
	const int height = titleMetrics.height() + (detail.isEmpty() ? 0 : gap + detailMetrics.height());
	int y = rect.center().y() - height / 2 + 1;

	painter->setFont(titleFont);
	painter->setPen(opt.palette.color(QPalette::Text));
	painter->drawText(QRect(rect.left(), y, rect.width(), titleMetrics.height()), Qt::AlignLeft | Qt::AlignVCenter,
		titleMetrics.elidedText(title, Qt::ElideRight, rect.width()));
	if (!detail.isEmpty()) {
		y += titleMetrics.height() + gap;
		painter->setFont(detailFont);
		painter->setPen(detailColor);
		painter->drawText(QRect(rect.left(), y, rect.width(), detailMetrics.height()), Qt::AlignLeft | Qt::AlignVCenter,
			detailMetrics.elidedText(detail, Qt::ElideRight, rect.width()));
	}
	painter->restore();
}

QSize ListDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
	Q_UNUSED(option);
	Q_UNUSED(index);
	return QSize(0, rowHeight);
}
