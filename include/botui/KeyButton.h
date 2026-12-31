#ifndef KEYBUTTON_H
#define KEYBUTTON_H

#include <QPushButton>

// A key on the on-screen keyboard or number pad. Keys never take focus, so
// the field being typed into keeps its cursor.
class KeyButton : public QPushButton
{
Q_OBJECT
public:
	explicit KeyButton(const QString &text, QWidget *parent = 0);
};

#endif // KEYBUTTON_H
