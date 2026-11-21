#ifndef CAMERA_H
#define CAMERA_H

#include <cmath>

class Camera {
public:
    float x = 0.0f, y = 0.0f;
    int tilePx = 32;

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
};
#endif
