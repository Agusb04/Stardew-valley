#ifndef CHARACTER_RENDERER_H
#define CHARACTER_RENDERER_H

#include <QPixmap>

#include "common/constants/model/Direction.h"
#include "ui/screens/joinGame/CharacterConfig.h"

class QPainter;

class CharacterRenderer {
public:
    CharacterRenderer();

    // direction permite elegir la vista del sprite; el preview usa Down (frente).
    QPixmap compose(const CharacterConfig& config, Direction direction = Direction::DOWN) const;

    static constexpr int FRAME_WIDTH = 16;
    static constexpr int FRAME_HEIGHT = 32;


private:
    QPixmap bodySheet;
    QPixmap shirtSheet;
    QPixmap pantsSheet;
    QPixmap hairSheet;
    QPixmap hatSheet;
    QPixmap accessorySheet;

    static QPixmap loadTransparentPixmap(const QString& path);
    void drawBody(QPainter& painter, Direction direction) const;
    void drawPants(QPainter& painter, const CharacterConfig& config, Direction direction) const;
    void drawShirt(QPainter& painter, const CharacterConfig& config, Direction direction) const;
    void drawHair(QPainter& painter, const CharacterConfig& config, Direction direction) const;
    void drawHat(QPainter& painter, const CharacterConfig& config, Direction direction) const;
    void drawAccessory(QPainter& painter, const CharacterConfig& config, Direction direction) const;
};

#endif  // CHARACTER_RENDERER_H
