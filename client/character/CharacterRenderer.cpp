#include "CharacterRenderer.h"

#include <QColor>
#include <QImage>
#include <QPainter>
#include <algorithm>
#include <array>

#include "common/constants/model/ItemId.h"
#include "common/constants/ui/SpritesSizes.h"
#include "ui/screens/game/ItemIcon.h"

namespace {

constexpr std::array<const char*, 8> HAIR_COLORS = {"#5b3a22", "#c79a3b", "#2a2222", "#9b3b22",
                                                    "#3b5ea8", "#3c8a4a", "#b0528a", "#b9b9b9"};

// Movimiento de la mano derivado de los strips de acciones del editor (centro de masa por frame,
// escalado al sprite de 16x32). Se aplica SOLO al brazo y al item: el cuerpo, la cabeza, el pelo
// y la ropa siguen siendo los del jugador.
constexpr std::array<int, 10> MINING_DX = {0, 0, 0, 0, 0, 2, 6, 4, 2, 0};
constexpr std::array<int, 10> MINING_DY = {0, 0, 0, 0, 0, -3, 0, 0, 0, 0};
constexpr std::array<int, 13> DIG_DX = {0, 0, 0, 0, 0, 0, 0, 2, 1, 0, 0, 0, 0};
constexpr std::array<int, 13> DIG_DY = {0, 0, 0, 0, 0, 0, 0, 0, -2, -2, 0, 0, 0};
constexpr std::array<int, 4> ATTACK_ANGLES = {-70, -25, 25, 70};
constexpr std::array<int, 5> WATER_ANGLES = {0, -12, -28, -42, -12};

// Caja de la cabeza dentro de un tile de sombrero (que se dibuja en -2,-2). Se mide sobre el
// sprite de frente: si casi toda la caja está cubierta, el sombrero es de los que tapan el pelo.
constexpr int HAT_HEAD_LEFT = 6;
constexpr int HAT_HEAD_RIGHT = 18;
constexpr int HAT_HEAD_TOP = 4;
constexpr int HAT_HEAD_BOTTOM = 16;
constexpr int HAT_FULL_COVER_MIN = 110;  // de 144 píxeles de la caja
// A partir de esta fila del frame el pelo ya cae sobre los hombros y no se recorta.
constexpr int HAIR_SHOULDER_Y = 14;

// PlayerState: 4 ATTACKING, 5 MINING, 6 DIGGING, 7 WATERING.
void actionOffset(uint8_t state, int frame, int& dx, int& dy) {
    dx = 0;
    dy = 0;
    if (frame < 0) {
        return;
    }
    if (state == 5 && frame < static_cast<int>(MINING_DX.size())) {
        dx = MINING_DX[frame];
        dy = MINING_DY[frame];
    } else if (state == 6 && frame < static_cast<int>(DIG_DX.size())) {
        dx = DIG_DX[frame];
        dy = DIG_DY[frame];
    }
}

// Recolora el peinado manteniendo el sombreado original (se escala la luminancia).
QPixmap tintHair(const QPixmap& hair, int colorIndex) {
    QImage image = hair.toImage().convertToFormat(QImage::Format_ARGB32);
    const QColor base(HAIR_COLORS[static_cast<std::size_t>(colorIndex) % HAIR_COLORS.size()]);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor pixel = image.pixelColor(x, y);
            if (pixel.alpha() == 0) {
                continue;
            }
            // Multiplicar canal por canal conserva el sombreado del sprite original.
            image.setPixelColor(
                    x, y,
                    QColor(pixel.red() * base.red() / 255, pixel.green() * base.green() / 255,
                           pixel.blue() * base.blue() / 255, pixel.alpha()));
        }
    }
    return QPixmap::fromImage(image);
}

