#include "KeyboardDialog.h"

#include "KeyButton.h"
#include "UiStandards.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <cstring>

namespace
{
const int keyHeight = 62;
const int wideKeyWidth = 112;

// The characters of the three rows that change with the layer. The third row
// is the same on Numbers and Symbols, as on a phone.
const char *const letters[] = { "qwertyuiop", "asdfghjkl", "zxcvbnm" };
const QString numbers[] = {
	QStringLiteral("1234567890"),
	QStringLiteral("-/:;()$&@"),
	QStringLiteral(".,?!'\"_")
};
const QString symbols[] = {
	QStringLiteral("[]{}#%^*+="),
	QStringLiteral("\\|~<>\u20AC\u00A3\u00A5\u2022"),
	QStringLiteral(".,?!'\"_")
};

// The key types its "character" property rather than its label, because a
// button label shows "&" only when it's written "&&".
void setCharacter(KeyButton *key, const QString &character)
{
	key->setProperty("character", character);
	key->setText(QString(character).replace('&', "&&"));
}
}

KeyboardDialog::KeyboardDialog(const QString& text, Mode mode, QWidget *parent)
	: InputProviderWidget(parent),
	  m_display(new QLineEdit(this)),
	  m_shift(nullptr),
	  m_symbols(nullptr),
	  m_layer(nullptr),
	  m_currentLayer(Letters)
{
	// The keyboard sits at the bottom of the screen; the rest of this widget
	// is see-through, so the screen shows dimmed above it.
	QVBoxLayout *layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->addStretch(1);

	QFrame *keyboard = new QFrame(this);
	keyboard->setObjectName("keyboard");
	layout->addWidget(keyboard);

	QVBoxLayout *rows = new QVBoxLayout(keyboard);
	rows->setContentsMargins(8, 10, 8, 8);
	rows->setSpacing(8);

	QHBoxLayout *top = new QHBoxLayout;
	top->setSpacing(8);
	QFrame *field = new QFrame(keyboard);
	field->setObjectName("keyboardField");
	field->setFixedHeight(keyHeight);
	QVBoxLayout *fieldLayout = new QVBoxLayout(field);
	fieldLayout->setContentsMargins(16, 4, 16, 4);
	fieldLayout->setSpacing(0);
	QLabel *label = new QLabel(text, field);
	fieldLayout->addWidget(label);
	fieldLayout->addWidget(m_display);
	if(mode == Password) m_display->setEchoMode(QLineEdit::Password);
	connect(m_display, &QLineEdit::returnPressed, this, &KeyboardDialog::accept);
	setFocusProxy(m_display);
	top->addWidget(field, 1);

	QPushButton *cancel = new QPushButton(UiStandards::cancelString(), keyboard);
	QPushButton *done = new QPushButton(tr("Done"), keyboard);
	done->setProperty("variant", "primary");
	UiStandards::setButtonIcon(done, "check");
	for(QPushButton *button : { cancel, done }) {
		button->setFocusPolicy(Qt::NoFocus);
		button->setAutoDefault(false);
		button->setFixedHeight(keyHeight);
		top->addWidget(button);
	}
	connect(cancel, &QPushButton::clicked, this, &KeyboardDialog::reject);
	connect(done, &QPushButton::clicked, this, &KeyboardDialog::accept);
	rows->addLayout(top);
	rows->addSpacing(4);

	QHBoxLayout *row[4];
	for(int i = 0; i < 4; ++i) {
		row[i] = new QHBoxLayout;
		row[i]->setSpacing(8);
	}

	m_shift = addKey(row[2], QString(), wideKeyWidth);
	m_shift->setProperty("fn", true);
	m_shift->setCheckable(true);
	m_shift->setAccessibleName(tr("Shift"));
	// Checked, the key is white, so its arrow turns black.
	QIcon shiftIcon(UiStandards::icon("arrow-up", Qt::white, 22));
	shiftIcon.addPixmap(UiStandards::icon("arrow-up", Qt::black, 22), QIcon::Normal, QIcon::On);
	m_shift->setIcon(shiftIcon);
	m_shift->setIconSize(QSize(22, 22));
	connect(m_shift, &QPushButton::clicked, this, &KeyboardDialog::shiftPressed);

	m_symbols = addKey(row[2], QString(), wideKeyWidth);
	m_symbols->setProperty("fn", true);
	connect(m_symbols, &QPushButton::clicked, this, &KeyboardDialog::symbolsPressed);

	for(int r = 0; r < 3; ++r) {
		const int count = int(strlen(letters[r]));
		for(int i = 0; i < count; ++i) {
			KeyButton *key = addKey(row[r], QString());
			connect(key, &QPushButton::clicked, this, &KeyboardDialog::characterPressed);
			m_characters.append(key);
		}
	}

	KeyButton *backspace = addKey(row[2], QString(), wideKeyWidth);
	backspace->setProperty("fn", true);
	backspace->setAccessibleName(tr("Backspace"));
	backspace->setIcon(UiStandards::icon("backspace", Qt::white, 24));
	backspace->setIconSize(QSize(24, 24));
	backspace->setAutoRepeat(true);
	connect(backspace, &QPushButton::clicked, m_display, &QLineEdit::backspace);

	m_layer = addKey(row[3], QString(), wideKeyWidth);
	m_layer->setProperty("fn", true);
	connect(m_layer, &QPushButton::clicked, this, &KeyboardDialog::layerPressed);
	KeyButton *space = addKey(row[3], tr("space"), 470);
	connect(space, &QPushButton::clicked, this, [this]() { m_display->insert(" "); });
	for(const QString &character : { QStringLiteral("-"), QStringLiteral(".") }) {
		KeyButton *key = addKey(row[3], QString());
		setCharacter(key, character);
		connect(key, &QPushButton::clicked, this, &KeyboardDialog::characterPressed);
	}

	for(int i = 0; i < 4; ++i) {
		row[i]->insertStretch(0, 1);
		row[i]->addStretch(1);
		rows->addLayout(row[i]);
	}

	showLayer(Letters);
}

