#include "editor/view/Panels.h"

#include <QColor>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "common/map/MapValidator.h"
#include "common/map/TileSheets.h"
#include "editor/view/SpriteImages.h"
#include "editor/view/TileAtlas.h"
#include "editor/view/Tileset.h"

namespace {
constexpr int ZOOM = 2;
constexpr int THUMBNAIL_SIZE = 64;
constexpr int MAX_PREVIEW_ZOOM = 4;
constexpr int PREVIEW_HEIGHT = 200;
constexpr int SPRITE_INDEX_ROLE = Qt::UserRole;
constexpr int PALETTE_MIN_WIDTH = 780;
constexpr int SECTIONS_WIDTH = 190;

const SpriteCategory SPRITE_CATEGORIES[] = {
        SpriteCategory::BUILDINGS,  SpriteCategory::DOORS,           SpriteCategory::STAIRS,
        SpriteCategory::BEDS,       SpriteCategory::TREES,           SpriteCategory::BUSHES,
        SpriteCategory::DECORATION, SpriteCategory::SIGNS,           SpriteCategory::FENCES,
        SpriteCategory::NPCS,       SpriteCategory::DUNGEON_OBJECTS, SpriteCategory::TRAPS,
        SpriteCategory::FURNITURE};
}  // namespace

TilePalette::TilePalette(const Tileset* tileset, QWidget* parent):
        QWidget(parent),
        tileset(tileset),
        enlargedSheet(tileset->sheet().scaled(tileset->sheet().size() * ZOOM, Qt::IgnoreAspectRatio,
                                              Qt::FastTransformation)) {}

void TilePalette::setSelectedTile(int index) {
    selected = index;
    update();
}

void TilePalette::setOfferedFilter(std::function<bool(int)> offered) {
    isOffered = std::move(offered);
    update();
}

QSize TilePalette::sizeHint() const { return enlargedSheet.size(); }

void TilePalette::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.fillRect(rect(), QColor(45, 45, 45));
    painter.drawPixmap(0, 0, enlargedSheet);

    const int cell = Tileset::TILE_SIZE * ZOOM;
    painter.setPen(QPen(QColor(255, 255, 255, 40)));
    for (int column = 0; column <= tileset->columns(); ++column) {
        painter.drawLine(column * cell, 0, column * cell, tileset->rows() * cell);
    }
    for (int row = 0; row <= tileset->rows(); ++row) {
        painter.drawLine(0, row * cell, tileset->columns() * cell, row * cell);
    }

    if (isOffered) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(20, 20, 20, 190));
        for (int row = 0; row < tileset->rows(); ++row) {
            for (int column = 0; column < tileset->columns(); ++column) {
                if (!isOffered(row * tileset->columns() + column + 1)) {
                    painter.drawRect(column * cell, row * cell, cell, cell);
                }
            }
        }
    }

    if (selected < 1) {
        return;
    }
    const int position = selected - 1;
    const int column = position % tileset->columns();
    const int row = position / tileset->columns();
    painter.setPen(QPen(QColor(255, 220, 0), 2));
    painter.drawRect(column * cell + 1, row * cell + 1, cell - 2, cell - 2);
}

void TilePalette::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        return;
    }
    const int cell = Tileset::TILE_SIZE * ZOOM;
    const int column = event->pos().x() / cell;
    const int row = event->pos().y() / cell;
    if (column < 0 || row < 0 || column >= tileset->columns() || row >= tileset->rows()) {
        return;
    }
    const int index = row * tileset->columns() + column + 1;
    if (isOffered && !isOffered(index)) {
        return;
    }
    selected = index;
    update();
    emit tileSelected(selected);
}

