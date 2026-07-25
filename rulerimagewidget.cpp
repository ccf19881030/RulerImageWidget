#include "rulerimagewidget.h"

#include <QPainter>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QtMath>
#include <QFileDialog>
#include <QImageReader>

RulerImageWidget::RulerImageWidget(QWidget *parent) : QWidget(parent) {
    setMouseTracking(true);
}

void RulerImageWidget::setImage(const QImage &img) {
    m_image = img;
    m_scale = 1.0;
    m_imageOffset = QPointF(MARGIN, MARGIN);
    update();
}

bool RulerImageWidget::loadImageFromFile(const QString &filePath) {
    QImageReader reader(filePath);
    reader.setAutoTransform(true); // 自动处理手机拍摄照片的旋转角度
    QImage newImg = reader.read();

    if (newImg.isNull()) {
        return false; // 加载失败
    }

    m_image = newImg;
    resetViewToCenter(); // 载入后立刻执行自适应居中
    return true;
}

void RulerImageWidget::resetViewToCenter() {
    if (m_image.isNull()) return;

    int viewWidth = width() - MARGIN;
    int viewHeight = height() - MARGIN;

    if (viewWidth <= 0 || viewHeight <= 0) return;

    double scaleX = static_cast<double>(viewWidth) / m_image.width();
    double scaleY = static_cast<double>(viewHeight) / m_image.height();

    m_scale = qMin(scaleX, scaleY) * 0.9;

    double displayedWidth = m_image.width() * m_scale;
    double displayedHeight = m_image.height() * m_scale;

    double offsetX = MARGIN + (viewWidth - displayedWidth) / 2.0;
    double offsetY = MARGIN + (viewHeight - displayedHeight) / 2.0;

    m_imageOffset = QPointF(offsetX, offsetY);

    update();
}

void RulerImageWidget::setRoiMode(bool enabled) {
    m_roiMode = enabled;
    m_isSelecting = false;
    m_currentRoi = QRectF();
    setCursor(enabled ? Qt::CrossCursor : Qt::ArrowCursor);
    update();
}

bool RulerImageWidget::isRoiMode() const {
    return m_roiMode;
}

QImage RulerImageWidget::getCroppedImage() const {
    if (m_image.isNull() || m_currentRoi.isEmpty()) return QImage();

    // 裁剪区域限制在原图范围内
    QRectF clampedRoi = m_currentRoi.intersected(QRectF(m_image.rect()));
    if (clampedRoi.isEmpty()) return QImage();

    return m_image.copy(clampedRoi.toRect());
}

void RulerImageWidget::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    // 只有当已经加载了图片时，才在窗口大小改变时重新居中
    if (!m_image.isNull()) {
        resetViewToCenter();
    }
}

void RulerImageWidget::wheelEvent(QWheelEvent *event) {
    // 鼠标中心缩放
    double zoomFactor = (event->angleDelta().y() > 0) ? 1.1 : 0.9;
    QPointF mousePos = event->position();

    m_imageOffset = mousePos - (mousePos - m_imageOffset) * zoomFactor;
    m_scale *= zoomFactor;
    update();
}

void RulerImageWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        if (m_roiMode) {
            // ROI模式：左键开始框选
            m_selectStart = event->pos();
            m_selectEnd = m_selectStart;
            m_isSelecting = true;
        } else {
            // 普通模式：左键拖拽平移
            m_lastMousePos = event->pos();
            m_isDragging = true;
        }
    } else if (event->button() == Qt::RightButton) {
        m_lastMousePos = event->pos();
        m_isDragging = true;
    }
}

void RulerImageWidget::mouseMoveEvent(QMouseEvent *event) {
    if (m_isSelecting && m_roiMode) {
        m_selectEnd = event->pos();
        update();
    } else if (m_isDragging) {
        QPoint delta = event->pos() - m_lastMousePos;
        m_imageOffset += delta;
        m_lastMousePos = event->pos();
        update();
    }
}

void RulerImageWidget::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        if (m_isSelecting && m_roiMode) {
            m_isSelecting = false;
            // 将控件坐标转换为原始图像坐标
            QPointF imgStart = (m_selectStart - m_imageOffset) / m_scale;
            QPointF imgEnd = (m_selectEnd - m_imageOffset) / m_scale;
            m_currentRoi = QRectF(imgStart, imgEnd).normalized();
            emit roiChanged();
            update();
        } else {
            m_isDragging = false;
        }
    } else if (event->button() == Qt::RightButton) {
        m_isDragging = false;
    }
}

void RulerImageWidget::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    // 开启防锯齿和高质量平滑缩放
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    // 1. 绘制图像
    painter.save();
    painter.translate(m_imageOffset);
    painter.scale(m_scale, m_scale);
    painter.drawImage(0, 0, m_image);
    painter.restore();

    // 2. 绘制横纵标尺覆盖层
    drawRulers(painter);

    // 3. 绘制ROI选区（正在框选时 或 已有有效选区时）
    if (m_isSelecting || (!m_currentRoi.isEmpty() && m_roiMode)) {
        painter.save();
        QRectF drawRect;
        if (m_isSelecting) {
            drawRect = QRectF(m_selectStart, m_selectEnd).normalized();
        } else {
            QPointF topLeft = m_currentRoi.topLeft() * m_scale + m_imageOffset;
            QPointF bottomRight = m_currentRoi.bottomRight() * m_scale + m_imageOffset;
            drawRect = QRectF(topLeft, bottomRight);
        }

        // 选区半透明填充
        painter.setPen(QPen(QColor(0, 174, 255), 2));
        painter.setBrush(QColor(0, 174, 255, 40));
        painter.drawRect(drawRect);

        // 尺寸标注
        if (!m_currentRoi.isEmpty()) {
            painter.setFont(QFont("Arial", 9, QFont::Bold));
            painter.setPen(QColor(0, 174, 255));
            QString info = QString("%1 x %2")
                               .arg(m_currentRoi.width(), 0, 'f', 1)
                               .arg(m_currentRoi.height(), 0, 'f', 1);
            double labelX = drawRect.left();
            double labelY = drawRect.top() - 6;
            if (labelY < MARGIN + 2) labelY = drawRect.bottom() + 16;
            painter.drawText(QPointF(labelX, labelY), info);
        }

        painter.restore();
    }
}

