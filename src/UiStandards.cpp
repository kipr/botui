#include "UiStandards.h"

#include <QObject>
#include <QColor>
#include <QIcon>
#include <QPainter>
#include <QStyle>
#include <QVariant>
#include <QWidget>

QString UiStandards::homeString()
{
	return QObject::tr("Home");
}

QString UiStandards::backString()
{
	return QObject::tr("Back");
}

QString UiStandards::cancelString()
{
	return QObject::tr("Cancel");
}

QString UiStandards::lockString()
{
	return QObject::tr("Lock Screen");
}
QString UiStandards::stopString()
{
        return QObject::tr("STOP!!");
}

// The Font Awesome icons are black; painting the color with SourceIn keeps
// only their shape.
QPixmap UiStandards::icon(const QString &name, const QColor &color, int size)
{
	QPixmap pixmap = QIcon(":/icons/fontawesome/solid/icons/fontawesome/solid/" + name + ".svg")
		.pixmap(QSize(size, size));
	QPainter painter(&pixmap);
	painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
	painter.fillRect(pixmap.rect(), color);
	return pixmap;
}

// Style sheet rules that test a dynamic property aren't reapplied when the
// property changes, so the widget and the labels inside it are polished again.
void UiStandards::setStyleProperty(QWidget *widget, const char *name, const QVariant &value)
{
	if (widget->property(name) == value)
		return;
	widget->setProperty(name, value);
	QList<QWidget *> widgets = widget->findChildren<QWidget *>();
	widgets.prepend(widget);
	for (QWidget *w : widgets) {
		w->style()->unpolish(w);
		w->style()->polish(w);
	}
}
