//============================================================================
/// \file   DockToolBar.cpp
/// \brief  Toolbar dock areas
//============================================================================

//============================================================================
//                                   INCLUDES
//============================================================================
#include "DockToolBar.h"

#include <QContextMenuEvent>
#include <QLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QSplitter>
#include <QStyleOptionToolBar>
#include <QToolBar>

#include "DockAreaWidget.h"
#include "DockContainerWidget.h"
#include "DockManager.h"
#include "DockWidget.h"
#include "FloatingDockContainer.h"

namespace ads
{
//============================================================================
CDockToolBarHandle::CDockToolBarHandle(CDockAreaWidget* DockArea) :
	QWidget(DockArea),
	m_DockArea(DockArea)
{
	setObjectName("dockToolBarHandle");
	setCursor(Qt::SizeAllCursor);
	setOrientation(Qt::Horizontal);
}


//============================================================================
void CDockToolBarHandle::setOrientation(Qt::Orientation Orientation)
{
	m_Orientation = Orientation;

	if (Orientation == Qt::Horizontal)
	{
		setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
	}
	else
	{
		setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
	}
	
	updateGeometry();
	update();
}


//============================================================================
QSize CDockToolBarHandle::sizeHint() const
{
	const int Extent = style()->pixelMetric(QStyle::PM_ToolBarHandleExtent, nullptr, this);
	return (m_Orientation == Qt::Horizontal) ? QSize(Extent, 0) : QSize(0, Extent);
}


//============================================================================
QSize CDockToolBarHandle::minimumSizeHint() const
{
	return sizeHint();
}


//============================================================================
void CDockToolBarHandle::paintEvent(QPaintEvent* Event)
{
	Q_UNUSED(Event);
	
	QPainter Painter(this);
	QStyleOptionToolBar Option;
	
	Option.initFrom(this);
	Option.features = QStyleOptionToolBar::Movable;
	
	if (m_Orientation == Qt::Horizontal)
	{
		Option.state |= QStyle::State_Horizontal;
	}
	else
	{
		Option.state &= ~QStyle::State_Horizontal;
	}
	
	style()->drawPrimitive(QStyle::PE_IndicatorToolBarHandle, &Option, &Painter, this);
}


//============================================================================
void CDockToolBarHandle::mousePressEvent(QMouseEvent* Event)
{
	if (Event->button() != Qt::LeftButton)
	{
		Super::mousePressEvent(Event);
		return;
	}

	Event->accept();
	m_PressPos = Event->pos();
	m_State = DraggingMousePressed;
}


//============================================================================
void CDockToolBarHandle::mouseMoveEvent(QMouseEvent* Event)
{
	if (!(Event->buttons() & Qt::LeftButton))
	{
		m_State = DraggingInactive;
		Super::mouseMoveEvent(Event);
		return;
	}

	Event->accept();
	if (m_State == DraggingFloatingWidget)
	{
		if (m_FloatingWidget)
		{
			m_FloatingWidget->moveFloating();
		}
		return;
	}

	if (m_State != DraggingMousePressed)
	{
		return;
	}

	if ((Event->pos() - m_PressPos).manhattanLength() >= CDockManager::startDragDistance())
	{
		startDrag();
	}
}


//============================================================================
void CDockToolBarHandle::mouseReleaseEvent(QMouseEvent* Event)
{
	if (Event->button() != Qt::LeftButton)
	{
		Super::mouseReleaseEvent(Event);
		return;
	}

	Event->accept();
	auto State = m_State;
	m_State = DraggingInactive;
	if (State == DraggingFloatingWidget && m_FloatingWidget)
	{
		m_FloatingWidget->finishDragging();
	}
	m_FloatingWidget = nullptr;
}


//============================================================================
void CDockToolBarHandle::contextMenuEvent(QContextMenuEvent* Event)
{
	QToolBar* ToolBar = internal::toolBarOf(m_DockArea);
	if (ToolBar && ToolBar->contextMenuPolicy() == Qt::CustomContextMenu)
	{
		Event->accept();
		Q_EMIT ToolBar->customContextMenuRequested(ToolBar->mapFromGlobal(Event->globalPos()));
		return;
	}
	
	Event->ignore();
}


//============================================================================
static void lockWindowSize(QWidget* Window, const QSize& Size)
{
	Window->setFixedSize(Size);
}


static void unlockWindowSize(QWidget* Window)
{
	if (Window)
	{
		Window->setMinimumSize(0, 0);
		Window->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
	}
}


//============================================================================
void CDockToolBarHandle::startDrag()
{
	m_State = DraggingInactive;
	if (!m_DockArea->features().testFlag(CDockWidget::DockWidgetFloatable))
	{
		return;
	}

	CDockContainerWidget* Container = m_DockArea->dockContainer();
	if (!Container)
	{
		return;
	}

	QPoint GlobalPressPos = mapToGlobal(m_PressPos);

	if (Container->isFloating())
	{
		CFloatingDockContainer* FloatingWidget = Container->floatingWidget();
		if (!FloatingWidget)
		{
			return;
		}

		// hack
		if (internal::isWayland())
		{
			QPointer<CFloatingDockContainer> Guard(FloatingWidget);
			lockWindowSize(FloatingWidget, FloatingWidget->size());
			CFloatingDockContainer::startPlatformDrag(FloatingWidget, GlobalPressPos, this);
			unlockWindowSize(Guard);
			return;
		}

		m_FloatingWidget = FloatingWidget;
		m_State = DraggingFloatingWidget;
		FloatingWidget->startDragging(mapTo(FloatingWidget, m_PressPos), FloatingWidget->size(), this);
		return;
	}


	QPoint AreaPos = mapTo(m_DockArea, m_PressPos);
	
	auto FloatingWidget = new CFloatingDockContainer(m_DockArea);
	const QSize Size = internal::floatingToolBarSize(FloatingWidget);
	QSize Frame = Size - m_DockArea->toolBarSizeHint();
	QPoint Offset = AreaPos + QPoint(Frame.width() / 2, Frame.height() / 2);
	Offset.setX(qBound(0, Offset.x(), Size.width() - 1));
	Offset.setY(qBound(0, Offset.y(), Size.height() - 1));
	
	// hack
	if (internal::isWayland())
	{
		QPointer<CFloatingDockContainer> Guard(FloatingWidget);
		lockWindowSize(FloatingWidget, Size);
		CFloatingDockContainer::startPlatformDragForFloatingWidget(FloatingWidget, Offset, Size,
			GlobalPressPos, this);
		unlockWindowSize(Guard);
		return;
	}

	m_FloatingWidget = FloatingWidget;
	m_State = DraggingFloatingWidget;
	FloatingWidget->startFloating(Offset, Size, DraggingFloatingWidget, this);
}


//============================================================================
CDockToolBarDropIndicator::CDockToolBarDropIndicator(CDockManager* DockManager) :
	QWidget(DockManager)
{
	setObjectName("dockToolBarDropIndicator");
	setAttribute(Qt::WA_TransparentForMouseEvents);
	hide();
}


//============================================================================
void CDockToolBarDropIndicator::showTarget(CDockManager* DockManager, const DockToolBarDropTarget& Target)
{
	if (!DockManager)
	{
		return;
	}

	auto Indicator = DockManager->findChild<CDockToolBarDropIndicator*>(QString(), Qt::FindDirectChildrenOnly);
	if (!Target.isValid())
	{
		if (Indicator)
		{
			Indicator->hide();
		}
		return;
	}

	if (!Indicator)
	{
		Indicator = new CDockToolBarDropIndicator(DockManager);
	}

	Indicator->setGeometry(Target.Preview);
	Indicator->show();
	Indicator->raise();
}


//============================================================================
void CDockToolBarDropIndicator::hideTarget(CDockManager* DockManager)
{
	showTarget(DockManager, DockToolBarDropTarget());
}


//============================================================================
void CDockToolBarDropIndicator::paintEvent(QPaintEvent* Event)
{
	Q_UNUSED(Event);
	
	QPainter Painter(this);
	QColor Color = palette().color(QPalette::Active, QPalette::Highlight);
	
	QPen Pen(Color.darker(120));
	Pen.setWidth(1);
	Pen.setCosmetic(true);
	
	Painter.setPen(Pen);
	Color = Color.lighter(130);
	Color.setAlpha(128);
	
	Painter.setBrush(Color);
	Painter.drawRect(rect().adjusted(0, 0, -1, -1));
}


namespace internal
{
//============================================================================
QToolBar* toolBarOf(const CDockAreaWidget* DockArea)
{
	if (!DockArea || DockArea->dockWidgetsCount() != 1)
	{
		return nullptr;
	}

	CDockWidget* DockWidget = DockArea->dockWidget(0);
	if (!DockWidget || !DockWidget->features().testFlag(CDockWidget::DockWidgetToolBar))
	{
		return nullptr;
	}

	return qobject_cast<QToolBar*>(DockWidget->widget());
}


//============================================================================
int toolBarThickness(QToolBar* ToolBar, Qt::Orientation Orientation)
{
	if (!ToolBar)
	{
		return 0;
	}

	// this is a ripoff from QToolBarLayout
	
	if (ToolBar->orientation() == Orientation)
	{
		const QSize Hint = ToolBar->sizeHint();
		return (Orientation == Qt::Horizontal) ? Hint.height() : Hint.width();
	}

	QLayout* Layout = ToolBar->layout();
	int Thickness = ToolBar->style()->pixelMetric(QStyle::PM_ToolBarHandleExtent, nullptr, ToolBar);
	for (int i = 0; Layout && i < Layout->count(); ++i)
	{
		QLayoutItem* Item = Layout->itemAt(i);
		if (!Item || Item->isEmpty())
		{
			continue;
		}

		QSize Hint = Item->sizeHint();
		Thickness = qMax(Thickness, (Orientation == Qt::Horizontal) ? Hint.height() : Hint.width());
	}

	QMargins Margins = Layout ? Layout->contentsMargins() : QMargins();
	QMargins Frame = ToolBar->contentsMargins();
	if (Orientation == Qt::Horizontal)
	{
		Thickness += Margins.top() + Margins.bottom() + Frame.top() + Frame.bottom();
	}
	else
	{
		Thickness += Margins.left() + Margins.right() + Frame.left() + Frame.right();
	}
	
	return Thickness;
}


//============================================================================
QSize floatingToolBarSize(CFloatingDockContainer* FloatingWidget)
{
	FloatingWidget->ensurePolished();
	const QList<QWidget*> Children = FloatingWidget->findChildren<QWidget*>();
	for (QWidget* Child : Children)
	{
		Child->ensurePolished();
	}

	auto ToolBarArea = FloatingWidget->dockContainer()->floatingToolBarArea();
	
	QSize Size = FloatingWidget->sizeHint();

	for (auto Splitter : FloatingWidget->dockContainer()->findChildren<QSplitter*>(QString(), Qt::FindDirectChildrenOnly))
	{
		const QMargins Margins = Splitter->contentsMargins();
		Size += QSize(Margins.left() + Margins.right(), Margins.top() + Margins.bottom());
	}
	
	if (ToolBarArea)
	{
		Size = Size.expandedTo(ToolBarArea->toolBarSizeHint());
	}
	
	return Size;
}


//============================================================================
int floatingToolBarMargin()
{
	return 3;
}


//============================================================================
bool isToolBarArea(const QWidget* Widget)
{
	auto DockArea = qobject_cast<const CDockAreaWidget*>(Widget);
	return DockArea && DockArea->isToolBarArea();
}


//============================================================================
bool isToolBarLine(const QSplitter* Splitter)
{
	if (!Splitter)
	{
		return false;
	}

	int Count = 0;
	for (int i = 0; i < Splitter->count(); ++i)
	{
		auto DockArea = qobject_cast<CDockAreaWidget*>(Splitter->widget(i));
		if (!DockArea || !DockArea->isToolBarArea())
		{
			return false;
		}

		if (DockArea->toolBarOrientation() != Splitter->orientation())
		{
			return false;
		}
		++Count;
	}
	return Count > 0;
}
} // namespace internal
} // namespace ads

//---------------------------------------------------------------------------
// EOF DockToolBar.cpp
