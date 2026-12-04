#ifndef DockToolBarH
#define DockToolBarH
//============================================================================
/// \file   DockToolBar.h
/// \brief  Toolbar dock areaa
//============================================================================

//============================================================================
//                                   INCLUDES
//============================================================================
#include <QPointer>
#include <QWidget>

#include "ads_globals.h"

QT_FORWARD_DECLARE_CLASS(QSplitter)
QT_FORWARD_DECLARE_CLASS(QToolBar)

namespace ads
{
class CDockAreaWidget;
class CDockContainerWidget;
class CDockManager;
class CFloatingDockContainer;

/**
 * This handles where the dragged toolbar will dock into
 */
struct ADS_EXPORT DockToolBarDropTarget
{
	QPointer<QWidget> Node;
	DockWidgetArea Side = InvalidDockWidgetArea;
	Qt::Orientation Orientation = Qt::Horizontal;
	QRect Preview;

	bool isValid() const
	{
		return Node && Side != InvalidDockWidgetArea;
	}
};


/**
 * The little handle with some dots
 */
class ADS_EXPORT CDockToolBarHandle : public QWidget
{
	Q_OBJECT

public:
	using Super = QWidget;

	CDockToolBarHandle(CDockAreaWidget* DockArea);

	void setOrientation(Qt::Orientation Orientation);
	Qt::Orientation orientation() const { return m_Orientation; }

	virtual QSize sizeHint() const override;
	virtual QSize minimumSizeHint() const override;

protected:
	virtual void paintEvent(QPaintEvent* Event) override;
	virtual void mousePressEvent(QMouseEvent* Event) override;
	virtual void mouseMoveEvent(QMouseEvent* Event) override;
	virtual void mouseReleaseEvent(QMouseEvent* Event) override;
	virtual void contextMenuEvent(QContextMenuEvent* Event) override;

private:
	void startDrag();

	CDockAreaWidget* m_DockArea;
	Qt::Orientation m_Orientation = Qt::Horizontal;
	QPoint m_PressPos;
	eDragState m_State = DraggingInactive;
	QPointer<CFloatingDockContainer> m_FloatingWidget;
};


/**
 * Indicator. 
 */
class ADS_EXPORT CDockToolBarDropIndicator : public QWidget
{
	Q_OBJECT

public:
	CDockToolBarDropIndicator(CDockManager* DockManager);

	static void showTarget(CDockManager* DockManager, const DockToolBarDropTarget& Target);
	static void hideTarget(CDockManager* DockManager);

protected:
	virtual void paintEvent(QPaintEvent* Event) override;
};


namespace internal
{
QToolBar* toolBarOf(const CDockAreaWidget* DockArea);

int toolBarThickness(QToolBar* ToolBar, Qt::Orientation Orientation);

ADS_EXPORT QSize floatingToolBarSize(CFloatingDockContainer* FloatingWidget);
int floatingToolBarMargin();

bool isToolBarArea(const QWidget* Widget);
bool isToolBarLine(const QSplitter* Splitter);
} // namespace internal
} // namespace ads

//---------------------------------------------------------------------------
#endif // DockToolBarH