SpritePalette::SpritePalette(const SpriteImages* images, SpriteCategory category, QWidget* parent):
        QWidget(parent),
        images(images),
        list(new QListWidget(this)),
        preview(new QLabel(this)),
        info(new QLabel(this)) {
    list->setIconSize(QSize(THUMBNAIL_SIZE, THUMBNAIL_SIZE));

    preview->setAlignment(Qt::AlignCenter);
    preview->setMinimumHeight(PREVIEW_HEIGHT);
    preview->setStyleSheet(QStringLiteral("background-color: #3c3c3c;"));
    info->setWordWrap(true);
    info->setText(QStringLiteral("Elegí un sprite de la lista para verlo en grande."));

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(list, 4);
    layout->addWidget(preview, 2);
    layout->addWidget(info);

    const std::vector<SpriteDefinition>& sprites = allSprites();
    for (std::size_t i = 0; i < sprites.size(); ++i) {
        const SpriteDefinition& sprite = sprites[i];
        if (sprite.category != category) {
            continue;
        }
        QListWidgetItem* item = new QListWidgetItem(QString::fromStdString(sprite.name), list);
        item->setData(SPRITE_INDEX_ROLE, static_cast<int>(i));
        item->setSizeHint(QSize(0, THUMBNAIL_SIZE + 4));

        const QPixmap pixmap = images->pixmap(sprite);
        if (!pixmap.isNull()) {
            const int longest = std::max(pixmap.width(), pixmap.height());
            const int zoom = std::max(1, THUMBNAIL_SIZE / longest);
            const QPixmap thumbnail =
                    longest > THUMBNAIL_SIZE ?
                            pixmap.scaled(THUMBNAIL_SIZE, THUMBNAIL_SIZE, Qt::KeepAspectRatio,
                                          Qt::SmoothTransformation) :
                            pixmap.scaled(pixmap.size() * zoom, Qt::KeepAspectRatio,
                                          Qt::FastTransformation);
            item->setIcon(QIcon(thumbnail));
        }
    }

    connect(list, &QListWidget::currentItemChanged, this,
            [this](QListWidgetItem* current) { showSprite(current); });
}

void SpritePalette::clearSelection() {
    list->clearSelection();
    list->setCurrentItem(nullptr);
    preview->clear();
    info->setText(QStringLiteral("Elegí un sprite de la lista para verlo en grande."));
}

void SpritePalette::showSprite(QListWidgetItem* item) {
    if (item == nullptr || !item->data(SPRITE_INDEX_ROLE).isValid()) {
        return;
    }
    const SpriteDefinition& sprite =
            allSprites()[static_cast<std::size_t>(item->data(SPRITE_INDEX_ROLE).toInt())];

    const QPixmap pixmap = images->pixmap(sprite);
    if (pixmap.isNull()) {
        preview->setText(QStringLiteral("No se encontró la imagen:\n%1")
                                 .arg(QString::fromStdString(sprite.sheet)));
    } else {
        const int zoom =
                std::clamp(std::min(360 / pixmap.width(), PREVIEW_HEIGHT / pixmap.height()), 1,
                           MAX_PREVIEW_ZOOM);
        preview->setPixmap(
                pixmap.scaled(pixmap.size() * zoom, Qt::KeepAspectRatio, Qt::FastTransformation));
    }

    QString text =
            QStringLiteral("%1 (%2)\nOcupa %3 x %4 celdas (imagen de %5 x %6 píxeles)")
                    .arg(QString::fromStdString(sprite.name), QString::fromStdString(sprite.id))
                    .arg(sprite.widthCells)
                    .arg(sprite.heightCells)
                    .arg(sprite.sourceWidth)
                    .arg(sprite.sourceHeight);
    if (sprite.hasDoor()) {
        text += QStringLiteral(
                        "\nPuerta en la celda (%1, %2), contando desde la esquina de arriba a la "
                        "izquierda del edificio")
                        .arg(sprite.doorCellX)
                        .arg(sprite.doorCellY);
    }
    info->setText(text);

    emit spriteSelected(QString::fromStdString(sprite.id));
}

