#include "SpriteLineEdit.h"

#include <QPainter>

#include "ui/widgets/UiTheme.h"

SpriteLineEdit::SpriteLineEdit(const QPixmap& sheet, const QRect& normal, const QRect& focused,
                               const QRect& disabled, const QRect& error, QWidget* parent):
        QLineEdit(parent),
        spritesheet(sheet),
        normalRect(normal),
        focusedRect(focused),
        disabledRect(disabled),
        errorRect(error) {
    setupDefaultStyle();
}

SpriteLineEdit::SpriteLineEdit(const QPixmap& sheet, const SpriteUtils::LineEditStateRects& rects,
                               QWidget* parent):
        SpriteLineEdit(sheet, rects.normal, rects.focused, rects.disabled, rects.error, parent) {}

SpriteLineEdit::SpriteLineEdit(const QString& imagePath, QWidget* parent):
        SpriteLineEdit(
                SpriteUtils::loadTransparentPixmap(imagePath),
                SpriteUtils::getLineEdit2x2Rects(SpriteUtils::loadTransparentPixmap(imagePath)),
                parent) {}

void SpriteLineEdit::setupDefaultStyle() {
    // Fondo transparente para que Qt no tape el sprite y estilos de texto Pixel Art
    setStyleSheet(QString("QLineEdit {"
                          "   background: transparent;"
                          "   border: none;"
                          "   color: %1;"
                          "   %2"
                          "   padding-left: 15px;"
                          "   padding-right: 15px;"
                          "}")
                          .arg(UiTheme::INK, UiTheme::fontDeclaration(16, true)));

    // Tamaño ajustado al ancho/alto del sprite original
    setFixedSize(normalRect.width(), normalRect.height());
}

void SpriteLineEdit::setErrorState(bool error) {
    inErrorState = error;
    update();  // Forzar el redibujado de la pantalla
}

void SpriteLineEdit::paintEvent(QPaintEvent* event) {
    QPainter painter(this);

    QRect source = normalRect;

    if (!isEnabled()) {
        source = disabledRect;
    } else if (inErrorState) {
        source = errorRect;
    } else if (hasFocus()) {
        source = focusedRect;
    }

    // 1. Dibujar el marco personalizado
    painter.drawPixmap(rect(), spritesheet, source);

    // 2. Delegar a QLineEdit el dibujado del texto, selección y cursor
    QLineEdit::paintEvent(event);
}
