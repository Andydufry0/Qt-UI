#pragma once

#include <QGraphicsView>
#include <QImage>

class QGraphicsPixmapItem;
class QGraphicsScene;
class QMouseEvent;
class QWheelEvent;

#if defined(IMAGE_DISPLAY_WIDGET_LIBRARY)
#  define IMAGE_DISPLAY_WIDGET_EXPORT Q_DECL_EXPORT
#else
#  define IMAGE_DISPLAY_WIDGET_EXPORT Q_DECL_IMPORT
#endif

/**
 * 基于 QGraphicsView 的独立图像显示控件。
 *
 * 交互方式：
 *  - 鼠标左键拖拽：平移视图
 *  - 鼠标滚轮：以鼠标所在位置为中心缩放
 *  - 鼠标左键双击：等比例适配窗口
 */
class IMAGE_DISPLAY_WIDGET_EXPORT ImageDisplayWidget : public QGraphicsView
{
    Q_OBJECT

public:
    explicit ImageDisplayWidget(QWidget *parent = nullptr);
    ~ImageDisplayWidget() override;

    // 设置并显示图像。视图变换保持不变，需要适配窗口时请调用 fitView()。
    void setImage(const QImage &image);

public slots:
    // 等比例缩放并居中，使整幅图像完整显示在视口内。
    void fitView();

    // 恢复 1:1 显示比例，并将图像居中。
    void resetView();

protected:
    void wheelEvent(QWheelEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    // 根据当前缩放比例切换像素插值方式：放大用最近邻保持像素锐利，缩小时用平滑抗混叠。
    void updateRenderingQuality();

    QGraphicsScene *m_scene = nullptr;
    QGraphicsPixmapItem *m_pixmapItem = nullptr;
};
