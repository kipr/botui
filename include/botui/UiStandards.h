#ifndef _UISTANDARDS_H_
#define _UISTANDARDS_H_

#include <QString>
#include <QStringList>
#include <QPixmap>

class QAbstractButton;
class QAbstractItemView;
class QButtonGroup;
class QColor;
class QFrame;
class QPushButton;
class QVariant;
class QWidget;

class UiStandards
{
public:
	enum TileShape
	{
		RowTile,
		ColumnTile
	};

	static QString homeString();
	static QString backString();
	static QString cancelString();
	static QString lockString();
	static QString stopString();

	static QPixmap icon(const QString &name, const QColor &color, int size);
	static void setButtonIcon(QPushButton *button, const QString &iconName, int size = 18);
	static void setStyleProperty(QWidget *widget, const char *name, const QVariant &value);
	static void setUpTile(QPushButton *tile, TileShape shape, const QString &iconName,
		const QString &title, const QString &description = QString());
	static QButtonGroup *setUpSegments(QFrame *frame, const QStringList &titles);
	static void setSegmentDetail(QAbstractButton *segment, const QString &detail, bool on = false);
	static void setEmptyText(QAbstractItemView *view, const QString &text);
	static void hideBlankInfoRows(QWidget *card);
};

#endif
