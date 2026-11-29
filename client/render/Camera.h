#ifndef CAMERA_H
#define CAMERA_H

#include <algorithm>
#include <cmath>

class Camera {
public:
    float x = 0.0f, y = 0.0f;
    int tilePx = 48;

    // Convierte coordenadas de mundo (tiles) a pantalla (px)
    int toScreenX(float worldX, int viewportW) const {
        return static_cast<int>(std::floor((worldX - x) * tilePx)) + viewportW / 2;
    }
    int toScreenY(float worldY, int viewportH) const {
        return static_cast<int>(std::floor((worldY - y) * tilePx)) + viewportH / 2;
    }
    void centerOn(float worldX, float worldY) {
        x = worldX;
        y = worldY;
    }

    // Tope derecho/inferior de la cámara. El offset del viewport es una división entera y las
    // posiciones de pantalla se redondean hacia abajo, así que con la cámara justo en el borde el
    // último tile podía terminar 1 px antes del borde de la ventana y dejaba una línea del color de
    // fondo. Un píxel hacia adentro lo cubre siempre.
    float maxX(int zoneSize, float halfVisible) const {
        return static_cast<float>(zoneSize) - halfVisible - 1.0f / static_cast<float>(tilePx);
    }

    void clampTo(float worldX, float worldY, int zoneW, int zoneH, int viewportW, int viewportH) {
        if (tilePx <= 0) {
            x = worldX;
            y = worldY;
            return;
        }

        const float halfVisibleW = static_cast<float>(viewportW) / (2.0f * tilePx);
        const float halfVisibleH = static_cast<float>(viewportH) / (2.0f * tilePx);

        if (static_cast<float>(zoneW) <= 2.0f * halfVisibleW) {
            x = static_cast<float>(zoneW) / 2.0f;
        } else {
            x = std::clamp(worldX, halfVisibleW, std::max(halfVisibleW, maxX(zoneW, halfVisibleW)));
        }

        if (static_cast<float>(zoneH) <= 2.0f * halfVisibleH) {
            y = static_cast<float>(zoneH) / 2.0f;
        } else {
            y = std::clamp(worldY, halfVisibleH, std::max(halfVisibleH, maxX(zoneH, halfVisibleH)));
        }
    }
};
#endif
