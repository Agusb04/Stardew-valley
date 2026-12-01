#ifndef GAME_POPUP_H
#define GAME_POPUP_H
#pragma once

#include <QLabel>
#include <QPixmap>
#include <QVBoxLayout>
#include <QWidget>

#include "common/constants/model/CharacterAppearance.h"

// Base común de todos los popups del juego
class GamePopup: public QWidget {
    Q_OBJECT

public:
    explicit GamePopup(QWidget* parent = nullptr);

    void setPopupTitle(const QString& title);

    static QPixmap parchmentPixmap();
    static QPixmap characterPixmap(const CharacterAppearance& appearance, int side = 144);
    QWidget* createCharacterBox(const CharacterAppearance& appearance, int side = 144);

protected:
    void paintEvent(QPaintEvent* event) override;

    QVBoxLayout* content = nullptr;
    QLabel* titleLabel = nullptr;
    QLabel* messageLabel = nullptr;

private:
    QPixmap background;
};

#endif  // GAME_POPUP_H