PalettePanel::PalettePanel(const TileAtlas& atlas, const SpriteImages* images, QWidget* parent):
        QDockWidget(QStringLiteral("Paleta"), parent) {
    setFeatures(QDockWidget::NoDockWidgetFeatures);
    if (atlas.isLoaded()) {
        selectedGroundTile = atlas.firstUsedTile();
    }

    QWidget* content = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(content);
    chosenLabel = new QLabel(content);

    QListWidget* sections = new QListWidget(content);
    sections->setFixedWidth(SECTIONS_WIDTH);
    QStackedWidget* pages = new QStackedWidget(content);
    connect(sections, &QListWidget::currentRowChanged, pages, &QStackedWidget::setCurrentIndex);
    QHBoxLayout* row = new QHBoxLayout();
    row->addWidget(sections);
    row->addWidget(pages, 1);
    layout->addLayout(row, 1);
    layout->addWidget(chosenLabel);
    auto addSection = [sections, pages](const QString& title, QWidget* page) {
        sections->addItem(title);
        pages->addWidget(page);
    };

    auto groundPalettes = std::make_shared<std::vector<TilePalette*>>();
    const std::vector<TileSheet>& sheets = groundTileSheets();
    for (std::size_t i = 0; i < sheets.size(); ++i) {
        const TileSheet& sheet = sheets[i];
        const QString title = QString::fromStdString(sheet.name);
        const Tileset& image = atlas.sheetImage(i);
        if (!image.isLoaded()) {
            addSection(title, new QLabel(QStringLiteral("No se encontró la imagen")));
            continue;
        }
        TilePalette* palette = new TilePalette(&image);
        palette->setOfferedFilter(
                [&sheet](int localIndex) { return isTileOffered(sheet, localIndex); });
        groundPalettes->push_back(palette);
        const TileSheet* chosenSheet = sheetOfTile(selectedGroundTile);
        palette->setSelectedTile(chosenSheet == &sheet ? localTileIndex(sheet, selectedGroundTile) :
                                                         0);
        QScrollArea* scroll = new QScrollArea();
        scroll->setWidget(palette);
        addSection(title, scroll);

        connect(palette, &TilePalette::tileSelected, this,
                [this, &sheet, palette, groundPalettes, title](int localIndex) {
                    selectedGroundTile = globalTileNumber(sheet, localIndex);
                    for (TilePalette* other: *groundPalettes) {
                        if (other != palette) {
                            other->setSelectedTile(0);
                        }
                    }
                    chosenLabel->setText(QStringLiteral("Suelo, hoja \"%1\": tile %2 (número en el "
                                                        "mapa: %3)")
                                                 .arg(title)
                                                 .arg(localIndex)
                                                 .arg(selectedGroundTile));
                });
    }

    for (const SpriteCategory category: SPRITE_CATEGORIES) {
        SpritePalette* palette = new SpritePalette(images, category);
        spritePalettes.push_back(palette);
        addSection(QString::fromStdString(spriteCategoryName(category)), palette);
        connect(palette, &SpritePalette::spriteSelected, this, [this, palette](const QString& id) {
            selectedSpriteId = id;
            for (SpritePalette* other: spritePalettes) {
                if (other != palette) {
                    other->clearSelection();
                }
            }
            chosenLabel->setText(QStringLiteral("Sprite elegido: %1").arg(id));
            if (onSpriteChosen) {
                onSpriteChosen();
            }
        });
    }
    sections->setCurrentRow(0);
    chosenLabel->setText(QStringLiteral("Elegí un tile y pintá con la herramienta"));

    setWidget(content);
    setMinimumWidth(PALETTE_MIN_WIDTH);
}

void PalettePanel::clearSpriteSelection() {
    selectedSpriteId.clear();
    for (SpritePalette* palette: spritePalettes) {
        palette->clearSelection();
    }
    chosenLabel->setText(
            QStringLiteral("Sprite colocado. Elegí otro en la pestaña Sprites para seguir "
                           "colocando."));
}

ProblemsPanel::ProblemsPanel(QWidget* parent):
        QDockWidget(QStringLiteral("Problemas del mundo"), parent), list(new QListWidget(this)) {
    setFeatures(QDockWidget::NoDockWidgetFeatures);
    list->setWordWrap(true);
    list->setMinimumHeight(120);
    setWidget(list);
}

bool ProblemsPanel::showProblems(const WorldMap* map, std::size_t maxPlayers) {
    list->clear();
    if (map == nullptr) {
        setWindowTitle(QStringLiteral("Problemas del mundo"));
        return false;
    }

    const std::vector<std::string> errors = MapValidator::validate(*map, maxPlayers);
    if (errors.empty()) {
        setWindowTitle(QStringLiteral("Problemas del mundo: ninguno"));
        QListWidgetItem* ok = new QListWidgetItem(
                QStringLiteral("El mundo es válido: no falta nada para poder jugarlo."), list);
        ok->setForeground(QColor(40, 150, 60));
        return true;
    }
    setWindowTitle(QStringLiteral("Problemas del mundo (%1)").arg(errors.size()));
    for (const std::string& error: errors) {
        new QListWidgetItem(QString::fromStdString(error), list);
    }
    return false;
}