// Recorte exacto al contenido no transparente: evita que el borde transparente del PNG desplace
// el mango respecto de la mano cuando se escala.
QPixmap cropToContent(const QPixmap& source) {
    const QImage image = source.toImage().convertToFormat(QImage::Format_ARGB32);
    int left = image.width();
    int top = image.height();
    int right = -1;
    int bottom = -1;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (image.pixelColor(x, y).alpha() <= 8) {
                continue;
            }
            left = std::min(left, x);
            top = std::min(top, y);
            right = std::max(right, x);
            bottom = std::max(bottom, y);
        }
    }
    if (right < left) {
        return source;
    }
    return QPixmap::fromImage(image.copy(left, top, right - left + 1, bottom - top + 1));
}

}  // namespace

CharacterRenderer::CharacterRenderer():
        bodySheet(loadTransparentPixmap(BODY_SHEET_PATH)),
        shirtSheet(loadTransparentPixmap(SHIRT_SHEET_PATH)),
        pantsSheet(loadTransparentPixmap(PANTS_SHEET_PATH)),
        hairSheet(loadTransparentPixmap(HAIR_SHEET_PATH)),
        hatSheet(loadTransparentPixmap(HATS_SHEET_PATH)),
        accessorySheet(loadTransparentPixmap(ACCESSORIES_SHEET_PATH)) {}

QPixmap CharacterRenderer::loadTransparentPixmap(const QString& path) {
    QImage image(path);
    if (image.isNull())
        return QPixmap();

    return QPixmap::fromImage(image.convertToFormat(QImage::Format_ARGB32_Premultiplied));
}

QPixmap CharacterRenderer::compose(const CharacterConfig& config, Direction direction, int frame,
                                   uint16_t heldItemId, int actionFrame,
                                   uint8_t actionState) const {
    QPixmap result(FRAME_WIDTH, FRAME_HEIGHT);
    result.fill(Qt::transparent);

    QPainter painter(&result);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);

    drawBody(painter, direction, frame);
    drawPants(painter, config, direction, frame);
    // De perfil el brazo va por encima de la remera; de frente/espalda la remera tapa el brazo.
    const bool side = direction == Direction::LEFT || direction == Direction::RIGHT;
    if (!side) {
        drawArms(painter, direction, frame, actionFrame, actionState);
    }
    drawShirt(painter, config, direction);
    if (side) {
        drawArms(painter, direction, frame, actionFrame, actionState);
    }
    drawHair(painter, config, direction, hatCoversHead(config.hatIndex));
    drawHat(painter, config, direction);
    drawAccessory(painter, config, direction);
    drawHeldItem(painter, heldItemId, direction, frame, actionFrame, actionState);

    return result;
}

void CharacterRenderer::drawBody(QPainter& painter, Direction direction, int frame) const {
    if (bodySheet.isNull())
        return;

    int y = BODY_FRONT_OFFSET_Y;
    if (direction == Direction::LEFT || direction == Direction::RIGHT) {
        y = BODY_SIDE_OFFSET_Y;
    } else if (direction == Direction::UP) {
        y = BODY_BACK_OFFSET_Y;
    }

    painter.save();
    if (direction == Direction::LEFT) {
        painter.translate(FRAME_WIDTH, 0);
        painter.scale(-1, 1);
    }
    // Mitad superior fija (cara estable) y mitad inferior con el frame de caminata.
    painter.drawPixmap(BODY_OFFSET_X, BODY_OFFSET_Y, bodySheet, 0, y, FRAME_WIDTH,
                       FRAME_HEIGHT / 2);
    const int legX = std::min(frame * FRAME_WIDTH, bodySheet.width() - FRAME_WIDTH);
    painter.drawPixmap(BODY_OFFSET_X, BODY_OFFSET_Y + FRAME_HEIGHT / 2, bodySheet, legX,
                       y + FRAME_HEIGHT / 2, FRAME_WIDTH, FRAME_HEIGHT / 2);
    painter.restore();
}

