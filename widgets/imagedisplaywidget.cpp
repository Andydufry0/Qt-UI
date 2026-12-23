#include "imagedisplaywidget.h"

#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QMouseEvent>
#include <QPixmap>
#include <QWheelEvent>

#include <cmath>

namespace {
constexpr qreal kMinZoom = 0.01;
constexpr qreal kMaxZoom = 64.0;
constexpr qreal kZoomStep = 1.0015; // 每个滚轮角度单位对应的缩放指数
} // namespace

ImageDisplayWidget::ImageDisplayWidget(QWidget *parent)
    : QGraphicsView(parent)
    , m_scene(new QGraphicsScene(this))
    , m_pixmapItem(new QGraphicsPixmapItem)
{
    m_pixmapItem->setTransformationMode(Qt::SmoothTransformation);
    m_scene->addItem(m_pixmapItem);
    setScene(m_scene);

    setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    setDragMode(QGraphicsView::ScrollHandDrag);
    setTransformationAnchor(QGraphicsView::NoAnchor);
    setViewportUpdateMode(QGraphicsView::SmartViewportUpdate);
    // 隐藏滚动条，避免适配/重置时因滚动条显隐导致视口尺寸变化和图像偏移。
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    viewport()->setCursor(Qt::OpenHandCursor);
}

ImageDisplayWidget::~ImageDisplayWidget() = default;

void ImageDisplayWidget::setImage(const QImage &image)
{
    if (image.isNull())
        return;
    m_pixmapItem->setPixmap(QPixmap::fromImage(image));
    m_scene->setSceneRect(m_pixmapItem->boundingRect());
    updateRenderingQuality();
}

void ImageDisplayWidget::updateRenderingQuality()
{
    const qreal s = transform().m11();
    // 深度放大时平滑插值会让像素模糊，切换为最近邻；缩小或 1:1 时保持平滑以抗混叠。
    const bool magnified = s > 1.0;
    m_pixmapItem->setTransformationMode(magnified ? Qt::FastTransformation
                                                  : Qt::SmoothTransformation);
    viewport()->update();
}

void ImageDisplayWidget::fitView()
{
    const QPixmap pixmap = m_pixmapItem->pixmap();
    if (pixmap.isNull() || viewport()->size().isEmpty())
        return;

    const qreal fitScale = qMin(
        static_cast<qreal>(viewport()->width()) / pixmap.width(),
        static_cast<qreal>(viewport()->height()) / pixmap.height());

    if (fitScale <= 0.0)
        return;

    resetTransform();
    scale(fitScale, fitScale);
    centerOn(m_pixmapItem->boundingRect().center());
    updateRenderingQuality();
}

void ImageDisplayWidget::resetView()
{
    resetTransform();
    if (!m_pixmapItem->pixmap().isNull())
        centerOn(m_pixmapItem->boundingRect().center());
    updateRenderingQuality();
}

void ImageDisplayWidget::wheelEvent(QWheelEvent *event)
{
    if (m_pixmapItem->pixmap().isNull()) {
        QGraphicsView::wheelEvent(event);
        return;
    }

    const int delta = event->angleDelta().y();
    if (delta == 0) {
        QGraphicsView::wheelEvent(event);
        return;
    }

#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    const QPoint cursorPos = event->position().toPoint();
#else
    const QPoint cursorPos = event->pos();
#endif

    const qreal currentScale = transform().m11();
    qreal factor = std::pow(kZoomStep, delta);

    // 若 fitView() 得到缩放值已超出常规范围，以当前值为边界，避免单次滚轮跳跃。
    const qreal lowerBound = qMin(kMinZoom, currentScale);
    const qreal upperBound = qMax(kMaxZoom, currentScale);
    const qreal targetScale = qBound(lowerBound, currentScale * factor, upperBound);

    factor = targetScale / currentScale;
    if (qFuzzyCompare(factor, 1.0)) {
        event->accept();
        return;
    }

    // 缩放前后保持鼠标下的场景点不动，实现以鼠标位置为中心缩放。
    const QPointF sceneAnchor = mapToScene(cursorPos);
    scale(factor, factor);

    const QPointF sceneAtViewCenter = mapToScene(viewport()->rect().center());
    const QPointF sceneAnchorAfterScale = mapToScene(cursorPos);
    centerOn(sceneAtViewCenter + (sceneAnchor - sceneAnchorAfterScale));
    updateRenderingQuality();

    event->accept();
}

void ImageDisplayWidget::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        fitView();
        event->accept();
        return;
    }

    QGraphicsView::mouseDoubleClickEvent(event);
}
