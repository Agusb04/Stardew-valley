#include "editor/view/EditorToolBar.h"

#include <QAction>
#include <QActionGroup>
#include <QInputDialog>
#include <QStringList>
#include <memory>
#include <utility>
#include <vector>

#include "common/map/SpriteCatalog.h"
#include "common/map/ZoneCatalog.h"
#include "editor/view/Panels.h"
#include "editor/view/ZoneView.h"

namespace {
ToolFactory always(std::shared_ptr<const ToolHandler> tool) {
    return [tool]() { return tool; };
}
}  // namespace

EditorToolBar::EditorToolBar(const PalettePanel& palette, Hooks hooks, QWidget* parent):
        QToolBar(QStringLiteral("Herramientas"), parent),
        palette(palette),
        hooks(std::move(hooks)),
        group(new QActionGroup(this)) {
    setMovable(false);

    QAction* first = addToolButton(QStringLiteral("Pintar suelo"),
                                   QStringLiteral("Pone en la celda el tile de suelo elegido"),
                                   true, [this]() -> std::shared_ptr<const ToolHandler> {
                                       return std::make_shared<PaintHandler>(
                                               LayerId::GROUND,
                                               static_cast<uint16_t>(this->palette.groundTile()));
                                   });
    addToolButton(QStringLiteral("Balde"),
                  QStringLiteral("Rellena con el suelo elegido toda la zona conectada del mismo "
                                 "tipo"),
                  false, [this]() -> std::shared_ptr<const ToolHandler> {
                      return std::make_shared<FillHandler>(
                              LayerId::GROUND, static_cast<uint16_t>(this->palette.groundTile()));
                  });

    addSeparator();
    addToolButton(QStringLiteral("Bloquear paso"),
                  QStringLiteral("Marca la celda como bloqueada (no se puede caminar)"), true,
                  always(std::make_shared<PaintHandler>(LayerId::COLLISION, 1)));
    addToolButton(QStringLiteral("Liberar paso"),
                  QStringLiteral("Marca la celda como libre (se puede caminar)"), true,
                  always(std::make_shared<PaintHandler>(LayerId::COLLISION, 0)));

    addSeparator();
    addToolButton(QStringLiteral("Sacar marcador"),
                  QStringLiteral("Saca un marcador suelto (los que no vienen de un sprite)"), false,
                  always(std::make_shared<RemoveMarkerHandler>()));

    addSeparator();
    placeSpriteAction = addToolButton(
            QStringLiteral("Colocar sprite"),
            QStringLiteral("Coloca el sprite elegido en la paleta. El fantasma se pone rojo si no "
                           "se puede poner ahí"),
            false, [this]() { return makePlaceSpriteTool(); }, SpriteToolMode::PLACE);
    addToolButton(
            QStringLiteral("Mover sprite"),
            QStringLiteral("Agarrá un objeto, arrastralo y soltalo en otro lugar"), false,
            []() -> std::shared_ptr<const ToolHandler> { return nullptr; }, SpriteToolMode::MOVE);
    addToolButton(QStringLiteral("Borrar sprite"),
                  QStringLiteral("Saca el objeto entero (y, si es un edificio, sus marcadores)"),
                  false, always(std::make_shared<RemoveSpriteHandler>()));

    first->trigger();
}

void EditorToolBar::choosePlaceSprite() {
    if (placeSpriteAction != nullptr) {
        placeSpriteAction->trigger();
    }
}

QAction* EditorToolBar::addToolButton(const QString& name, const QString& help, bool dragPaints,
                                      ToolFactory factory, SpriteToolMode mode) {
    QAction* action = addAction(name);
    action->setCheckable(true);
    action->setToolTip(help);
    group->addAction(action);
    connect(action, &QAction::triggered, this, [this, name, dragPaints, factory, mode]() {
        currentTool = factory;
        currentToolDrags = dragPaints;
        currentMode = mode;
        if (hooks.toolChosen) {
            hooks.toolChosen(name);
        }
    });
    return action;
}

std::shared_ptr<const ToolHandler> EditorToolBar::makePlaceSpriteTool() {
    if (palette.spriteId().isEmpty()) {
        return nullptr;
    }
    const SpriteDefinition* sprite = findSprite(palette.spriteId().toStdString());
    if (sprite == nullptr) {
        return nullptr;
    }

    std::optional<Destination> destination;
    const bool linksSomewhere = sprite->createsMarker == MarkerType::DOOR ||
                                sprite->createsMarker == MarkerType::STAIRS;
    if (linksSomewhere && !sprite->leadsToBuilding) {
        destination = askDestination(*sprite);
        if (!destination.has_value()) {
            return nullptr;
        }
    }
    return std::make_shared<PlaceSpriteHandler>(palette.spriteId().toStdString(), destination);
}

std::optional<Destination> EditorToolBar::askDestination(const SpriteDefinition& sprite) {
    QStringList names;
    std::vector<ZoneId> zones;
    for (const ZoneInfo& info: zoneCatalog()) {
        names.append(zoneTabTitle(info));
        zones.push_back(ZoneId{info.type, 0});
    }
    const std::size_t dungeonLevels = hooks.dungeonLevels ? hooks.dungeonLevels() : 0;
    for (std::size_t level = 1; level <= dungeonLevels; ++level) {
        names.append(QStringLiteral("Mazmorra, nivel %1").arg(level));
        zones.push_back(ZoneId{MapZone::DUNGEON, static_cast<uint8_t>(level)});
    }

    const QString what = sprite.createsMarker == MarkerType::STAIRS ? QStringLiteral("escalera") :
                                                                      QStringLiteral("puerta");
    bool accepted = false;
    const QString chosen = QInputDialog::getItem(
            this, QStringLiteral("Destino de la %1").arg(what),
            QStringLiteral("¿A dónde lleva esta %1?\n(El jugador aparece al frente (abajo) de la "
                           "%1 que vuelve, en el destino.)")
                    .arg(what),
            names, lastDestinationChoice, false, &accepted);
    if (!accepted) {
        return std::nullopt;
    }
    lastDestinationChoice = static_cast<int>(names.indexOf(chosen));
    return zones[static_cast<std::size_t>(lastDestinationChoice)];
}
