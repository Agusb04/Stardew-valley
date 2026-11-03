#include "SpriteButton.h"

#include <QPainter>

SpriteButton::SpriteButton(const QString& image, const QRect& normal, const QRect& hover,
                           const QRect& pressed, const QRect& disabled, QWidget* parent):
        QPushButton(parent),
        spritesheet(image),
        normal(normal),
        hover(hover),
        pressed(pressed),
        disabled(disabled) {
    setFixedSize(normal.size());
    setCursor(Qt::PointingHandCursor);
    setStyleSheet("border: none; background: transparent;");
}

void SpriteButton::paintEvent(QPaintEvent*) {
    QPainter painter(this);

    QRect source = normal;

    if (!isEnabled()) {
        source = disabled;
    } else if (isDown()) {
        source = pressed;
    } else if (underMouse()) {
        source = hover;
    }

    painter.drawPixmap(rect(), spritesheet, source);
}

void SpriteButton::enterEvent(EnterEvent* event) {
    update();
    QPushButton::enterEvent(event);
}

void SpriteButton::leaveEvent(QEvent* event) {
    update();
    QPushButton::leaveEvent(event);
}
void SpriteButton::setSpriteRects(const QRect& n, const QRect& h, const QRect& p, const QRect& d) {
    this->normal = n;
    this->hover = h;
    this->pressed = p;
    this->disabled = d;
    update();  // Forzar redibujado con las nuevas coordenadas
}
