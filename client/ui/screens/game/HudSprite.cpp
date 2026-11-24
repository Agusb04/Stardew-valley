#include "HudSprite.h"

#include <QColor>
#include <QFont>
#include <QPainter>
#include <QPixmap>
#include <algorithm>
#include <utility>

#include "TextureCache.h"

namespace {
constexpr int SCALE = 4;
}

QImage renderHudImage(uint16_t day, uint8_t hour, uint8_t minute, uint32_t gold, uint16_t hp,
                      uint16_t maxHp, uint16_t energy, uint16_t maxEnergy) {
    QImage image(HudSprite::WIDTH, HudSprite::HEIGHT, QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    QPainter painter(&image);

    const QPixmap clock("assets/Menu/clock.png");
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
    // Aguja completa, apoyada por su BASE (el eje del sprite) en el centro del dial.
    // En 6:00 apunta abajo (180°); en 2:00 arriba (360°), subiendo por el lado izquierdo.
    const QPixmap needle =
            clock.copy(72, 0, 8, 26).scaled(32, 104, Qt::IgnoreAspectRatio, Qt::FastTransformation);
    const qreal angle = 180.0 + progress * 180.0;
    painter.save();
    painter.translate(78, 52);  // centro del dial escalado 4x
    painter.rotate(angle);
    painter.drawPixmap(-16, -104, needle);  // base en el eje, punta hacia afuera
    painter.restore();

    const QFont font("Sans", 15, QFont::Bold);
    painter.setFont(font);
    painter.setPen(QColor(70, 35, 10));
    painter.drawText(QRect(164, 16, 116, 36), Qt::AlignCenter,
                     QString("Día %1 — Primavera").arg(day));
    painter.drawText(QRect(56, 104, 224, 64), Qt::AlignCenter,
                     QString("%1:%2").arg(hour, 2, 10, QChar('0')).arg(minute, 2, 10, QChar('0')));

    const QString goldText = QString("%1").arg(gold).rightJustified(8, '0').right(8);
    const QFont goldFont("Sans", 14, QFont::Bold);
    painter.setFont(goldFont);
    painter.setPen(QColor(70, 35, 10));
    for (int i = 0; i < 8; ++i) {
        painter.drawText(QRect(32 + 2 * SCALE + i * 27 + 4, 184, 24, 44), Qt::AlignCenter,
                         goldText.mid(i, 1));
    }

    const auto bar = [&painter](int y, const QString& label, uint16_t value, uint16_t maximum,
                                const QColor& color) {
        const QFont labelFont("Sans", 10, QFont::Bold);
        painter.setFont(labelFont);
        painter.setPen(QColor(255, 255, 255));
        painter.drawText(QRect(8, y, 70, 20), Qt::AlignLeft | Qt::AlignVCenter, label);

        const QRect track(80, y, 194, 20);
        painter.fillRect(track, QColor(50, 42, 36));
        const float ratio =
                maximum > 0 ? std::clamp(static_cast<float>(value) / maximum, 0.0F, 1.0F) : 0.0F;
        if (ratio > 0.0F) {
            painter.fillRect(QRect(track.x(), track.y(), static_cast<int>(track.width() * ratio),
                                   track.height()),
                             color);
        }
        painter.setPen(Qt::NoPen);
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(track);
        painter.setPen(QColor(255, 255, 255));
        painter.drawText(track, Qt::AlignCenter, QString("%1/%2").arg(value).arg(maximum));
    };
    bar(240, "VIDA", hp, maxHp, QColor(190, 55, 55));
    bar(268, "ENERGIA", energy, maxEnergy, QColor(70, 165, 80));

    painter.end();
    return image;
}

void HudSprite::load(SDL2pp::Renderer& renderer) { renderer_ = &renderer; }

SDL2pp::Texture* HudSprite::get(uint16_t day, uint8_t hour, uint8_t minute, uint32_t gold,
                                uint16_t hp, uint16_t maxHp, uint16_t energy, uint16_t maxEnergy) {
    const Key key{day, hour, minute, gold, hp, maxHp, energy, maxEnergy};
    if (texture_ == nullptr || key_ != key) {
        texture_ = textureFromImage(
                *renderer_, renderHudImage(day, hour, minute, gold, hp, maxHp, energy, maxEnergy));
        key_ = key;
    }
    return texture_.get();
}

void HudSprite::shutdown() {
    texture_.reset();
    renderer_ = nullptr;
    key_ = Key{};
}
