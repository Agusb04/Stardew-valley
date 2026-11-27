#include "HudSprite.h"

#include <QColor>
#include <QFont>
#include <QPainter>
#include <QPixmap>
#include <algorithm>
#include <utility>

#include "TextureCache.h"
#include "ui/utils/UiTheme.h"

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

    // El panel de texto del reloj empieza a la derecha del dial (x ~116 en 4x). Centrar ahí, no
    // en todo el sprite, evita que el día se coma el dial y que se corte en el borde derecho.
    const QRect textBox(116, 6, 164, 34);
    const QFont dayFont = UiTheme::font(9, true);
    painter.setFont(dayFont);
    painter.setPen(QColor(70, 35, 10));
    painter.drawText(textBox, Qt::AlignCenter, QString("Día %1 · Primavera").arg(day));

    const QFont timeFont = UiTheme::font(15, true);
    painter.setFont(timeFont);
    painter.drawText(QRect(116, 96, 164, 60), Qt::AlignCenter,
                     QString("%1:%2").arg(hour, 2, 10, QChar('0')).arg(minute, 2, 10, QChar('0')));

    const QString goldText = QString("%1").arg(gold).rightJustified(8, '0').right(8);
    const QFont goldFont = UiTheme::font(9, true);
    painter.setFont(goldFont);
    painter.setPen(QColor(70, 35, 10));
    // Casillas del sprite del reloj: 8 cajas de 6 px en el original, en x=16,22,28... Escaladas
    // 4x quedan en 64, 88, 112... de 24 px. El número se centra dentro de cada caja.
    constexpr int SLOT_W = 24;
    constexpr int START_X = 64;
    for (int i = 0; i < 8; ++i) {
        painter.drawText(QRect(START_X + i * SLOT_W, 184, SLOT_W, 44), Qt::AlignCenter,
                         goldText.mid(i, 1));
    }

    const auto bar = [&painter](int y, const QString& label, uint16_t value, uint16_t maximum,
                                const QColor& color) {
        const QRect track(76, y, 198, 18);
        painter.fillRect(track, QColor(46, 38, 32));
        const float ratio =
                maximum > 0 ? std::clamp(static_cast<float>(value) / maximum, 0.0F, 1.0F) : 0.0F;
        if (ratio > 0.0F) {
            painter.fillRect(
                    QRect(track.x() + 1, track.y() + 1,
                          static_cast<int>((track.width() - 2) * ratio), track.height() - 2),
                    color);
        }
        painter.setPen(QColor(20, 14, 10));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(track);

        // Misma fuente y alineación para etiqueta y número: antes la etiqueta quedaba pegada al
        // reloj y el valor no coincidía con la barra.
        const QFont font = UiTheme::font(11, true);
        painter.setFont(font);
        painter.setPen(QColor(70, 35, 10));
        painter.drawText(QRect(6, y - 1, 66, 20), Qt::AlignRight | Qt::AlignVCenter, label);
        painter.setPen(QColor(255, 255, 255));
        painter.drawText(track.adjusted(2, 0, -2, 0), Qt::AlignRight | Qt::AlignVCenter,
                         QString("%1/%2").arg(value).arg(maximum));
    };
    bar(240, "VIDA", hp, maxHp, QColor(190, 55, 55));
    bar(266, "ENERGIA", energy, maxEnergy, QColor(70, 165, 80));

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