void RulerImageWidget::drawRulers(QPainter &painter) {
    painter.save();

    // 基础颜色配置
    QColor rulerBg(240, 240, 240);
    QColor textColor(60, 60, 60);
    QColor lineColor(150, 150, 150);

    // ----------------------------------------------------
    // 步骤 1: 计算动态步长 (关键算法)
    // ----------------------------------------------------
    // 理想的像素间距通常在 40~100 像素之间
    double idealPixelGap = 50.0;
    // 换算回原始图片上的理想单位距离
    double idealUnitGap = idealPixelGap / m_scale;

    // 寻找最接近的 10 的幂次步长基准 (1, 10, 100, 1000...)
    double logBase = qFloor(qLn(idealUnitGap) / qLn(10.0));
    double stepBase = qPow(10.0, logBase);

    // 细化步长，使其更符合人类阅读习惯 (采用 1, 2, 5 进制)
    double unitStep = stepBase;
    if (idealUnitGap / stepBase >= 5.0) {
        unitStep = stepBase * 5.0;
    } else if (idealUnitGap / stepBase >= 2.0) {
        unitStep = stepBase * 2.0;
    }

    // 屏幕上实际绘制的刻度像素间距
    double pixelStep = unitStep * m_scale;

    // ----------------------------------------------------
    // 步骤 2: 绘制标尺背景
    // ----------------------------------------------------
    painter.fillRect(0, 0, width(), MARGIN, rulerBg);          // 横向标尺背景
    painter.fillRect(0, 0, MARGIN, height(), rulerBg);         // 纵向标尺背景

    // ----------------------------------------------------
    // 步骤 3: 绘制横向标尺 (X轴)
    // ----------------------------------------------------
    painter.setPen(lineColor);
    painter.setFont(QFont("Arial", 8));

    // 计算原始图片坐标系下，标尺可视区域的左边界值（并向下取步长倍数）
    double startImageX = qFloor((MARGIN - m_imageOffset.x()) / m_scale / unitStep) * unitStep;
    // 映射回屏幕的初始像素 X 坐标
    double startPixelX = startImageX * m_scale + m_imageOffset.x();

    for (double px = startPixelX, imgX = startImageX; px <= width(); px += pixelStep, imgX += unitStep) {
        if (px < MARGIN) continue; // 遮挡裁剪，不绘制到角落

        // 绘制主刻度线与文字标签
        painter.drawLine(QPointF(px, MARGIN - 12), QPointF(px, MARGIN));

        painter.setPen(textColor);
        QString label = QString::number(imgX);
        // 文字居中微调
        QRect textRect(px - 30, MARGIN - 28, 60, 15);
        painter.drawText(textRect, Qt::AlignCenter, label);
        painter.setPen(lineColor);

        // 绘制次级细分刻度（5等分）
        double subStep = pixelStep / 5.0;
        for (int i = 1; i < 5; ++i) {
            double subPx = px + i * subStep;
            if (subPx >= MARGIN && subPx <= width()) {
                painter.drawLine(QPointF(subPx, MARGIN - 5), QPointF(subPx, MARGIN));
            }
        }
    }

    // ----------------------------------------------------
    // 步骤 4: 绘制纵向标尺 (Y轴)
    // ----------------------------------------------------
    // 计算原始图片坐标系下，标尺可视区域的上边界值
    double startImageY = qFloor((MARGIN - m_imageOffset.y()) / m_scale / unitStep) * unitStep;
    double startPixelY = startImageY * m_scale + m_imageOffset.y();

    for (double py = startPixelY, imgY = startImageY; py <= height(); py += pixelStep, imgY += unitStep) {
        if (py < MARGIN) continue;

        // 绘制主刻度线与文字标签
        painter.drawLine(QPointF(MARGIN - 12, py), QPointF(MARGIN, py));

        painter.setPen(textColor);
        QString label = QString::number(imgY);
        // 旋转文字使其垂直排列（可选，这里直接水平居右靠着刻度）
        QRect textRect(MARGIN - 38, py - 7, 24, 14);
        painter.drawText(textRect, Qt::AlignRight | Qt::AlignVCenter, label);
        painter.setPen(lineColor);

        // 绘制次级细分刻度
        double subStep = pixelStep / 5.0;
        for (int i = 1; i < 5; ++i) {
            double subPy = py + i * subStep;
            if (subPy >= MARGIN && subPy <= height()) {
                painter.drawLine(QPointF(MARGIN - 5, subPy), QPointF(MARGIN, subPy));
            }
        }
    }

    // ----------------------------------------------------
    // 步骤 5: 绘制交叉空白阴影块
    // ----------------------------------------------------
    painter.fillRect(0, 0, MARGIN, MARGIN, QColor(220, 220, 220));
    painter.setPen(QColor(180, 180, 180));
    painter.drawRect(0, 0, MARGIN, MARGIN); // 框出交叉区域

    painter.restore();
}
