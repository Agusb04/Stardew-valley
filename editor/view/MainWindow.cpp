#include "editor/view/MainWindow.h"

#include <QAction>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QStatusBar>
#include <QStringList>
#include <QTabWidget>
#include <algorithm>
#include <exception>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "common/config/config_loader.h"
#include "common/map/MapSerializer.h"
#include "common/map/SpritePlacement.h"
#include "common/map/ZoneCatalog.h"
#include "editor/controller/NewWorld.h"
#include "editor/controller/Tools.h"
#include "editor/view/EditorToolBar.h"
#include "editor/view/Panels.h"
#include "editor/view/SpriteImages.h"
#include "editor/view/TileAtlas.h"
#include "editor/view/Tileset.h"
#include "editor/view/WorldMapView.h"
#include "editor/view/ZoneView.h"

namespace {

const char* const OBJECT_TILESET_FILE = "Farm/Environment/objects_01_16x16.png";

bool sameZone(const ZoneId& a, const ZoneId& b) { return a.zone == b.zone && a.level == b.level; }

QString findAssetsDir() {
    const QStringList candidates = {QCoreApplication::applicationDirPath() + "/assets",
                                    QDir::currentPath() + "/assets"};
    const auto found = std::find_if(candidates.begin(), candidates.end(),
                                    [](const QString& dir) { return QDir(dir).exists(); });
    return found != candidates.end() ? *found : QString();
}

}  // namespace

MainWindow::MainWindow(): tabs(new QTabWidget(this)), cellLabel(new QLabel(this)) {
    setWindowTitle(QStringLiteral("Editor de mapas"));
    resize(1300, 800);
    setCentralWidget(tabs);

    createMenus();
    loadAssets();

    palette = new PalettePanel(*groundAtlas, spriteImages.get(), this);
    addDockWidget(Qt::RightDockWidgetArea, palette);

    EditorToolBar::Hooks hooks;
    hooks.dungeonLevels = [this]() {
        return editor.has_value() ? editor->map().dungeon.size() : std::size_t{0};
    };
    hooks.toolChosen = [this](const QString& name) { onToolChosen(name); };
    toolBar = new EditorToolBar(*palette, std::move(hooks), this);
    addToolBar(toolBar);
    palette->setOnSpriteChosen([this]() { toolBar->choosePlaceSprite(); });

    problems = new ProblemsPanel(this);
    addDockWidget(Qt::BottomDockWidgetArea, problems);

    statusBar()->addPermanentWidget(cellLabel);
    if (!groundAtlas->isLoaded() || !objectTileset->isLoaded()) {
        statusBar()->showMessage(
                QStringLiteral("No se encontraron las imágenes de los tiles (carpeta assets): "
                               "se dibujan colores de prueba"));
    } else {
        statusBar()->showMessage(QStringLiteral("Abrí un mundo con Archivo > Abrir"));
    }
}

MainWindow::~MainWindow() = default;

void MainWindow::createMenus() {
    QMenu* fileMenu = menuBar()->addMenu(QStringLiteral("&Archivo"));
    QAction* newAction = fileMenu->addAction(QStringLiteral("&Nuevo mundo..."));
    newAction->setShortcut(QKeySequence::New);
    connect(newAction, &QAction::triggered, this, [this]() { createWorld(); });

    QAction* openAction = fileMenu->addAction(QStringLiteral("&Abrir..."));
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, [this]() { askForFileAndOpen(); });

    saveAction = fileMenu->addAction(QStringLiteral("&Guardar"));
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, [this]() { save(); });

    saveAsAction = fileMenu->addAction(QStringLiteral("Guardar &como..."));
    saveAsAction->setShortcut(QKeySequence::SaveAs);
    connect(saveAsAction, &QAction::triggered, this, [this]() { saveAs(); });

    fileMenu->addSeparator();
    QAction* quitAction = fileMenu->addAction(QStringLiteral("&Salir"));
    quitAction->setShortcut(QKeySequence::Quit);
    connect(quitAction, &QAction::triggered, this, &QWidget::close);

    QMenu* viewMenu = menuBar()->addMenu(QStringLiteral("&Ver"));
    QAction* collisionAction = viewMenu->addAction(QStringLiteral("Ver &colisión"));
    collisionAction->setCheckable(true);
    collisionAction->setChecked(collisionVisible);
    connect(collisionAction, &QAction::toggled, this, [this](bool visible) {
        collisionVisible = visible;
        for (const ZoneTab& tab: zoneTabs) {
            tab.view->setCollisionVisible(visible);
        }
    });

    QMenu* editMenu = menuBar()->addMenu(QStringLiteral("&Editar"));
    undoAction = editMenu->addAction(QStringLiteral("&Deshacer"));
    undoAction->setShortcut(QKeySequence::Undo);
    connect(undoAction, &QAction::triggered, this, [this]() { undo(); });

    redoAction = editMenu->addAction(QStringLiteral("&Rehacer"));
    redoAction->setShortcuts({QKeySequence::Redo, QKeySequence(QStringLiteral("Ctrl+Y"))});
    connect(redoAction, &QAction::triggered, this, [this]() { redo(); });
    updateActions();
}

