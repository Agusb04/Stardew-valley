#include "CharacterRenderer.h"

#include <QImage>
#include <QPainter>

#include "common/constants/ui/SpritesSizes.h"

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

QPixmap CharacterRenderer::compose(const CharacterConfig& config, Direction direction) const {
    QPixmap result(FRAME_WIDTH, FRAME_HEIGHT);
    result.fill(Qt::transparent);

    QPainter painter(&result);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);

    drawBody(painter, direction);
    drawPants(painter, config, direction);
    drawShirt(painter, config, direction);
    drawHair(painter, config, direction);
    drawHat(painter, config, direction);
    drawAccessory(painter, config, direction);

    return result;
}

void CharacterRenderer::drawBody(QPainter& painter, Direction direction) const {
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
    painter.drawPixmap(BODY_OFFSET_X, BODY_OFFSET_Y, bodySheet, 0, y, FRAME_WIDTH, FRAME_HEIGHT);
    painter.restore();
}

void CharacterRenderer::drawPants(QPainter& painter, const CharacterConfig& config,
                                  Direction direction) const {
    if (pantsSheet.isNull() || config.pantsIndex <= 0)
        return;

    const int style = (config.pantsIndex - 1) % PANTS_STYLES;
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
    painter.drawPixmap(PANTS_OFFSET_X, PANTS_OFFSET_Y, pantsSheet, x, y, PANTS_FRAME_WIDTH,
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
                                 Direction direction) const {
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

    // Se suma 'hatOffsetY' a la posición Y en pantalla
    painter.drawPixmap(HAIR_OFFSET_X, HAIR_OFFSET_Y + hatOffsetY, hairSheet, col * HAIR_W,
                       row * HAIR_H, HAIR_W, HAIR_H);
    painter.restore();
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
        case Direction::UP:
            srcY += 2 * HAT_H;
            break;
        case Direction::LEFT:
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
