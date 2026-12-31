#include "KeyButton.h"

KeyButton::KeyButton(const QString &text, QWidget *parent)
	: QPushButton(text, parent)
{
	setFocusPolicy(Qt::NoFocus);
	setAutoDefault(false);
}