void MainWindow::loadAssets() {
    const QString assets = findAssetsDir();
    groundAtlas = std::make_unique<TileAtlas>(assets);
    spriteImages = std::make_unique<SpriteImages>(assets);
    objectTileset = std::make_unique<Tileset>(assets + "/" + OBJECT_TILESET_FILE);

    try {
        maxPlayers = ConfigLoader::load(QCoreApplication::applicationDirPath().toStdString() +
                                        "/config/game.toml")
                             .game.max_players;
    } catch (const std::exception&) {
        maxPlayers = 4;
    }
}

void MainWindow::askForFileAndOpen() {
    if (!confirmDiscardChanges()) {
        return;
    }
    const QString path =
            QFileDialog::getOpenFileName(this, QStringLiteral("Abrir mundo"), QString(),
                                         QStringLiteral("Mundos (*.toml);;Todos los archivos (*)"));
    if (!path.isEmpty()) {
        openMap(path);
    }
}

void MainWindow::openMap(const QString& path) {
    WorldMap map;
    try {
        map = MapSerializer::load(path.toStdString());
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("No se pudo abrir el mundo"),
                              QString::fromStdString(error.what()));
        return;
    }
    showMap(std::move(map), path);
}

void MainWindow::createWorld() {
    if (!confirmDiscardChanges()) {
        return;
    }
    bool accepted = false;
    const QString name = QInputDialog::getText(this, QStringLiteral("Nuevo mundo"),
                                               QStringLiteral("Nombre del mundo:"),
                                               QLineEdit::Normal, QString(), &accepted)
                                 .trimmed();
    if (!accepted) {
        return;
    }
    if (name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Nuevo mundo"),
                             QStringLiteral("El mundo necesita un nombre."));
        return;
    }
    showMap(createNewWorld(name.toStdString()), QString());
}

void MainWindow::showMap(WorldMap map, const QString& path) {
    const QString mapName = QString::fromStdString(map.name);
    const std::size_t dungeonLevels = map.dungeon.size();

    editor.emplace(std::move(map));
    currentPath = path;

    while (tabs->count() > 0) {
        const std::unique_ptr<QWidget> old(tabs->widget(0));
        tabs->removeTab(0);
    }
    zoneTabs.clear();

    worldView = new WorldMapView();
    tabs->addTab(worldView, QStringLiteral("Mapa mundi"));
    connect(worldView, &WorldMapView::zoneActivated, this,
            [this](MapZone zone) { onZoneActivated(zone); });

    for (const ZoneInfo& info: zoneCatalog()) {
        addZoneTab(zoneTabTitle(info), ZoneId{info.type, 0});
    }
    for (std::size_t level = 1; level <= dungeonLevels; ++level) {
        addZoneTab(QStringLiteral("Mazmorra %1").arg(level),
                   ZoneId{MapZone::DUNGEON, static_cast<uint8_t>(level)});
    }

    updateActions();
    if (path.isEmpty()) {
        statusBar()->showMessage(
                QStringLiteral("Mundo nuevo \"%1\" (todavía sin guardar)").arg(mapName));
    } else {
        statusBar()->showMessage(QStringLiteral("Mundo \"%1\" (%2)").arg(mapName, path));
    }
}

bool MainWindow::save() {
    if (!editor.has_value()) {
        return false;
    }
    if (currentPath.isEmpty()) {
        return saveAs();
    }
    return saveTo(currentPath);
}

bool MainWindow::saveAs() {
    if (!editor.has_value()) {
        return false;
    }
    QString path =
            QFileDialog::getSaveFileName(this, QStringLiteral("Guardar mundo"), currentPath,
                                         QStringLiteral("Mundos (*.toml);;Todos los archivos (*)"));
    if (path.isEmpty()) {
        return false;
    }
    if (QFileInfo(path).suffix().isEmpty()) {
        path += QStringLiteral(".toml");
    }
    return saveTo(path);
}

