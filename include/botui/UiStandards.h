#ifndef _UISTANDARDS_H_
#define _UISTANDARDS_H_

#include <QString>
#include <QPixmap>

class QColor;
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
	static void setStyleProperty(QWidget *widget, const char *name, const QVariant &value);
	static void setUpTile(QPushButton *tile, TileShape shape, const QString &iconName,
		const QString &title, const QString &description = QString());
};

#endif
