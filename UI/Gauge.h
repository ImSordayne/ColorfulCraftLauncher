#pragma once
#include <QFont>
#include <QWidget>
#include <QColor>
#include <QPropertyAnimation>
#include <QString>

class Gauge : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal value MEMBER value NOTIFY propertyChanged)
    Q_PROPERTY(qreal lineWidth MEMBER lineWidth NOTIFY propertyChanged)
    Q_PROPERTY(qreal trackWidth MEMBER trackWidth NOTIFY propertyChanged)
    Q_PROPERTY(QColor startColor MEMBER startColor NOTIFY propertyChanged)
    Q_PROPERTY(QColor endColor MEMBER endColor NOTIFY propertyChanged)
    Q_PROPERTY(QColor trackColor MEMBER trackColor NOTIFY propertyChanged)
    Q_PROPERTY(QColor titleColor MEMBER titleColor NOTIFY propertyChanged)
    Q_PROPERTY(QColor numColor MEMBER numColor NOTIFY propertyChanged)
    Q_PROPERTY(bool keepAspectRatio MEMBER keepAspectRatio NOTIFY propertyChanged)
    Q_PROPERTY(QFont titleFont MEMBER titleFont NOTIFY propertyChanged)
    Q_PROPERTY(QFont numFont MEMBER numFont NOTIFY propertyChanged)
    Q_PROPERTY(QString title MEMBER title NOTIFY propertyChanged)

    QPropertyAnimation *animation;

    QColor startColor = QColor(210, 10, 200);
    QColor endColor   = QColor(100, 140, 250);
    QColor trackColor = QColor(255, 255, 255, 127);
    QColor numColor   = QColor(255, 255, 255);
    QColor titleColor = QColor(255, 255, 255);

    qreal value = 0.0;
    qreal lineWidth = 10.0;
    qreal trackWidth = 5.0;
    qreal margin = 5.0;

    QFont titleFont;
    QFont numFont;
    bool keepAspectRatio = true;
    QString title;

signals:
    void propertyChanged();

protected:
    void paintEvent(QPaintEvent *event) override;

public:
    explicit Gauge(QWidget *parent = nullptr);

    void setStartColor(QColor color);
    void setEndColor(QColor color);
    void setTrackColor(QColor color);
    void setTitleColor(QColor color);
    void setNumColor(QColor color);
    void setLineWidth(qreal width);
    void setTrackWidth(qreal width);
    void setMargin(qreal margin);
    void setTitleFont(QFont font);
    void setNumFont(QFont font);
    void setValue(qreal value);
    void setTitle(QString title);

    QColor getStartColor() const;
    QColor getEndColor() const;
    QColor getTrackColor() const;
    QColor getTitleColor() const;
    QColor getNumColor() const;
    qreal getValue() const;
    QString getTitle() const;

    void moveTo(qreal value);
};