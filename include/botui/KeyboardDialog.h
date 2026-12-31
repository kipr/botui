#ifndef KEYBOARDDIALOG_H
#define KEYBOARDDIALOG_H

#include "InputProviderWidget.h"

#include <QList>

class KeyButton;
class QHBoxLayout;
class QLineEdit;

class KeyboardDialog : public InputProviderWidget
{
Q_OBJECT
Q_PROPERTY(QString input READ input)
	
public:
	enum Mode
	{
		Normal,
		Password
	};

	KeyboardDialog(const QString& text, Mode mode = Normal, QWidget *parent = 0);
	~KeyboardDialog();
	
	void setInput(const QString &input);
	QString input() const;
	
private slots:
	void characterPressed();
	void shiftPressed();
	void layerPressed();
	void symbolsPressed();
	
private:
	enum Layer
	{
		Letters,
		Numbers,
		Symbols
	};

	KeyButton *addKey(QHBoxLayout *row, const QString &text, int width = 73);
	void showLayer(Layer layer);

	QLineEdit *m_display;
	QList<KeyButton *> m_characters;
	KeyButton *m_shift;
	KeyButton *m_symbols;
	KeyButton *m_layer;
	Layer m_currentLayer;
};

#endif // KEYBOARDDIALOG_H
