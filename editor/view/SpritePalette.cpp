#include "editor/view/SpritePalette.h"

#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QSize>
#include <QVBoxLayout>
#include <algorithm>
#include <vector>

#include "editor/view/SpriteImages.h"

namespace {

// Lado de las miniaturas de la lista, en píxeles.
constexpr int THUMBNAIL_SIZE = 64;

// Cuánto se agranda como máximo un sprite en la vista grande.
constexpr int MAX_PREVIEW_ZOOM = 4;

// Alto mínimo reservado para la vista grande, así el panel no salta al cambiar de sprite.
constexpr int PREVIEW_HEIGHT = 200;

// Dato que se guarda en cada renglón de la lista: la posición del sprite en la tabla.
constexpr int SPRITE_INDEX_ROLE = Qt::UserRole;

}  // namespace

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

    // Un renglón por cada sprite de esta categoría.
    const std::vector<SpriteDefinition>& sprites = allSprites();
    for (std::size_t i = 0; i < sprites.size(); ++i) {
        const SpriteDefinition& sprite = sprites[i];
        if (sprite.category != category) {
            continue;
        }
        QListWidgetItem* item = new QListWidgetItem(QString::fromStdString(sprite.name), list);
        item->setData(SPRITE_INDEX_ROLE, static_cast<int>(i));
        // Alto de la fila: lo justo para que entre la miniatura (si no, las miniaturas se pisan).
        item->setSizeHint(QSize(0, THUMBNAIL_SIZE + 4));

        // La miniatura: si el sprite es más grande que el cuadro, se achica; si es más chico, se
        // agranda en un número entero de veces para que el pixel art no quede borroso.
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
    list->setCurrentItem(nullptr);  // avisa con currentItemChanged, pero showSprite ignora "nada"
    preview->clear();
    info->setText(QStringLiteral("Elegí un sprite de la lista para verlo en grande."));
}

void SpritePalette::showSprite(QListWidgetItem* item) {
    if (item == nullptr || !item->data(SPRITE_INDEX_ROLE).isValid()) {
        return;  // no hay nada elegido
    }
    const SpriteDefinition& sprite =
            allSprites()[static_cast<std::size_t>(item->data(SPRITE_INDEX_ROLE).toInt())];

    const QPixmap pixmap = images->pixmap(sprite);
    if (pixmap.isNull()) {
        preview->setText(QStringLiteral("No se encontró la imagen:\n%1")
                                 .arg(QString::fromStdString(sprite.sheet)));
    } else {
        // Se agranda para verlo bien, pero sin pasarse del tamaño del cuadro.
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
