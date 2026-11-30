#include "RootWindow.h"

#include <QDialog>
#include <QMouseEvent>
#include <QPalette>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QStyle>
#include <QStackedLayout>
#include <QStackedWidget>

RootWindow::RootWindow(QWidget *parent)
	: QWidget(parent),
	  m_pageStack(new QStackedWidget(this)),
	  m_dialogLayer(new QWidget(this)),
	  m_overlayLayer(new QWidget(this)),
	  m_overlayWidget(nullptr),
	  m_scrimPressed(false)
{
	QPalette contentPalette = palette();
	// Mark the normal window color as explicit so it cannot resolve to the
	// shell's black startup color through parent palette inheritance.
	contentPalette.setColor(QPalette::Window,
	                        contentPalette.color(QPalette::Window));

	setObjectName(QStringLiteral("rootWindow"));
	setAutoFillBackground(true);
	QPalette windowPalette = contentPalette;
	windowPalette.setColor(QPalette::Window, Qt::black);
	setPalette(windowPalette);

	// The black shell prevents an exposed frame during startup, but must not be
	// inherited by pages or input providers.
	m_pageStack->setPalette(contentPalette);
	m_pageStack->setAutoFillBackground(true);
	m_pageStack->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);

	// Transparent but for the style sheet's scrim, so the screen shows dimmed
	// around a dialog.
	m_dialogLayer->setObjectName(QStringLiteral("dialogLayer"));
	m_dialogLayer->installEventFilter(this);
	m_dialogLayer->hide();

	// Transparent but for the style sheet's scrim, like the dialog layer; the
	// keyboard and number pad cover only part of it.
	m_overlayLayer->setObjectName(QStringLiteral("inputOverlayLayer"));
	m_overlayLayer->setPalette(contentPalette);
	m_overlayLayer->hide();

	QStackedLayout *layers = new QStackedLayout(this);
	layers->setContentsMargins(0, 0, 0, 0);
	layers->setSizeConstraint(QLayout::SetNoConstraint);
	layers->setStackingMode(QStackedLayout::StackAll);
	layers->addWidget(m_pageStack);
	layers->addWidget(m_dialogLayer);
	layers->addWidget(m_overlayLayer);
}

QStackedWidget *RootWindow::pageStack() const
{
	return m_pageStack;
}

QWidget *RootWindow::dialogLayer() const
{
	return m_dialogLayer;
}

QWidget *RootWindow::overlayLayer() const
{
	return m_overlayLayer;
}

// The dialog leaves the layer when it's hidden or deleted, however that
// happens, so callers don't have to tell the window.
void RootWindow::showDialog(QWidget *dialog)
{
	if (!dialog || m_dialogs.contains(dialog))
		return;

	m_dialogs.append(dialog);
	dialog->installEventFilter(this);
	connect(dialog, &QObject::destroyed, this, [this, dialog]() {
		releaseDialog(dialog);
	});
	placeDialog(dialog);
	m_dialogLayer->show();
	m_dialogLayer->raise();
	dialog->show();
	dialog->raise();
	dialog->setFocus(Qt::OtherFocusReason);
}

void RootWindow::placeDialog(QWidget *dialog)
{
	const QRect area = m_dialogLayer->rect();
	// Dialogs from .ui files set their own size; the rest fit their contents.
	QSize size = dialog->testAttribute(Qt::WA_Resized)
		? dialog->size() : dialog->sizeHint();
	size = size.expandedTo(dialog->minimumSize()).boundedTo(dialog->maximumSize())
		.boundedTo(area.size());
	if (!dialog->testAttribute(Qt::WA_Resized) && dialog->hasHeightForWidth())
		size.setHeight(qMin(dialog->heightForWidth(size.width()), area.height()));
	dialog->setGeometry(QStyle::alignedRect(Qt::LeftToRight, Qt::AlignCenter, size, area));
}

void RootWindow::releaseDialog(QWidget *dialog)
{
	if (!m_dialogs.removeOne(dialog))
		return;
	if (m_dialogs.isEmpty()) {
		m_scrimPressed = false;
		m_dialogLayer->hide();
	}
}

bool RootWindow::eventFilter(QObject *watched, QEvent *event)
{
	if (watched == m_dialogLayer && !m_dialogs.isEmpty()
		&& (event->type() == QEvent::MouseButtonPress
			|| event->type() == QEvent::MouseButtonRelease)) {
		// Taps inside a dialog that nothing in it takes reach the layer too, so
		// only a press and release both outside the top dialog cancel it.
		QWidget *top = m_dialogs.last();
		const QPoint pos = static_cast<QMouseEvent *>(event)->position().toPoint();
		const bool outside = !top->geometry().contains(pos);
		if (event->type() == QEvent::MouseButtonPress) {
			m_scrimPressed = outside;
		} else if (m_scrimPressed && outside) {
			m_scrimPressed = false;
			if (QDialog *dialog = qobject_cast<QDialog *>(top))
				dialog->reject();
		}
		return outside;
	}

	if (event->type() == QEvent::Hide && watched != m_dialogLayer) {
		QWidget *dialog = static_cast<QWidget *>(watched);
		if (m_dialogs.contains(dialog)) {
			dialog->removeEventFilter(this);
			disconnect(dialog, nullptr, this, nullptr);
			releaseDialog(dialog);
		}
	}
	return QWidget::eventFilter(watched, event);
}

void RootWindow::showOverlay(QWidget *widget)
{
	if (!widget)
		return;

	m_overlayWidget = widget;
	widget->setGeometry(m_overlayLayer->rect());
	m_overlayLayer->show();
	m_overlayLayer->raise();
	widget->show();
	widget->raise();
	widget->setFocus(Qt::OtherFocusReason);
}

void RootWindow::hideOverlay(QWidget *widget)
{
	if (widget)
		widget->hide();

	if (!widget || widget == m_overlayWidget) {
		m_overlayWidget = nullptr;
		m_overlayLayer->hide();
	}
}

void RootWindow::resizeEvent(QResizeEvent *event)
{
	QWidget::resizeEvent(event);
	for (QWidget *dialog : m_dialogs)
		placeDialog(dialog);
	if (m_overlayWidget)
		m_overlayWidget->setGeometry(m_overlayLayer->rect());
}
