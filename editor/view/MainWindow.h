#pragma once

#include <QMainWindow>
#include <QString>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

#include "editor/controller/MapEditor.h"

class EditorToolBar;
class PalettePanel;
class ProblemsPanel;
class QAction;
class QCloseEvent;
class QLabel;
class QTabWidget;
class SpriteImages;
class TileAtlas;
class Tileset;
class WorldMapView;
class ZoneView;

class MainWindow: public QMainWindow {
public:
    MainWindow();
    ~MainWindow() override;

    void closeEvent(QCloseEvent* event) override;

    void openMap(const QString& path);

private:
    struct ZoneTab {
        ZoneId id;
        ZoneView* view;
    };

    void createMenus();
    void loadAssets();

    void askForFileAndOpen();
    void createWorld();
    void showMap(WorldMap map, const QString& path);
    bool save();
    bool saveAs();
    bool saveTo(const QString& path);
    bool confirmDiscardChanges();

    void addZoneTab(const QString& title, const ZoneId& id);
    void redrawZone(const ZoneId& id);
    void onZoneActivated(MapZone zone);

    void onToolChosen(const QString& name);
    void onCellHovered(const QString& title, const ZoneId& id, int x, int y);
    void onCellClicked(const ZoneId& id, int x, int y);
    void onCellDragged(const ZoneId& id, int x, int y);
    void onStrokeFinished();
    void applyTool(const ZoneId& id, int x, int y);

    QString updateGhost(const ZoneId& id, int x, int y);
    void hideAllGhosts();
    void clearSpriteSelection();

    void undo();
    void redo();
    void updateActions();

    QTabWidget* tabs;
    QLabel* cellLabel;
    QAction* undoAction = nullptr;
    QAction* redoAction = nullptr;
    QAction* saveAction = nullptr;
    QAction* saveAsAction = nullptr;

    PalettePanel* palette = nullptr;
    ProblemsPanel* problems = nullptr;
    EditorToolBar* toolBar = nullptr;

    std::size_t maxPlayers = 4;
    bool worldIsValid = false;
    QString currentPath;

    std::unique_ptr<TileAtlas> groundAtlas;
    std::unique_ptr<Tileset> objectTileset;
    std::unique_ptr<SpriteImages> spriteImages;

    std::optional<std::size_t> movingIndex;
    ZoneId movingZone{MapZone::FARM, 0};
    int lastCellX = -1;
    int lastCellY = -1;

    bool collisionVisible = true;

    std::optional<MapEditor> editor;
    std::vector<ZoneTab> zoneTabs;
    WorldMapView* worldView = nullptr;
};
