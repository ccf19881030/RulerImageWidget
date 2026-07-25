#ifndef RULERIMAGEWIDGET_H
#define RULERIMAGEWIDGET_H

#include <QWidget>
#include <QImage>
#include <QPointF>
#include <QRectF>

class RulerImageWidget : public QWidget {
    Q_OBJECT
public:
    explicit RulerImageWidget(QWidget *parent = nullptr);
    void setImage(const QImage &img);

    bool loadImageFromFile(const QString &filePath);
    void resetViewToCenter();

    void setRoiMode(bool enabled);
    bool isRoiMode() const;
    QImage getCroppedImage() const;

signals:
    void roiChanged();  // 选区变化时发射

protected:
    void paintEvent(QPaintEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QImage m_image;
    double m_scale = 1.0;
    QPointF m_imageOffset;
    QPoint m_lastMousePos;
    bool m_isDragging = false;

    // ROI 选区相关
    bool m_roiMode = false;       // 是否处于ROI选择模式
    bool m_isSelecting = false;   // 是否正在框选
    QPoint m_selectStart;         // 选区起点（控件坐标）
    QPoint m_selectEnd;           // 选区终点（控件坐标）
    QRectF m_currentRoi;          // 当前选区（原始图像坐标）

    const int MARGIN = 40;
    void drawRulers(QPainter &painter);
};
#endif // RULERIMAGEWIDGET_H