KeyboardDialog::~KeyboardDialog()
{
}

void KeyboardDialog::setInput(const QString &input)
{
	m_display->setText(input);
}

QString KeyboardDialog::input() const
{
	return m_display->text();
}

void KeyboardDialog::characterPressed()
{
	KeyButton *key = qobject_cast<KeyButton *>(sender());
	m_display->insert(key->property("character").toString());
	if(m_shift->isChecked()) {
		m_shift->setChecked(false);
		shiftPressed();
	}
}

void KeyboardDialog::shiftPressed()
{
	showLayer(Letters);
}

void KeyboardDialog::layerPressed()
{
	m_shift->setChecked(false);
	showLayer(m_currentLayer == Letters ? Numbers : Letters);
}

void KeyboardDialog::symbolsPressed()
{
	showLayer(m_currentLayer == Symbols ? Numbers : Symbols);
}

KeyButton *KeyboardDialog::addKey(QHBoxLayout *row, const QString &text, int width)
{
	KeyButton *key = new KeyButton(text, this);
	key->setFixedSize(width, keyHeight);
	row->addWidget(key);
	return key;
}

void KeyboardDialog::showLayer(Layer layer)
{
	m_currentLayer = layer;
	const bool upper = m_shift->isChecked();
	int index = 0;
	for(int r = 0; r < 3; ++r) {
		const QString characters = layer == Letters ? QString::fromLatin1(letters[r])
			: layer == Numbers ? numbers[r] : symbols[r];
		const int count = int(strlen(letters[r]));
		for(int i = 0; i < count; ++i, ++index)
			setCharacter(m_characters[index], upper ? characters.at(i).toUpper() : QString(characters.at(i)));
	}
	m_shift->setVisible(layer == Letters);
	m_symbols->setVisible(layer != Letters);
	m_symbols->setText(layer == Symbols ? tr("123") : tr("#+="));
	m_layer->setText(layer == Letters ? tr("123") : tr("ABC"));
}
