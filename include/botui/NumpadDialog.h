#ifndef NumpadDialog_H
#define NumpadDialog_H

#include "InputProviderWidget.h"

#include <limits>

class QFrame;
class QLabel;

class NumpadDialog : public InputProviderWidget
{
Q_OBJECT
public:
	enum InputType
	{
		Integer,
		Decimal
	};

	NumpadDialog(const QString& text,
					InputType type = Integer,
					const double& min = -std::numeric_limits<double>::max(),
					const double& max = std::numeric_limits<double>::max(),
					QWidget *parent = 0);
	NumpadDialog(const QString& text, QWidget *parent);
	~NumpadDialog();

	void setInput(const QString &input);
	QString input() const;

protected:
	void mousePressEvent(QMouseEvent *event) override;
	void mouseReleaseEvent(QMouseEvent *event) override;

private slots:
	void keyPressed();
	void okPressed();
	
private:
	void setValue(const QString &value);
	bool bounded() const;

	QFrame *m_sheet;
	QLabel *m_display;
	QLabel *m_error;
	QString m_value;
	bool m_fresh;
	bool m_scrimPressed;
	InputType m_type;
	double m_min;
	double m_max;
};

#endif // NumpadDialog_H
