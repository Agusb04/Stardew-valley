#ifndef GAME_POPUP_H
#define GAME_POPUP_H
#pragma once

#include <QLabel>
#include <QPixmap>
#include <QVBoxLayout>
#include <QWidget>

#include "common/constants/model/CharacterAppearance.h"

// Texto sin antialiasing: se ve "pixeleado" como el resto del HUD, sin depender de TTF externas.
class PixelLabel: public QLabel {
public:
    explicit PixelLabel(QWidget* parent = nullptr): QLabel(parent) {}
    void setPixelScale(int scale) { pixelScale_ = scale; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    int pixelScale_ = 2;
};

// Base común de todos los popups del juego: mismo marco, mismos márgenes, mismos títulos y
// misma forma de mostrar el personaje. Cambiar el diseño acá lo cambia en todos lados.
class GamePopup: public QWidget {
    Q_OBJECT

public:
    explicit GamePopup(QWidget* parent = nullptr);

    void setPopupTitle(const QString& title);
    void setPopupMessage(const QString& message);
    void setBackgroundPixmap(const QPixmap& pixmap);

    // Panel marrón del primer recuadro de assets/Menu/mail.png.
    static QPixmap parchmentPixmap();
    // Personaje compuesto con el mismo renderer que la pantalla de creación.
    static QPixmap characterPixmap(const CharacterAppearance& appearance, int side = 144);
    QWidget* createCharacterBox(const CharacterAppearance& appearance, int side = 144);

protected:
    void paintEvent(QPaintEvent* event) override;

    QVBoxLayout* content = nullptr;
    PixelLabel* titleLabel = nullptr;
    PixelLabel* messageLabel = nullptr;

private:
    QPixmap background;
};

#endif  // GAME_POPUP_H