void CharacterRenderer::drawPants(QPainter& painter, const CharacterConfig& config,
                                  Direction direction, int frame) const {
    if (pantsSheet.isNull())
        return;

    // Sin pantalón elegido se dibuja la "ropa interior" (primer estilo del sheet),
    // para que el personaje nunca aparezca con el cuerpo desnudo.
    const int style = config.pantsIndex <= 0 ? 0 : (config.pantsIndex - 1) % PANTS_STYLES;
    const int x = (style % PANTS_STYLES_PER_ROW) * PANTS_STYLE_WIDTH;

    int y = (style / PANTS_STYLES_PER_ROW) * PANTS_STYLE_HEIGHT;
    if (direction == Direction::LEFT || direction == Direction::RIGHT) {
        y += PANTS_SIDE_OFFSET_Y;
    } else if (direction == Direction::UP) {
        y += PANTS_BACK_OFFSET_Y;
    }

    painter.save();
    if (direction == Direction::LEFT) {
        painter.translate(FRAME_WIDTH, 0);
        painter.scale(-1, 1);
    }
    const int srcX =
            std::min(x + frame * PANTS_FRAME_WIDTH, pantsSheet.width() - PANTS_FRAME_WIDTH);
    painter.drawPixmap(PANTS_OFFSET_X, PANTS_OFFSET_Y, pantsSheet, srcX, y, PANTS_FRAME_WIDTH,
                       PANTS_FRAME_HEIGHT);
    painter.restore();
}

void CharacterRenderer::drawShirt(QPainter& painter, const CharacterConfig& config,
                                  Direction direction) const {
    if (shirtSheet.isNull() || config.shirtIndex <= 0)
        return;

    int shirtIndex = (config.shirtIndex - 1) % TOTAL_SHIRTS;

    const int col = shirtIndex % SHIRT_COLS_PER_ROW;
    const int shirtStripe = shirtIndex / SHIRT_COLS_PER_ROW;
    int y = shirtStripe * ROWS_PER_SHIRT * SHIRT_FRAME_HEIGHT;

    switch (direction) {
        case Direction::RIGHT:
            y += SHIRT_SIDE_OFFSET_Y;
            break;
        case Direction::LEFT:
            y += SHIRT_LEFT_OFFSET_Y;
            break;
        case Direction::UP:
            y += SHIRT_BACK_OFFSET_Y;
            break;
        case Direction::DOWN:
            break;
    }

    painter.drawPixmap(SHIRT_OFFSET_X, SHIRT_OFFSET_Y, shirtSheet, col * SHIRT_FRAME_WIDTH, y,
                       SHIRT_FRAME_WIDTH, SHIRT_FRAME_HEIGHT);
}

void CharacterRenderer::drawHair(QPainter& painter, const CharacterConfig& config,
                                 Direction direction, bool hideAboveShoulders) const {
    if (hairSheet.isNull() || config.hairIndex <= 0)
        return;

    // Si el personaje tiene sombrero, bajamos el pelo 1px para que calce bien
    const int hatOffsetY = (config.hatIndex > 0) ? 1 : 0;

    int index = (config.hairIndex - 1) % TOTAL_HAIRS;
    int col = 0;
    int row = 0;
    bool mirror = false;

    if (index < 56) {
        int stripe = index / 8;
        col = index % 8;
        row = stripe * 3;

        switch (direction) {
            case Direction::DOWN:
                break;
            case Direction::RIGHT:
                row += 1;
                break;
            case Direction::LEFT:
                row += 1;
                mirror = true;
                break;
            case Direction::UP:
                row += 2;
                break;
        }
    } else {
        int subIndex = index - 56;
        int stripe = subIndex / 8;
        col = (subIndex % 8) + 8;
        row = stripe * 4;

        switch (direction) {
            case Direction::DOWN:
                break;
            case Direction::RIGHT:
                row += 1;
                break;
            case Direction::LEFT:
                row += 3;
                break;
            case Direction::UP:
                row += 2;
                break;
        }
    }

    painter.save();
    if (mirror) {
        painter.translate(FRAME_WIDTH, 0);
        painter.scale(-1, 1);
    }

    const QPixmap hairTile = hairSheet.copy(col * HAIR_W, row * HAIR_H, HAIR_W, HAIR_H);
    const QPixmap tinted =
            config.hairColorIndex > 0 ? tintHair(hairTile, config.hairColorIndex) : hairTile;

    // Con un sombrero que cubre toda la cabeza se descarta el pelo de arriba hacia los hombros.
    // Es un recorte del source, así que funciona igual aunque el peinado esté espejado (LEFT).
    const int sourceY = hideAboveShoulders ? std::max(0, HAIR_SHOULDER_Y - hatOffsetY) : 0;
    const QPixmap visibleHair =
            sourceY > 0 ? tinted.copy(0, sourceY, HAIR_W, HAIR_H - sourceY) : tinted;
    painter.drawPixmap(HAIR_OFFSET_X, HAIR_OFFSET_Y + hatOffsetY + sourceY, visibleHair);
    painter.restore();
}

