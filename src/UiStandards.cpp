#include "UiStandards.h"

#include <QObject>
#include <QAbstractItemView>
#include <QBoxLayout>
#include <QButtonGroup>
#include <QColor>
#include <QFile>
#include <QFrame>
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

// botui's own icons, for things Font Awesome has none for, are found first.
// The icons are black; painting the color with SourceIn keeps only their shape.
QPixmap UiStandards::icon(const QString &name, const QColor &color, int size)
{
	const QString own = ":/icons/botui/" + name + ".svg";
	QPixmap pixmap = QIcon(QFile::exists(own) ? own
		: ":/icons/fontawesome/solid/icons/fontawesome/solid/" + name + ".svg")
		.pixmap(QSize(size, size));
	QPainter painter(&pixmap);
	painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
	painter.fillRect(pixmap.rect(), color);
	return pixmap;
}

// The icon takes the button's text color: white on a filled variant, red on
// destructive, otherwise ink, and gray like the text when it's disabled. It's
// padded on the right because QPushButton puts no gap before the text.
void UiStandards::setButtonIcon(QPushButton *button, const QString &iconName, int size)
{
	const QString variant = button->property("variant").toString();
	const QColor color = variant.isEmpty() ? QColor(0x07090B)
		: variant == "destructive" ? QColor(0xC42323) : QColor(Qt::white);
	const int gap = button->text().isEmpty() ? 0 : 10;
	auto padded = [&](const QColor &iconColor) {
		const QPixmap icon = UiStandards::icon(iconName, iconColor, size);
		QPixmap pixmap(icon.width() + gap, icon.height());
		pixmap.fill(Qt::transparent);
		QPainter(&pixmap).drawPixmap(0, 0, icon);
		return pixmap;
	};
	const QPixmap normal = padded(color);
	QIcon icon(normal);
	icon.addPixmap(padded(QColor(0x5F6873)), QIcon::Disabled);
	button->setIcon(icon);
	button->setIconSize(normal.size());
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
// tile gets a white icon, and a destructive one a red icon.
void UiStandards::setUpTile(QPushButton *tile, TileShape shape, const QString &iconName,
	const QString &title, const QString &description)
{
	const QString variant = tile->property("variant").toString();
	const QColor iconColor = variant.isEmpty() ? QColor(0x1D4FCC)
		: variant == "destructive" ? QColor(0xC42323) : QColor(Qt::white);
	// A big column tile is one of a screen's few main choices, which fill it,
	// so its content is larger and centered.
	const bool big = tile->property("big").toBool();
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
		icon->setPixmap(UiStandards::icon(iconName, iconColor, big ? 52 : 30));
		layout = new QVBoxLayout(tile);
		layout->setContentsMargins(big ? 28 : 16, 16, big ? 28 : 16, 16);
		layout->setSpacing(4);
		if (big)
			layout->addStretch(1);
		layout->addWidget(icon, 0, Qt::AlignLeft);
		if (!big)
			layout->addStretch(1);
		layout->addSpacing(big ? 14 : 6);
		text = layout;
	}
	text->addWidget(titleLabel);
	if (descriptionLabel)
		text->addWidget(descriptionLabel);
	if (shape == ColumnTile && big)
		layout->addStretch(1);

	const QList<QLabel *> labels = tile->findChildren<QLabel *>();
	for (QLabel *label : labels)
		label->setAttribute(Qt::WA_TransparentForMouseEvents);
	tile->setAccessibleName(title);
}

// A segmented control is a row of choices in a frame, one of them selected,
// such as which motor port to drive. Each choice's title and the detail
// beside it are labels, like a tile's, so the detail can be smaller. Their
// colors depend on whether the choice is checked, which style sheet rules can
// only test on the labels themselves, so the choice's "selected" property
// follows it.
QButtonGroup *UiStandards::setUpSegments(QFrame *frame, const QStringList &titles)
{
	frame->setProperty("role", "segmented");
	QHBoxLayout *layout = new QHBoxLayout(frame);
	layout->setContentsMargins(5, 5, 5, 5);
	layout->setSpacing(8);
	QButtonGroup *group = new QButtonGroup(frame);
	for (int i = 0; i < titles.size(); ++i) {
		QPushButton *segment = new QPushButton(frame);
		segment->setCheckable(true);
		segment->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
		segment->setAccessibleName(titles[i]);
		QHBoxLayout *text = new QHBoxLayout(segment);
		text->setContentsMargins(8, 0, 8, 0);
		text->setSpacing(8);
		text->addStretch(1);
		QLabel *title = new QLabel(titles[i], segment);
		QLabel *detail = new QLabel(segment);
		detail->setObjectName("detail");
		detail->setProperty("role", "detail");
		detail->hide();
		for (QLabel *label : { title, detail }) {
			label->setAttribute(Qt::WA_TransparentForMouseEvents);
			text->addWidget(label);
		}
		text->addStretch(1);
		QObject::connect(segment, &QPushButton::toggled, segment, [segment](bool checked) {
			setStyleProperty(segment, "selected", checked);
		});
		layout->addWidget(segment);
		group->addButton(segment, i);
	}
	group->button(0)->setChecked(true);
	return group;
}

void UiStandards::setSegmentDetail(QAbstractButton *segment, const QString &detail, bool on)
{
	QLabel *label = segment->findChild<QLabel *>("detail");
	label->setText(detail);
	label->setVisible(!detail.isEmpty());
	setStyleProperty(label, "on", on);
}

// The text sits in the list's viewport, where the list draws its items, and
// shows while it has none. Call it after the list's model is set.
void UiStandards::setEmptyText(QAbstractItemView *view, const QString &text)
{
	QLabel *label = new QLabel(text, view->viewport());
	label->setProperty("role", "empty");
	label->setAlignment(Qt::AlignCenter);
	label->setWordWrap(true);
	label->setAttribute(Qt::WA_TransparentForMouseEvents);
	QVBoxLayout *layout = new QVBoxLayout(view->viewport());
	layout->setContentsMargins(32, 24, 32, 24);
	layout->addWidget(label);

	const auto update = [view, label]() {
		label->setVisible(view->model()->rowCount(view->rootIndex()) == 0);
	};
	QAbstractItemModel *model = view->model();
	QObject::connect(model, &QAbstractItemModel::rowsInserted, label, update);
	QObject::connect(model, &QAbstractItemModel::rowsRemoved, label, update);
	QObject::connect(model, &QAbstractItemModel::modelReset, label, update);
	QObject::connect(model, &QAbstractItemModel::layoutChanged, label, update);
	update();
}

// A key with nothing beside it, such as the password while Wi-Fi is off,
// reads like a fault, so its row hides until it has a value.
void UiStandards::hideBlankInfoRows(QWidget *card)
{
	for (QFrame *row : card->findChildren<QFrame *>()) {
		if (row->property("role").toString() != "info")
			continue;
		for (QLabel *value : row->findChildren<QLabel *>()) {
			if (value->property("role").toString() == "value")
				row->setVisible(!value->text().trimmed().isEmpty());
		}
	}
}
