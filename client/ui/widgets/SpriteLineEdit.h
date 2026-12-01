#ifndef SPRITE_LINE_EDIT_H
#define SPRITE_LINE_EDIT_H

#include <QLineEdit>
#include <QPixmap>
#include <QRect>

#include "ui/widgets/SpriteUtils.h"

class SpriteLineEdit: public QLineEdit {
    Q_OBJECT

public:
    SpriteLineEdit(const QPixmap& sheet, const QRect& normal, const QRect& focused,
                   const QRect& disabled, const QRect& error, QWidget* parent = nullptr);

    // Constructor de conveniencia a partir del struct de rectángulos
    SpriteLineEdit(const QPixmap& sheet, const SpriteUtils::LineEditStateRects& rects,
                   QWidget* parent = nullptr);

    // Constructor a partir de la ruta del archivo con Color Key automático
    explicit SpriteLineEdit(const QString& imagePath, QWidget* parent = nullptr);

    // Permite activar/desactivar el estado visual de error
    void setErrorState(bool error);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void setupDefaultStyle();

    QPixmap spritesheet;
    QRect normalRect;
    QRect focusedRect;
    QRect disabledRect;
    QRect errorRect;
    bool inErrorState = false;
};

#endif  // SPRITE_LINE_EDIT_H
