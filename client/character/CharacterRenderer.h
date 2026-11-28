#ifndef CHARACTER_RENDERER_H
#define CHARACTER_RENDERER_H

#include <QPixmap>

#include "common/constants/model/Direction.h"
#include "ui/screens/joinGame/CharacterConfig.h"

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
    // Camisas y peinados no tienen frames de caminata: sus columnas son variedades distintas.
    void drawShirt(QPainter& painter, const CharacterConfig& config, Direction direction) const;
    // El pelo se dibuja antes que el sombrero; si el sombrero tapa toda la cabeza se recorta
    // la parte alta del peinado, pero se conserva lo que cae sobre los hombros.
    void drawHair(QPainter& painter, const CharacterConfig& config, Direction direction,
                  bool hideAboveShoulders) const;
    void drawHat(QPainter& painter, const CharacterConfig& config, Direction direction) const;
    bool hatCoversHead(int hatIndex) const;
    void drawAccessory(QPainter& painter, const CharacterConfig& config, Direction direction) const;
    // Los brazos son piezas separadas del sheet (columnas 104/120 por frame).
    void drawArms(QPainter& painter, Direction direction, int frame, int actionFrame,
                  uint8_t actionState) const;
    void drawHeldItem(QPainter& painter, uint16_t itemId, Direction direction, int frame,
                      int actionFrame, uint8_t actionState) const;
};

#endif  // CHARACTER_RENDERER_H
