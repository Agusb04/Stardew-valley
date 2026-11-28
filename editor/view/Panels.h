#pragma once

#include <QDockWidget>
#include <QPixmap>
#include <QSize>
#include <QString>
#include <QWidget>
#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

#include "common/map/MapData.h"
#include "common/map/SpriteCatalog.h"

class QLabel;
class QListWidget;
class QListWidgetItem;
class QMouseEvent;
class QPaintEvent;
class SpriteImages;
class TileAtlas;
class Tileset;

class TilePalette: public QWidget {
    Q_OBJECT

public:
    explicit TilePalette(const Tileset* tileset, QWidget* parent = nullptr);

    int selectedTile() const { return selected; }
    void setSelectedTile(int index);
    void setOfferedFilter(std::function<bool(int)> offered);

    QSize sizeHint() const override;

signals:
    void tileSelected(int index);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    const Tileset* tileset;
    QPixmap enlargedSheet;
    int selected = 1;
    std::function<bool(int)> isOffered;
};

class SpritePalette: public QWidget {
    Q_OBJECT

public:
    SpritePalette(const SpriteImages* images, SpriteCategory category, QWidget* parent = nullptr);

    void clearSelection();

signals:
    void spriteSelected(const QString& id);

private:
    void showSprite(QListWidgetItem* item);

    const SpriteImages* images;
    QListWidget* list;
    QLabel* preview;
    QLabel* info;
};

class PalettePanel: public QDockWidget {
public:
    PalettePanel(const TileAtlas& atlas, const SpriteImages* images, QWidget* parent = nullptr);

    int groundTile() const { return selectedGroundTile; }
    const QString& spriteId() const { return selectedSpriteId; }

    void clearSpriteSelection();
    void setOnSpriteChosen(std::function<void()> callback) { onSpriteChosen = std::move(callback); }

private:
    int selectedGroundTile = 1;
    QString selectedSpriteId;
    std::vector<SpritePalette*> spritePalettes;
    QLabel* chosenLabel = nullptr;
    std::function<void()> onSpriteChosen;
};

class ProblemsPanel: public QDockWidget {
public:
    explicit ProblemsPanel(QWidget* parent = nullptr);

    bool showProblems(const WorldMap* map, std::size_t maxPlayers);

private:
    QListWidget* list;
};
