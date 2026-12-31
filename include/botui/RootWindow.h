#ifndef ROOTWINDOW_H
#define ROOTWINDOW_H

#include <QList>
#include <QWidget>

class QStackedWidget;
class QResizeEvent;

class RootWindow : public QWidget
{
Q_OBJECT
public:
	explicit RootWindow(QWidget *parent = nullptr);

	QStackedWidget *pageStack() const;
	QWidget *dialogLayer() const;
	QWidget *overlayLayer() const;

	void showDialog(QWidget *dialog);

	void showOverlay(QWidget *widget);
	void hideOverlay(QWidget *widget);

	bool eventFilter(QObject *watched, QEvent *event) override;

protected:
	void resizeEvent(QResizeEvent *event) override;

private:
	void placeDialog(QWidget *dialog);
	void releaseDialog(QWidget *dialog);

	QStackedWidget *m_pageStack;
	QWidget *m_dialogLayer;
	QWidget *m_overlayLayer;
	QWidget *m_overlayWidget;
	QList<QWidget *> m_dialogs;
	bool m_scrimPressed;
};

#endif // ROOTWINDOW_H
