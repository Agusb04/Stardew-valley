#ifndef CHARACTER_RENDERER_H
#define CHARACTER_RENDERER_H

#include <QPixmap>

#include "common/constants/model/Direction.h"
#include "render/character/CharacterConfig.h"

class QPainter;

class CharacterRenderer {
public:
    CharacterRenderer();

    QPixmap compose(const CharacterConfig& config, Direction direction = Direction::DOWN,
                    int frame = 0, uint16_t heldItemId = 0, int actionFrame = -1,
                    uint8_t actionState = 0) const;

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
    void drawBody(QPainter& painter, Direction direction, int frame) const;
    void drawPants(QPainter& painter, const CharacterConfig& config, Direction direction,
                   int frame) const;

    void drawShirt(QPainter& painter, const CharacterConfig& config, Direction direction) const;

    void drawHair(QPainter& painter, const CharacterConfig& config, Direction direction,
                  bool hideAboveShoulders) const;
    void drawHat(QPainter& painter, const CharacterConfig& config, Direction direction) const;
    bool hatCoversHead(int hatIndex) const;
    void drawAccessory(QPainter& painter, const CharacterConfig& config, Direction direction) const;
    void drawArms(QPainter& painter, Direction direction, int frame, int actionFrame,
                  uint8_t actionState) const;
    static void drawHeldItem(QPainter& painter, uint16_t itemId, Direction direction, int frame,
                             int actionFrame, uint8_t actionState);
};

#endif  // CHARACTER_RENDERER_H
