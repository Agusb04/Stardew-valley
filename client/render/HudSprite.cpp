#include "HudSprite.h"

#include <QColor>
#include <QFont>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QPoint>
#include <QString>
#include <algorithm>
#include <utility>

#include "TextureCache.h"
#include "common/constants/ui/UIConstants.h"
#include "ui/widgets/UiTheme.h"

namespace {
constexpr int SCALE = 4;
}

QImage renderHudImage(uint16_t day, uint8_t hour, uint8_t minute, uint32_t gold) {
    QImage image(HudSprite::WIDTH, HudSprite::HEIGHT, QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    QPainter painter(&image);

    const QPixmap clock(UIPaths::Hud::CLOCK);
    if (clock.isNull()) {
        return image;
    }

    // Los dos huecos del centro son transparentes: los iconos van detrás del cuerpo.
    const auto icon = [&](int srcX, int dstX) {
        painter.drawPixmap(dstX, 16 * SCALE,
                           clock.copy(srcX, 0, 12, 8)
                                   .scaled(12 * SCALE, 8 * SCALE, Qt::IgnoreAspectRatio,
                                           Qt::FastTransformation));
    };
    icon(93, 29 * SCALE);
    icon(106, 53 * SCALE);

    painter.drawPixmap(
            0, 0,
            clock.copy(0, 0, 71, 59)
                    .scaled(71 * SCALE, 59 * SCALE, Qt::IgnoreAspectRatio, Qt::FastTransformation));

    const int gameHour = hour < 6 ? hour + 24 : hour;
    const float elapsed = static_cast<float>(gameHour - 6) + minute / 60.0F;
    const float progress = std::clamp(elapsed / 20.0F, 0.0F, 1.0F);

    // El dial original es un círculo de ~20 px de radio centrado en (19.7, 19.5). Escalado 4x
    // el eje cae en (79, 78). El sprite de la aguja tiene 26 px de alto pero solo los primeros
    // 19 px tienen contenido: recortamos ese relleno transparente para que la BASE visible
    // quede exactamente sobre el eje en lugar de flotar 32 px arriba.
    const QPixmap needle =
            clock.copy(72, 0, 8, 19).scaled(32, 76, Qt::IgnoreAspectRatio, Qt::FastTransformation);
    const qreal angle = 180.0 + progress * 180.0;
    painter.save();
    painter.translate(79, 78);
    painter.rotate(angle);
    painter.drawPixmap(-16, -75, needle);  // fila 18 del sprite (la base) sobre el eje
    painter.restore();

    const QRect textBox(116, 6, 164, 34);
    painter.setFont(UiTheme::font(9, true));
    painter.setPen(QColor(70, 35, 10));
    painter.drawText(textBox, Qt::AlignCenter, QString("Día %1 · Primavera").arg(day));

    painter.setFont(UiTheme::font(15, true));
    painter.drawText(QRect(116, 96, 164, 60), Qt::AlignCenter,
                     QString("%1:%2").arg(hour, 2, 10, QChar('0')).arg(minute, 2, 10, QChar('0')));

    const QString goldText = QString("%1").arg(gold).rightJustified(8, '0').right(8);
    painter.setFont(UiTheme::font(9, true));
    painter.setPen(QColor(70, 35, 10));
    constexpr int SLOT_W = 24;
    constexpr int START_X = 64;
    for (int i = 0; i < 8; ++i) {
        painter.drawText(QRect(START_X + i * SLOT_W, 184, SLOT_W, 44), Qt::AlignCenter,
                         goldText.mid(i, 1));
    }

    painter.end();
    return image;
}

QImage renderBarsImage(uint16_t hp, uint16_t maxHp, uint16_t energy, uint16_t maxEnergy) {
    QImage image(HudSprite::BARS_WIDTH, HudSprite::BARS_HEIGHT, QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    QPainter painter(&image);

    const auto themed = [](const char* color) { return QColor(QString::fromLatin1(color)); };
    const QColor parchment = themed(UiTheme::PARCHMENT);
    const QColor wood = themed(UiTheme::BORDER);
    const QColor goldTone = themed(UiTheme::GOLD);

    // No hay sprites de corazón/energía en assets: se dibujan con la misma paleta del tema.
    const auto drawHeart = [&painter, &wood](const QPoint& center, const QColor& fill) {
        QPainterPath path;
        path.moveTo(center.x(), center.y() + 4);
        path.cubicTo(center.x() - 7, center.y() - 2, center.x() - 4, center.y() - 7, center.x(),
                     center.y() - 3);
        path.cubicTo(center.x() + 4, center.y() - 7, center.x() + 7, center.y() - 2, center.x(),
                     center.y() + 4);
        painter.setPen(QPen(wood, 1));
        painter.setBrush(fill);
        painter.drawPath(path);
    };

    const auto drawBolt = [&painter, &wood](const QPoint& center, const QColor& fill) {
        QPainterPath path;
        path.moveTo(center.x() + 1, center.y() - 6);
        path.lineTo(center.x() - 4, center.y() + 1);
        path.lineTo(center.x(), center.y() + 1);
        path.lineTo(center.x() - 1, center.y() + 6);
        path.lineTo(center.x() + 5, center.y() - 2);
        path.lineTo(center.x() + 1, center.y() - 2);
        path.closeSubpath();
        painter.setPen(QPen(wood, 1));
        painter.setBrush(fill);
        painter.drawPath(path);
    };

    // Dos barras "paradas", una al lado de la otra. El relleno sube desde abajo; el icono va
    // arriba y el número abajo, para que no se pierda la lectura al estar en vertical.
    const auto bar = [&painter, &parchment, &wood, &goldTone, &drawHeart, &drawBolt](
                             int x, uint16_t value, uint16_t maximum, const QColor& dark,
                             const QColor& light, bool isEnergy) {
        const QRect track(x + 7, 28, 30, 130);
        const QRect frame = track.adjusted(-4, -4, 4, 4);

        painter.fillRect(frame, parchment);
        painter.setPen(QPen(wood, 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(frame, 6, 6);

        QPainterPath clip;
        clip.addRoundedRect(track, 4, 4);
        painter.save();
        painter.setClipPath(clip);
        painter.fillRect(track, QColor(59, 43, 32));

        const float ratio =
                maximum > 0 ? std::clamp(static_cast<float>(value) / maximum, 0.0F, 1.0F) : 0.0F;
        if (ratio > 0.0F) {
            QLinearGradient gradient(track.topLeft(), track.bottomLeft());
            gradient.setColorAt(0.0, light);
            gradient.setColorAt(0.55, light);
            gradient.setColorAt(1.0, dark);
            QRect filled = track;
            filled.setHeight(static_cast<int>(track.height() * ratio));
            filled.moveBottom(track.bottom());
            painter.fillRect(filled, gradient);
            painter.fillRect(QRect(track.x(), track.y(), 3, track.height()),
                             QColor(255, 245, 210, 70));
            painter.fillRect(QRect(track.right() - 3, track.y(), 3, track.height()),
                             QColor(35, 20, 10, 65));
        }
        painter.restore();

        painter.setPen(QPen(goldTone, 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(track, 4, 4);

        const QPoint iconCenter(x + 7 + track.width() / 2, 14);
        if (isEnergy) {
            drawBolt(iconCenter, light);
        } else {
            drawHeart(iconCenter, light);
        }

        // Solo el valor actual: el máximo ya está implícito en el tamaño de la barra.
        const QString valueText = QString::number(value);
        painter.setFont(UiTheme::font(9, true));
        painter.setPen(QColor(35, 20, 10));
        painter.drawText(QRect(x, 164, 44, 18), Qt::AlignCenter, valueText);
    };

    bar(2, hp, maxHp, QColor(158, 47, 36), QColor(226, 98, 74), false);
    bar(50, energy, maxEnergy, QColor(54, 125, 62), QColor(122, 190, 104), true);

    painter.end();
    return image;
}

void HudSprite::load(SDL2pp::Renderer& renderer) { renderer_ = &renderer; }

SDL2pp::Texture* HudSprite::get(uint16_t day, uint8_t hour, uint8_t minute, uint32_t gold) {
    const ClockKey key{day, hour, minute, gold};
    if (texture_ == nullptr || clockKey_ != key) {
        texture_ = textureFromImage(*renderer_, renderHudImage(day, hour, minute, gold));
        clockKey_ = key;
    }
    return texture_.get();
}

SDL2pp::Texture* HudSprite::getBars(uint16_t hp, uint16_t maxHp, uint16_t energy,
                                    uint16_t maxEnergy) {
    const BarsKey key{hp, maxHp, energy, maxEnergy};
    if (barsTexture_ == nullptr || barsKey_ != key) {
        barsTexture_ = textureFromImage(*renderer_, renderBarsImage(hp, maxHp, energy, maxEnergy));
        barsKey_ = key;
    }
    return barsTexture_.get();
}

void HudSprite::shutdown() {
    texture_.reset();
    barsTexture_.reset();
    renderer_ = nullptr;
    clockKey_ = ClockKey{};
    barsKey_ = BarsKey{};
}
