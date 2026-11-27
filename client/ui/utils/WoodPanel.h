#ifndef WOOD_PANEL_H
#define WOOD_PANEL_H
#pragma once

#include <QFrame>

// Panel de madera común: dibuja el sprite completo escalado al tamaño del widget, sin
// border-image (que deformaba el marco y tapaba el texto).
class WoodPanel: public QFrame {
public:
    explicit WoodPanel(QWidget* parent = nullptr);
    // true = solo la madera interior (sin el borde negro exterior), para barras como el hotbar.
    void setInnerOnly(bool innerOnly) { innerOnly_ = innerOnly; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    bool innerOnly_ = false;
};

#endif  // WOOD_PANEL_H
