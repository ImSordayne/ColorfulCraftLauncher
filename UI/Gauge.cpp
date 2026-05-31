#include "Gauge.h"
#include <QPen>
#include <QBrush>
#include <QPainter>
#include <QFontMetrics>

Gauge::Gauge(QWidget *parent) : QWidget(parent) {
    connect(this, &Gauge::propertyChanged, this, QOverload<>::of(&QWidget::update));
    animation = new QPropertyAnimation(this, "value");
    animation->setEasingCurve(QEasingCurve::InOutCubic);

    titleFont.setPointSize(20);
    numFont.setPointSize(10);
}

void Gauge::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);

    QRectF rect;
    if (keepAspectRatio) {
        qreal size = std::min(width(), height());
        rect = QRectF(margin + (width() - size) / 2.0,
                      margin + (height() - size) / 2.0,
                      size - margin * 2.0,
                      size - margin * 2.0);
    } else {
        rect = QRectF(margin, margin,
                      width() - margin * 2.0,
                      height() - margin * 2.0);
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

// 绘制轨道
    QPen trackPen(trackColor, trackWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(trackPen);
    painter.drawArc(rect, 225 * 16, -270 * 16);

    QConicalGradient gradient(width() / 2.0, height() / 2.0, 0);
    gradient.setColorAt(0.0, startColor);
    gradient.setColorAt(0.625, startColor);
    gradient.setColorAt(0.875, endColor);
    gradient.setColorAt(1.0, endColor);
    
    // 绘制圆弧值
    QPen valuePen;
    valuePen.setBrush(gradient);
    valuePen.setWidth(lineWidth);
    valuePen.setCapStyle(Qt::RoundCap);
    painter.setPen(valuePen);
    qreal spanAngle = -270.0 * value * 16;
    painter.drawArc(rect, 225 * 16, spanAngle);
    
    // 绘制文字
    QString numStr = QString::number(qRound(value * 100)) + "%";
    painter.setFont(numFont);
    painter.setPen(numColor);
    QFontMetrics numFm(numFont);
    QRect numRect = numFm.boundingRect(numStr);
    QPoint numPos((width() - numRect.width()) / 2,
                  (height() + numRect.height()) / 2);
    painter.drawText(numPos, numStr);

    if (!title.isEmpty()) {
        painter.setFont(titleFont);
        painter.setPen(titleColor);
        QFontMetrics titleFm(titleFont);
        QRect titleRect = titleFm.boundingRect(title);
        QPoint titlePos((width() - titleRect.width()) / 2,
                        height() - margin);
        painter.drawText(titlePos, title);
    }
}

void Gauge::setStartColor(QColor color) { startColor = color; emit propertyChanged(); }
void Gauge::setEndColor(QColor color) { endColor = color; emit propertyChanged(); }
void Gauge::setTrackColor(QColor color) { trackColor = color; emit propertyChanged(); }
void Gauge::setNumColor(QColor color) { numColor = color; emit propertyChanged(); }
void Gauge::setTitleColor(QColor color) { titleColor = color; emit propertyChanged(); }
void Gauge::setLineWidth(qreal width) { lineWidth = width; emit propertyChanged(); }
void Gauge::setTrackWidth(qreal width) { trackWidth = width; emit propertyChanged(); }
void Gauge::setMargin(qreal width) { margin = width; emit propertyChanged(); }
void Gauge::setTitleFont(QFont font) { titleFont = font; emit propertyChanged(); }
void Gauge::setNumFont(QFont font) { numFont = font; emit propertyChanged(); }

void Gauge::setValue(qreal val) {
    if (val < 0) val = 0;
    if (val > 1) val = 1;
    if (animation->state() == QAbstractAnimation::Running)
        animation->stop();
    value = val;
    emit propertyChanged();
}

void Gauge::setTitle(QString text) {
    title = text;
    emit propertyChanged();
}

QColor Gauge::getStartColor() const { return startColor; }
QColor Gauge::getEndColor() const { return endColor; }
QColor Gauge::getTrackColor() const { return trackColor; }
QColor Gauge::getTitleColor() const { return titleColor; }
QColor Gauge::getNumColor() const { return numColor; }
qreal Gauge::getValue() const { return value; }
QString Gauge::getTitle() const { return title; }

void Gauge::moveTo(qreal target) {
    if (target < 0) target = 0;
    if (target > 1) target = 1;
    animation->stop();
    animation->setDuration(static_cast<int>(qAbs(value - target) * 800));
    animation->setStartValue(value);
    animation->setEndValue(target);
    animation->start();
}