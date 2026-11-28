#pragma once

#include <QHash>
#include <QPixmap>
#include <QString>

#include "common/map/SpriteCatalog.h"

class SpriteImages {
public:

    explicit SpriteImages(const QString& assetsDir): assetsDir(assetsDir) {}

    QPixmap pixmap(const SpriteDefinition& sprite) const;

private:
    QString assetsDir;

    mutable QHash<QString, QPixmap> sheets;
    mutable QHash<QString, QPixmap> cropped;
};
