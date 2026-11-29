#include "MessageDialog.h"

#include "RootController.h"
#include "UiStandards.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPen>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

namespace
{
const int sheetWidth = 540;
const int busySheetWidth = 440;

class Spinner : public QWidget
{
public:
	explicit Spinner(QWidget *parent)
		: QWidget(parent),
		  m_angle(0)
	{
		setFixedSize(46, 46);
		QTimer *timer = new QTimer(this);
		connect(timer, &QTimer::timeout, this, [this]() {
			m_angle = (m_angle + 30) % 360;
			update();
		});
		timer->start(80);
	}

protected:
	// A style sheet can't color what a widget paints, so these are the theme's
	// line and accent colors.
	void paintEvent(QPaintEvent *) override
	{
		QPainter painter(this);
		painter.setRenderHint(QPainter::Antialiasing);
		const QRectF ring = QRectF(rect()).adjusted(2.5, 2.5, -2.5, -2.5);
		painter.setPen(QPen(QColor(0xD6DBE1), 5));
		painter.drawEllipse(ring);
		painter.setPen(QPen(QColor(0x1D4FCC), 5));
		painter.drawArc(ring, (90 - m_angle) * 16, -90 * 16);
	}

private:
	int m_angle;
};
}

MessageDialog::MessageDialog(const QString &title, const QString &text, QWidget *parent)
	: QDialog(parent),
	  m_layout(new QVBoxLayout(this)),
	  m_titleRow(new QHBoxLayout),
	  m_options(new QGridLayout),
	  m_buttons(new QHBoxLayout),
	  m_clicked(nullptr),
	  m_busy(false)
{
	setFixedWidth(sheetWidth);
	m_layout->setContentsMargins(24, 24, 24, 24);
	m_layout->setSpacing(14);

	QLabel *titleLabel = new QLabel(title, this);
	titleLabel->setProperty("role", "title");
	titleLabel->setWordWrap(true);
	m_titleRow->addWidget(titleLabel, 1);
	m_layout->addLayout(m_titleRow);

	QLabel *textLabel = new QLabel(text, this);
	textLabel->setProperty("role", "body");
	textLabel->setWordWrap(true);
	textLabel->setVisible(!text.isEmpty());
	m_layout->addWidget(textLabel);

	m_options->setSpacing(12);
	m_options->setColumnStretch(0, 1);
	m_options->setColumnStretch(1, 1);
	m_layout->addLayout(m_options);

	m_buttons->setSpacing(12);
	m_layout->addLayout(m_buttons);
}

QPushButton *MessageDialog::addButton(const QString &text, QDialog::DialogCode result, const QString &variant)
{
	QPushButton *button = new QPushButton(text, this);
	// There's no keyboard to press Enter with, and a default button draws differently.
	button->setAutoDefault(false);
	if (!variant.isEmpty())
		button->setProperty("variant", variant);
	m_buttons->addWidget(button, 1);
	connect(button, &QPushButton::clicked, this, [this, button, result]() {
		m_clicked = button;
		done(result);
	});
	return button;
}

QPushButton *MessageDialog::addOption(const QString &iconName, const QString &title, const QString &description, const QString &variant)
{
	QPushButton *option = new QPushButton(this);
	option->setAutoDefault(false);
	// QPushButton's own height fits one line of text; a tile grows to fit its labels.
	option->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
	if (!variant.isEmpty())
		option->setProperty("variant", variant);
	UiStandards::setUpTile(option, UiStandards::ColumnTile, iconName, title, description);
	const int index = m_options->count();
	m_options->addWidget(option, index / 2, index % 2);
	connect(option, &QPushButton::clicked, this, [this, option]() {
		m_clicked = option;
		accept();
	});
	return option;
}

// A busy dialog has no buttons; the code that opened it closes it with
// accept() when the work is done.
void MessageDialog::setBusy()
{
	if (m_busy)
		return;
	m_busy = true;
	setProperty("busy", true);
	setFixedWidth(busySheetWidth);
	m_layout->setContentsMargins(28, 28, 28, 28);
	m_titleRow->setSpacing(20);
	m_titleRow->insertWidget(0, new Spinner(this));
}

QPushButton *MessageDialog::clickedButton() const
{
	return m_clicked;
}

bool MessageDialog::confirm(const QString &title, const QString &text, const QString &action, const QString &variant)
{
	MessageDialog dialog(title, text);
	dialog.addButton(UiStandards::cancelString(), QDialog::Rejected);
	dialog.addButton(action, QDialog::Accepted, variant);
	return RootController::ref().presentDialog(&dialog) == QDialog::Accepted;
}

void MessageDialog::inform(const QString &title, const QString &text)
{
	MessageDialog dialog(title, text);
	dialog.addButton(tr("OK"), QDialog::Accepted, QStringLiteral("primary"));
	RootController::ref().presentDialog(&dialog);
}

// Tapping outside a dialog rejects it, but a busy one stays until its work ends.
void MessageDialog::reject()
{
	if (!m_busy)
		QDialog::reject();
}
