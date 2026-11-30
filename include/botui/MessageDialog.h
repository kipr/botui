#ifndef _MESSAGEDIALOG_H_
#define _MESSAGEDIALOG_H_

#include <QDialog>

class QGridLayout;
class QHBoxLayout;
class QPushButton;
class QVBoxLayout;

// botui's one dialog: a title and text over a row of buttons, with optional
// tiles to choose from, or a spinner while something finishes. Show it with
// RootController::presentDialog().
class MessageDialog : public QDialog
{
Q_OBJECT
public:
	explicit MessageDialog(const QString &title, const QString &text = QString(), QWidget *parent = nullptr);

	// variant is the button's style, such as "primary" or "danger".
	QPushButton *addButton(const QString &text, QDialog::DialogCode result, const QString &variant = QString());
	QPushButton *addOption(const QString &iconName, const QString &title, const QString &description, const QString &variant = QString());
	void setBusy();

	QPushButton *clickedButton() const;

	static bool confirm(const QString &title, const QString &text, const QString &action, const QString &variant = QStringLiteral("primary"));
	static void inform(const QString &title, const QString &text);

public slots:
	void reject() override;

private:
	QVBoxLayout *m_layout;
	QHBoxLayout *m_titleRow;
	QGridLayout *m_options;
	QHBoxLayout *m_buttons;
	QPushButton *m_clicked;
	bool m_busy;
};

#endif