bool CharacterRenderer::hatCoversHead(int hatIndex) const {
    if (hatSheet.isNull() || hatIndex <= 0) {
        return false;
    }
    const int tile = (hatIndex - 1) % TOTAL_HATS;
    const QRect source((tile % HATS_PER_ROW) * HAT_W, (tile / HATS_PER_ROW) * HATS_PER_COL * HAT_H,
                       HAT_W, HAT_H);
    const QImage hatTile = hatSheet.copy(source).toImage().convertToFormat(QImage::Format_ARGB32);

    int covered = 0;
    for (int y = HAT_HEAD_TOP; y < HAT_HEAD_BOTTOM; ++y) {
        for (int x = HAT_HEAD_LEFT; x < HAT_HEAD_RIGHT; ++x) {
            if (hatTile.pixelColor(x, y).alpha() > 128) {
                ++covered;
            }
        }
    }
    return covered >= HAT_FULL_COVER_MIN;
}

void CharacterRenderer::drawHat(QPainter& painter, const CharacterConfig& config,
                                Direction direction) const {
    if (hatSheet.isNull() || config.hatIndex <= 0)
        return;

    int hatIndex = (config.hatIndex - 1) % TOTAL_HATS;
    const int col = hatIndex % HATS_PER_ROW;
    const int hatStripe = hatIndex / HATS_PER_ROW;

    int srcX = col * HAT_W;
    int srcY = hatStripe * HATS_PER_COL * HAT_H;

    switch (direction) {
        case Direction::DOWN:
            srcY += 0 * HAT_H;
            break;
        case Direction::RIGHT:
            srcY += 1 * HAT_H;
            break;
        case Direction::LEFT:
            // La hoja va abajo, derecha, izquierda, arriba: LEFT es la fila 2.
            srcY += 2 * HAT_H;
            break;
        case Direction::UP:
            srcY += 3 * HAT_H;
            break;
    }

    painter.drawPixmap(HAT_OFFSET_X, HAT_OFFSET_Y, hatSheet, srcX, srcY, HAT_W, HAT_H);
}

void CharacterRenderer::drawAccessory(QPainter& painter, const CharacterConfig& config,
                                      Direction direction) const {
    if (accessorySheet.isNull() || config.accessoryIndex <= 0)
        return;
    if (direction == Direction::UP)
        return;

    int accessoryIndex = (config.accessoryIndex - 1) % TOTAL_ACCESSORIES;

    const int col = accessoryIndex % ACCESSORIES_PER_ROW;
    const int pairRow = accessoryIndex / ACCESSORIES_PER_ROW;

    const int srcX = col * ACCESSORY_W;
    int srcY = pairRow * (ACCESSORY_H * 2);

    bool mirror = false;

    switch (direction) {
        case Direction::DOWN:
            break;
        case Direction::RIGHT:
            srcY += ACCESSORY_H;
            break;
        case Direction::LEFT:
            srcY += ACCESSORY_H;
            mirror = true;
            break;
        case Direction::UP:
            return;
    }

    painter.save();
    if (mirror) {
        painter.translate(FRAME_WIDTH, 0);
        painter.scale(-1, 1);
    }

    painter.drawPixmap(ACCESSORY_OFFSET_X, ACCESSORY_OFFSET_Y, accessorySheet, srcX, srcY,
                       ACCESSORY_W, ACCESSORY_H);
    painter.restore();
}

