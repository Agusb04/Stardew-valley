#include "SpriteButton.h"

#include <QColor>
#include <QPainter>

#include "ui/widgets/PixelText.h"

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

    if (!pixelText.isEmpty()) {
        const QSize textSize = PixelText::size(pixelText, textScale);
        const QPoint topLeft((width() - textSize.width()) / 2, (height() - textSize.height()) / 2);
        PixelText::draw(painter, pixelText, topLeft, QColor("#4a1c03"), textScale);
    }
}

void SpriteButton::setPixelText(const QString& text, int scale) {
    pixelText = text;
    textScale = scale;
    update();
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
