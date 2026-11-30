#include "NumpadDialog.h"

#include "KeyButton.h"
#include "UiStandards.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QRegularExpression>
#include <QVBoxLayout>

namespace
{
const int maxDigits = 7;
const QString signKey = QStringLiteral("±");
}

NumpadDialog::NumpadDialog(const QString& text, InputType type, const double& min, const double& max, QWidget *parent)
	: InputProviderWidget(parent),
	  m_sheet(new QFrame(this)),
	  m_display(new QLabel(m_sheet)),
	  m_error(new QLabel(m_sheet)),
	  m_fresh(true),
	  m_scrimPressed(false),
	  m_type(type),
	  m_min(min),
	  m_max(max)
{
	// The number pad is a sheet in the middle of the screen; the rest of this
	// widget is see-through, so the screen shows dimmed around it.
	QVBoxLayout *layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->addWidget(m_sheet, 0, Qt::AlignCenter);

	m_sheet->setObjectName("numpad");
	m_sheet->setFixedSize(640, 420);
	QHBoxLayout *columns = new QHBoxLayout(m_sheet);
	columns->setContentsMargins(20, 20, 20, 20);
	columns->setSpacing(20);

	QVBoxLayout *left = new QVBoxLayout;
	left->setSpacing(10);
	QLabel *title = new QLabel(text, m_sheet);
	title->setProperty("role", "title");
	title->setWordWrap(true);
	title->setVisible(!text.isEmpty());
	left->addWidget(title);
	QLabel *range = new QLabel(tr("%1 to %2").arg(m_min).arg(m_max), m_sheet);
	range->setProperty("role", "body");
	range->setVisible(bounded());
	left->addWidget(range);
	left->addSpacing(6);
	m_display->setObjectName("numpadDisplay");
	m_display->setFixedHeight(84);
	m_display->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	left->addWidget(m_display);
	m_error->setProperty("role", "error");
	m_error->setWordWrap(true);
	left->addWidget(m_error);
	left->addStretch(1);

	QPushButton *ok = new QPushButton(tr("OK"), m_sheet);
	ok->setProperty("variant", "primary");
	UiStandards::setButtonIcon(ok, "check");
	QPushButton *cancel = new QPushButton(UiStandards::cancelString(), m_sheet);
	for(QPushButton *button : { ok, cancel }) {
		button->setFocusPolicy(Qt::NoFocus);
		button->setAutoDefault(false);
		left->addWidget(button);
	}
	connect(ok, &QPushButton::clicked, this, &NumpadDialog::okPressed);
	connect(cancel, &QPushButton::clicked, this, &NumpadDialog::reject);

	QWidget *leftColumn = new QWidget(m_sheet);
	leftColumn->setFixedWidth(250);
	leftColumn->setLayout(left);
	left->setContentsMargins(0, 0, 0, 0);
	columns->addWidget(leftColumn);

	QGridLayout *keys = new QGridLayout;
	keys->setSpacing(8);
	// A decimal pad needs a point more than a sign; nothing that asks for
	// decimals takes negative numbers.
	const QString corner = type == Decimal ? QStringLiteral(".") : signKey;
	const QString labels[] = {
		"7", "8", "9", "4", "5", "6", "1", "2", "3", corner, "0", QString()
	};
	for(int i = 0; i < 12; ++i) {
		KeyButton *key = new KeyButton(labels[i], m_sheet);
		key->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
		if(i == 11) {
			key->setAccessibleName(tr("Backspace"));
			key->setIcon(UiStandards::icon("backspace", QColor(0x07090B), 26));
			key->setIconSize(QSize(26, 26));
			key->setAutoRepeat(true);
		}
		if(labels[i] == signKey) {
			key->setAccessibleName(tr("Plus or minus"));
			key->setEnabled(m_min < 0);
		}
		connect(key, &QPushButton::clicked, this, &NumpadDialog::keyPressed);
		keys->addWidget(key, i / 3, i % 3);
	}
	columns->addLayout(keys, 1);
}

NumpadDialog::NumpadDialog(const QString& text, QWidget *parent)
	: NumpadDialog(text, Integer,
		-std::numeric_limits<double>::max(),
		std::numeric_limits<double>::max(), parent)
{
}

NumpadDialog::~NumpadDialog()
{
}

// The first key replaces the value the pad opened with.
void NumpadDialog::setInput(const QString &input)
{
	m_fresh = true;
	m_error->clear();
	setValue(input);
}

QString NumpadDialog::input() const
{
	return m_value;
}

void NumpadDialog::keyPressed()
{
	KeyButton *key = qobject_cast<KeyButton *>(sender());
	const QString text = key->text();
	QString value = m_fresh ? QString() : m_value;
	m_fresh = false;
	m_error->clear();

	if(text.isEmpty()) {
		value.chop(1);
	} else if(text == signKey) {
		value = value.startsWith('-') ? value.mid(1) : '-' + value;
	} else if(text == ".") {
		if(!value.contains('.')) value += value.isEmpty() || value == "-" ? "0." : ".";
	} else if(value.count(QRegularExpression("[0-9]")) < maxDigits) {
		if(value == "0") value.clear();
		else if(value == "-0") value = "-";
		value += text;
	}
	setValue(value);
}

void NumpadDialog::okPressed()
{
	bool ok = false;
	const double number = (m_value.isEmpty() ? QStringLiteral("0") : m_value).toDouble(&ok);
	if(!ok || number < m_min || number > m_max) {
		m_error->setText(bounded()
			? tr("Enter a number from %1 to %2.").arg(m_min).arg(m_max)
			: tr("Enter a number."));
		return;
	}
	setValue(m_type == Integer ? QString::number(qint64(number)) : QString::number(number));
	accept();
}

// A tap outside the sheet cancels, like a tap outside a dialog.
void NumpadDialog::mousePressEvent(QMouseEvent *event)
{
	m_scrimPressed = !m_sheet->geometry().contains(event->position().toPoint());
}

void NumpadDialog::mouseReleaseEvent(QMouseEvent *event)
{
	if(m_scrimPressed && !m_sheet->geometry().contains(event->position().toPoint()))
		reject();
	m_scrimPressed = false;
}

// The display shows a real minus sign, which reads better than a hyphen at
// this size.
void NumpadDialog::setValue(const QString &value)
{
	m_value = value;
	QString shown = value.isEmpty() ? QStringLiteral("0") : value;
	m_display->setText(shown.replace('-', QChar(0x2212)));
}

bool NumpadDialog::bounded() const
{
	return m_min > -std::numeric_limits<double>::max() && m_max < std::numeric_limits<double>::max();
}
