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
    // attackFrame = -1 cuando no está atacando. Si es >= 0, solo se gira el item en la mano para
    // no reemplazar el sprite personalizado del jugador.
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
    // Camisas y peinados no tienen frames de caminata: sus columnas son variedades distintas.
    void drawShirt(QPainter& painter, const CharacterConfig& config, Direction direction) const;
    void drawHair(QPainter& painter, const CharacterConfig& config, Direction direction) const;
    void drawHat(QPainter& painter, const CharacterConfig& config, Direction direction) const;
    void drawAccessory(QPainter& painter, const CharacterConfig& config, Direction direction) const;
    // Los brazos son piezas separadas del sheet (columnas 104/120 por frame).
    void drawArms(QPainter& painter, Direction direction, int frame, int actionFrame,
                  uint8_t actionState) const;
    void drawHeldItem(QPainter& painter, uint16_t itemId, Direction direction, int frame,
                      int actionFrame, uint8_t actionState) const;
};

#endif  // CHARACTER_RENDERER_H
