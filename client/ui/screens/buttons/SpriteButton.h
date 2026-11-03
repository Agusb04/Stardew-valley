#ifndef SPRITE_BUTTON_H
#define SPRITE_BUTTON_H

#include <QEvent>
#include <QPixmap>
#include <QPushButton>
#include <QRect>
#include <QtGlobal>

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QEnterEvent>
using EnterEvent = QEnterEvent;
#else
using EnterEvent = QEvent;
#endif


class SpriteButton: public QPushButton {
    Q_OBJECT

private:
    QPixmap spritesheet;
    QRect normal;
    QRect hover;
    QRect pressed;
    QRect disabled;

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(EnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

public:
    SpriteButton(const QString& image, const QRect& normal, const QRect& hover,
                 const QRect& pressed, const QRect& disabled, QWidget* parent = nullptr);
    void setSpriteRects(const QRect& n, const QRect& h, const QRect& p, const QRect& d);
};

#endif
