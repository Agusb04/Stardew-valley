#pragma once

#include <QString>
#include <QToolBar>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>

#include "editor/controller/Tools.h"

class PalettePanel;
class QAction;
class QActionGroup;
struct SpriteDefinition;

using ToolFactory = std::function<std::shared_ptr<const ToolHandler>()>;

enum class SpriteToolMode { NONE, PLACE, MOVE };

class EditorToolBar: public QToolBar {
public:
    struct Hooks {
        std::function<std::size_t()> dungeonLevels;
        std::function<void(const QString&)> toolChosen;
    };

    EditorToolBar(const PalettePanel& palette, Hooks hooks, QWidget* parent = nullptr);

    bool hasTool() const { return static_cast<bool>(currentTool); }
    std::shared_ptr<const ToolHandler> makeTool() const { return currentTool(); }
    bool dragPaints() const { return currentToolDrags; }
    SpriteToolMode mode() const { return currentMode; }

    void choosePlaceSprite();

private:
    QAction* addToolButton(const QString& name, const QString& help, bool dragPaintsTool,
                           ToolFactory factory, SpriteToolMode toolMode = SpriteToolMode::NONE);
    std::shared_ptr<const ToolHandler> makePlaceSpriteTool();
    std::optional<Destination> askDestination(const SpriteDefinition& sprite);

    const PalettePanel& palette;
    Hooks hooks;
    QActionGroup* group;
    QAction* placeSpriteAction = nullptr;

    ToolFactory currentTool;
    bool currentToolDrags = false;
    SpriteToolMode currentMode = SpriteToolMode::NONE;
    int lastDestinationChoice = 0;
};