void CharacterRenderer::drawArms(QPainter& painter, Direction direction, int frame, int actionFrame,
                                 uint8_t actionState) const {
    if (bodySheet.isNull()) {
        return;
    }

    int y = BODY_FRONT_OFFSET_Y;
    if (direction == Direction::LEFT || direction == Direction::RIGHT) {
        y = BODY_SIDE_OFFSET_Y;
    } else if (direction == Direction::UP) {
        y = BODY_BACK_OFFSET_Y;
    }

    // Cada bloque de 16px del sheet trae los DOS brazos (x≈1-4 y x≈11-14 dentro del bloque).
    // El código anterior usaba 104/120 (bloque corrido 8px) y por eso solo salía un brazo.
    const int srcX = 96 + (frame % 2) * 16;

    int dx = 0;
    int dy = 0;
    actionOffset(actionState, actionFrame, dx, dy);
    painter.save();
    if (direction == Direction::LEFT) {
        painter.translate(FRAME_WIDTH, 0);
        painter.scale(-1, 1);
    }
    painter.translate(dx, dy);
    painter.drawPixmap(0, 0, bodySheet, srcX, y, FRAME_WIDTH, FRAME_HEIGHT);
    painter.restore();
}

void CharacterRenderer::drawHeldItem(QPainter& painter, uint16_t itemId, Direction direction,
                                     int frame, int actionFrame, uint8_t actionState) const {
    if (itemId == 0 || direction == Direction::UP) {
        return;
    }

    // Sprite original recortado justo a su contenido, sin pasar antes por el ícono de 22x22.
    QPixmap held = cropToContent(ItemIcon::native(itemId));
    if (held.isNull()) {
        return;
    }

    const bool side = direction == Direction::LEFT || direction == Direction::RIGHT;
    const bool isTool = itemId == static_cast<uint16_t>(ItemId::PICKAXE) ||
                        itemId == static_cast<uint16_t>(ItemId::SHOVEL) ||
                        itemId == static_cast<uint16_t>(ItemId::SWORD) ||
                        itemId == static_cast<uint16_t>(ItemId::WATERING_CAN);
    if (isTool) {
        // Las herramientas originales miden 12-14 px: 13 px deja el mango legible sin que se
        // salga del frame de 16 px del personaje.
        held = held.scaled(13, 13, Qt::KeepAspectRatio, Qt::FastTransformation);
    } else if (held.width() > 16 || held.height() > 16) {
        held = held.scaled(16, 16, Qt::KeepAspectRatio, Qt::FastTransformation);
    } else if (held.width() > 12 || held.height() > 12) {
        held = held.scaled(12, 12, Qt::KeepAspectRatio, Qt::FastTransformation);
    }


    const int handX = (side ? 11 : 12) + (frame % 2);
    const int handY = side ? 23 : 24 + (frame % 2);
    int offsetX = -held.width() / 2;
    int offsetY = -held.height() / 2;
    if (isTool && itemId != static_cast<uint16_t>(ItemId::WATERING_CAN)) {
        offsetX = -2;
        offsetY = -held.height() + 3;
    }

    int dx = 0;
    int dy = 0;
    actionOffset(actionState, actionFrame, dx, dy);
    int angle = 0;
    if (actionState == 4 && actionFrame >= 0) {  // ATTACKING
        angle = ATTACK_ANGLES[std::clamp(actionFrame, 0, 3)];
    } else if (actionState == 7 && actionFrame >= 0) {  // WATERING
        angle = WATER_ANGLES[std::clamp(actionFrame, 0, 4)];
    }

    int dirAngle = side ? -35 : 0;
    if (!side && isTool && actionFrame < 0) {
        dirAngle = -50;
    }

    painter.save();
    if (direction == Direction::LEFT) {
        painter.translate(FRAME_WIDTH, 0);
        painter.scale(-1, 1);
    }
    painter.translate(dx, dy);
    // Rotamos alrededor de la mano, no del centro del torso: el objeto parece sostenido.
    painter.translate(handX, handY);
    painter.rotate(static_cast<qreal>(dirAngle + angle));
    painter.drawPixmap(offsetX, offsetY, held);
    painter.restore();
}
