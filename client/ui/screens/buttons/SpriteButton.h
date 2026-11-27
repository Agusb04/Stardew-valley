#ifndef SPRITE_BUTTON_H
#define SPRITE_BUTTON_H

#include <QEvent>
#include <QPixmap>
#include <QPushButton>
#include <QRect>
#include <QString>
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
    QString pixelText;
    int textScale = 2;

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(EnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

public:
    SpriteButton(const QString& image, const QRect& normal, const QRect& hover,
                 const QRect& pressed, const QRect& disabled, QWidget* parent = nullptr);
    void setSpriteRects(const QRect& n, const QRect& h, const QRect& p, const QRect& d);
    // Texto opcional dibujado con la tipografía bitmap; vacío deja el botón solo con el sprite.
    void setPixelText(const QString& text, int scale = 2);
};

#endif