bool MainWindow::saveTo(const QString& path) {
    try {
        MapSerializer::save(editor->map(), path.toStdString());
    } catch (const std::exception& error) {
        QMessageBox::critical(this, QStringLiteral("No se pudo guardar el mundo"),
                              QString::fromStdString(error.what()));
        return false;
    }
    currentPath = path;
    editor->markSaved();
    updateActions();
    if (worldIsValid) {
        statusBar()->showMessage(QStringLiteral("Guardado en %1").arg(path), 5000);
    } else {
        statusBar()->showMessage(QStringLiteral("Guardado en %1 (el mundo todavía tiene problemas: "
                                                "mirá el panel de abajo)")
                                         .arg(path),
                                 5000);
    }
    return true;
}

bool MainWindow::confirmDiscardChanges() {
    if (!editor.has_value() || !editor->isModified()) {
        return true;
    }
    const QMessageBox::StandardButton answer = QMessageBox::question(
            this, QStringLiteral("Cambios sin guardar"),
            QStringLiteral("El mundo tiene cambios sin guardar. ¿Querés guardarlos?"),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
    if (answer == QMessageBox::Save) {
        return save();
    }
    return answer == QMessageBox::Discard;
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (confirmDiscardChanges()) {
        event->accept();
    } else {
        event->ignore();
    }
}

void MainWindow::addZoneTab(const QString& title, const ZoneId& id) {
    ZoneView* view = new ZoneView();
    tabs->addTab(view, title);
    zoneTabs.push_back(ZoneTab{id, view});
    view->setCollisionVisible(collisionVisible);
    redrawZone(id);

    connect(view, &ZoneView::cellHovered, this,
            [this, title, id](int x, int y) { onCellHovered(title, id, x, y); });
    connect(view, &ZoneView::cellClicked, this,
            [this, id](int x, int y) { onCellClicked(id, x, y); });
    connect(view, &ZoneView::cellDragged, this,
            [this, id](int x, int y) { onCellDragged(id, x, y); });
    connect(view, &ZoneView::strokeFinished, this, [this]() { onStrokeFinished(); });
}

void MainWindow::onZoneActivated(MapZone zone) {
    for (const ZoneTab& tab: zoneTabs) {
        // cppcheck-suppress useStlAlgorithm
        if (tab.id.zone == zone && tab.id.level == 0) {
            tabs->setCurrentWidget(tab.view);
            return;
        }
    }
}

void MainWindow::redrawZone(const ZoneId& id) {
    const Zone* zone = editor->map().findZone(id.zone, id.level);
    for (const ZoneTab& tab: zoneTabs) {
        if (zone != nullptr && sameZone(tab.id, id)) {
            tab.view->showZone(*zone, groundAtlas.get(), objectTileset.get(), spriteImages.get());
        }
    }
}

void MainWindow::onToolChosen(const QString& name) {
    movingIndex.reset();
    hideAllGhosts();
    statusBar()->showMessage(QStringLiteral("Herramienta: %1").arg(name), 3000);
}

void MainWindow::onCellHovered(const QString& title, const ZoneId& id, int x, int y) {
    lastCellX = x;
    lastCellY = y;
    if (x < 0) {
        cellLabel->clear();
        updateGhost(id, -1, -1);
        return;
    }
    QString text = QStringLiteral("%1: celda (%2, %3)").arg(title).arg(x).arg(y);
    const QString problem = updateGhost(id, x, y);
    if (!problem.isEmpty()) {
        text += QStringLiteral(" - %1").arg(problem);
    }
    cellLabel->setText(text);
}

void MainWindow::onCellClicked(const ZoneId& id, int x, int y) {
    if (!editor.has_value()) {
        return;
    }
    if (toolBar->mode() == SpriteToolMode::MOVE) {
        const Zone* zone = editor->map().findZone(id.zone, id.level);
        const std::optional<std::size_t> index =
                zone != nullptr ? spriteIndexAt(*zone, x, y) : std::nullopt;
        if (!index.has_value()) {
            return;
        }
        movingIndex = index;
        movingZone = id;
        const PlacedSprite& grabbed = zone->sprites[*index];
        lastCellX = grabbed.x;
        lastCellY = grabbed.y + grabbed.height - 1;
        updateGhost(id, lastCellX, lastCellY);
        return;
    }

    editor->beginStroke();
    applyTool(id, x, y);

    if (!toolBar->dragPaints()) {
        editor->endStroke();
        updateActions();
    }
}

void MainWindow::onCellDragged(const ZoneId& id, int x, int y) {
    if (movingIndex.has_value()) {
        updateGhost(id, x, y);
        return;
    }
    if (!editor.has_value() || !toolBar->dragPaints()) {
        return;
    }
    applyTool(id, x, y);
}

void MainWindow::onStrokeFinished() {
    if (!editor.has_value()) {
        return;
    }
    if (movingIndex.has_value()) {
        const ZoneId zone = movingZone;
        const MoveSpriteHandler move(*movingIndex);
        movingIndex.reset();
        hideAllGhosts();
        if (lastCellX >= 0 && editor->use(move, zone, lastCellX, lastCellY)) {
            redrawZone(zone);
        }
        updateActions();
        return;
    }
    editor->endStroke();
    updateActions();
}

void MainWindow::applyTool(const ZoneId& id, int x, int y) {
    if (!toolBar->hasTool()) {
        return;
    }
    if (toolBar->mode() == SpriteToolMode::PLACE && !palette->spriteId().isEmpty()) {
        const Zone* zone = editor->map().findZone(id.zone, id.level);
        const SpriteDefinition* sprite = findSprite(palette->spriteId().toStdString());
        if (zone != nullptr && sprite != nullptr) {
            const SpriteFootprint footprint = footprintFromBottomLeft(*sprite, x, y);
            const auto problem =
                    placementProblem(*zone, *sprite, footprint.left, footprint.top, std::nullopt);
            if (problem.has_value()) {
                statusBar()->showMessage(QString::fromStdString(*problem), 4000);
                return;
            }
        }
    }
    const std::shared_ptr<const ToolHandler> tool = toolBar->makeTool();
    if (tool == nullptr) {
        return;
    }
    if (editor->use(*tool, id, x, y)) {
        redrawZone(id);
        if (toolBar->mode() == SpriteToolMode::PLACE) {
            clearSpriteSelection();
        }
    }
}

QString MainWindow::updateGhost(const ZoneId& id, int x, int y) {
    const auto tab =
            std::find_if(zoneTabs.begin(), zoneTabs.end(),
                         [&id](const ZoneTab& candidate) { return sameZone(candidate.id, id); });
    ZoneView* view = tab != zoneTabs.end() ? tab->view : nullptr;
    const Zone* zone = editor.has_value() ? editor->map().findZone(id.zone, id.level) : nullptr;
    if (view == nullptr || zone == nullptr) {
        return QString();
    }

    const SpriteDefinition* sprite = nullptr;
    std::optional<std::size_t> ignore;
    if (toolBar->mode() == SpriteToolMode::PLACE && !palette->spriteId().isEmpty()) {
        sprite = findSprite(palette->spriteId().toStdString());
    } else if (toolBar->mode() == SpriteToolMode::MOVE && movingIndex.has_value() &&
               sameZone(movingZone, id) && *movingIndex < zone->sprites.size()) {
        sprite = findSprite(zone->sprites[*movingIndex].sprite);
        ignore = movingIndex;
    }
    if (sprite == nullptr || x < 0) {
        view->hideGhost();
        return QString();
    }

    const SpriteFootprint footprint = footprintFromBottomLeft(*sprite, x, y);
    const std::optional<std::string> problem =
            placementProblem(*zone, *sprite, footprint.left, footprint.top, ignore);
    view->showGhost(spriteImages->pixmap(*sprite), sprite->widthCells, sprite->heightCells, x, y,
                    !problem.has_value());
    return problem.has_value() ? QString::fromStdString(*problem) : QString();
}

void MainWindow::hideAllGhosts() {
    for (const ZoneTab& tab: zoneTabs) {
        tab.view->hideGhost();
    }
}

void MainWindow::clearSpriteSelection() {
    palette->clearSpriteSelection();
    hideAllGhosts();
}

void MainWindow::undo() {
    if (!editor.has_value()) {
        return;
    }
    const std::optional<ZoneId> changed = editor->undo();
    if (changed.has_value()) {
        redrawZone(*changed);
    }
    updateActions();
}

void MainWindow::redo() {
    if (!editor.has_value()) {
        return;
    }
    const std::optional<ZoneId> changed = editor->redo();
    if (changed.has_value()) {
        redrawZone(*changed);
    }
    updateActions();
}

void MainWindow::updateActions() {
    undoAction->setEnabled(editor.has_value() && editor->canUndo());
    redoAction->setEnabled(editor.has_value() && editor->canRedo());
    saveAction->setEnabled(editor.has_value());
    saveAsAction->setEnabled(editor.has_value());

    QString title = QStringLiteral("Editor de mapas");
    if (editor.has_value()) {
        const QString file = currentPath.isEmpty() ? QStringLiteral("(sin guardar)") :
                                                     QFileInfo(currentPath).fileName();
        title = QStringLiteral("%1%2 - Editor de mapas")
                        .arg(file, editor->isModified() ? QStringLiteral(" *") : QString());
    }
    setWindowTitle(title);

    if (editor.has_value() && worldView != nullptr) {
        worldView->showWorld(editor->map());
    }

    if (problems != nullptr) {
        worldIsValid =
                problems->showProblems(editor.has_value() ? &editor->map() : nullptr, maxPlayers);
    }
}
