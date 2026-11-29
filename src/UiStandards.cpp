#include "UiStandards.h"

#include <QObject>
#include <QBoxLayout>
#include <QColor>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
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

// The tile's text and icon are labels inside the button, so the icon can be
// larger than the text and sit apart from it, and a description can sit under
// the title. A row tile's icon is centered in a fixed width so the text of
// tiles above each other lines up. Set the button's variant first: a filled
// tile gets a white icon.
void UiStandards::setUpTile(QPushButton *tile, TileShape shape, const QString &iconName,
	const QString &title, const QString &description)
{
	const bool filled = !tile->property("variant").toString().isEmpty();
	const QColor iconColor = filled ? QColor(Qt::white) : QColor(0x1D4FCC);
	tile->setProperty("tile", shape == RowTile ? "row" : "column");

	QLabel *icon = new QLabel(tile);
	QLabel *titleLabel = new QLabel(title, tile);
	titleLabel->setProperty("role", "title");
	titleLabel->setWordWrap(true);
	QLabel *descriptionLabel = nullptr;
	if (!description.isEmpty()) {
		descriptionLabel = new QLabel(description, tile);
		descriptionLabel->setProperty("role", "description");
		descriptionLabel->setWordWrap(true);
	}

	QBoxLayout *layout;
	QBoxLayout *text;
	if (shape == RowTile) {
		icon->setPixmap(UiStandards::icon(iconName, iconColor, 42));
		icon->setFixedWidth(42);
		icon->setAlignment(Qt::AlignCenter);
		layout = new QHBoxLayout(tile);
		layout->setContentsMargins(28, 0, 28, 0);
		layout->setSpacing(22);
		layout->addWidget(icon);
		text = new QVBoxLayout;
		text->setSpacing(4);
		layout->addLayout(text, 1);
	} else {
		icon->setPixmap(UiStandards::icon(iconName, iconColor, 30));
		layout = new QVBoxLayout(tile);
		layout->setContentsMargins(16, 16, 16, 16);
		layout->setSpacing(4);
		layout->addWidget(icon, 0, Qt::AlignLeft);
		layout->addStretch(1);
		layout->addSpacing(6);
		text = layout;
	}
	text->addWidget(titleLabel);
	if (descriptionLabel)
		text->addWidget(descriptionLabel);

	const QList<QLabel *> labels = tile->findChildren<QLabel *>();
	for (QLabel *label : labels)
		label->setAttribute(Qt::WA_TransparentForMouseEvents);
	tile->setAccessibleName(title);
}
