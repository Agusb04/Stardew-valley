#include "editor/view/MainWindow.h"

#include <QAction>
#include <QActionGroup>
#include <QCloseEvent>
#include <QColor>
#include <QCoreApplication>
#include <QDir>
#include <QDockWidget>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStringList>
#include <QTabWidget>
#include <QToolBar>
#include <QVBoxLayout>
#include <algorithm>
#include <exception>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "common/config/config_loader.h"
#include "common/map/MapSerializer.h"
#include "common/map/MapValidator.h"
#include "common/map/SpritePlacement.h"
#include "common/map/TileSheets.h"
#include "common/map/ZoneCatalog.h"
#include "editor/controller/NewWorld.h"
#include "editor/controller/SpriteTools.h"
#include "editor/controller/Tools.h"
#include "editor/view/SpriteImages.h"
#include "editor/view/SpritePalette.h"
#include "editor/view/TileAtlas.h"
#include "editor/view/TilePalette.h"
#include "editor/view/Tileset.h"
#include "editor/view/WorldMapView.h"
#include "editor/view/ZoneView.h"

namespace {

// Imagen del tileset de objetos (la capa de objetos de tiles sueltos), dentro de la carpeta assets.
// Las hojas de suelo están en TileSheets.h.
const char* const OBJECT_TILESET_FILE = "Farm/Environment/objects_01_16x16.png";

bool sameZone(const ZoneId& a, const ZoneId& b) { return a.zone == b.zone && a.level == b.level; }

// El título de la pestaña de una zona (y su nombre en la lista de destinos): el nombre del catálogo
// con la inicial en mayúscula, y entre paréntesis si es exterior o interior.
QString zoneTabTitle(const ZoneInfo& info) {
    QString title = QString::fromStdString(info.label);
    title[0] = title[0].toUpper();
    return title + (info.kind == ZoneKind::OUTDOOR ? QStringLiteral(" (exterior)") :
                                                     QStringLiteral(" (interior)"));
}

// Busca la carpeta "assets". CMake la copia al lado del ejecutable; si no está ahí, se prueba en la
// carpeta desde donde se lanzó el programa. Devuelve vacío si no la encuentra.
QString findAssetsDir() {
    const QStringList candidates = {QCoreApplication::applicationDirPath() + "/assets",
                                    QDir::currentPath() + "/assets"};
    const auto found = std::find_if(candidates.begin(), candidates.end(),
                                    [](const QString& dir) { return QDir(dir).exists(); });
    return found != candidates.end() ? *found : QString();
}

// Receta para herramientas que no dependen de nada: siempre devuelve la misma herramienta.
ToolFactory always(std::shared_ptr<const ToolHandler> tool) {
    return [tool]() { return tool; };
}

}  // namespace

MainWindow::MainWindow():
        tabs(new QTabWidget(this)),
        cellLabel(new QLabel(this)),
        undoAction(nullptr),
        redoAction(nullptr),
        saveAction(nullptr),
        saveAsAction(nullptr),
        problemsDock(nullptr),
        problemsList(nullptr) {
    setWindowTitle(QStringLiteral("Editor de mapas"));
    resize(1300, 800);
    setCentralWidget(tabs);

    // Menú Archivo
    QMenu* fileMenu = menuBar()->addMenu(QStringLiteral("&Archivo"));
    QAction* newAction = fileMenu->addAction(QStringLiteral("&Nuevo mundo..."));
    newAction->setShortcut(QKeySequence::New);  // Ctrl+N
    connect(newAction, &QAction::triggered, this, [this]() { createWorld(); });

    QAction* openAction = fileMenu->addAction(QStringLiteral("&Abrir..."));
    openAction->setShortcut(QKeySequence::Open);  // Ctrl+O
    connect(openAction, &QAction::triggered, this, [this]() { askForFileAndOpen(); });

    saveAction = fileMenu->addAction(QStringLiteral("&Guardar"));
    saveAction->setShortcut(QKeySequence::Save);  // Ctrl+S
    connect(saveAction, &QAction::triggered, this, [this]() { save(); });

    saveAsAction = fileMenu->addAction(QStringLiteral("Guardar &como..."));
    saveAsAction->setShortcut(QKeySequence::SaveAs);  // Ctrl+Shift+S
    connect(saveAsAction, &QAction::triggered, this, [this]() { saveAs(); });

    fileMenu->addSeparator();
    QAction* quitAction = fileMenu->addAction(QStringLiteral("&Salir"));
    quitAction->setShortcut(QKeySequence::Quit);  // Ctrl+Q
    connect(quitAction, &QAction::triggered, this, &QWidget::close);

    // Menú Ver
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

    // Menú Editar
    QMenu* editMenu = menuBar()->addMenu(QStringLiteral("&Editar"));
    undoAction = editMenu->addAction(QStringLiteral("&Deshacer"));
    undoAction->setShortcut(QKeySequence::Undo);  // Ctrl+Z
    connect(undoAction, &QAction::triggered, this, [this]() { undo(); });

    redoAction = editMenu->addAction(QStringLiteral("&Rehacer"));
    redoAction->setShortcuts({QKeySequence::Redo, QKeySequence(QStringLiteral("Ctrl+Y"))});
    connect(redoAction, &QAction::triggered, this, [this]() { redo(); });
    updateActions();

    // Los dibujos: se cargan antes de armar la paleta y las herramientas, que los usan.
    const QString assets = findAssetsDir();
    groundAtlas = std::make_unique<TileAtlas>(assets);
    spriteImages = std::make_unique<SpriteImages>(assets);
    objectTileset = std::make_unique<Tileset>(assets + "/" + OBJECT_TILESET_FILE);
    if (groundAtlas->isLoaded()) {
        selectedGroundTile = groundAtlas->firstUsedTile();
    }

    // La cantidad máxima de jugadores sale del archivo de configuración del juego, que CMake copia
    // al lado del ejecutable. Si no se puede leer, queda el valor por defecto.
    try {
        maxPlayers = ConfigLoader::load(QCoreApplication::applicationDirPath().toStdString() +
                                        "/config/game.toml")
                             .game.max_players;
    } catch (const std::exception&) {
        // se usa el valor por defecto (4)
    }

    createPalette();
    createToolBar();
    createProblemsPanel();

    statusBar()->addPermanentWidget(cellLabel);  // queda siempre visible a la derecha
    if (!groundAtlas->isLoaded() || !objectTileset->isLoaded()) {
        statusBar()->showMessage(
                QStringLiteral("No se encontraron las imágenes de los tiles (carpeta assets): "
                               "se dibujan colores de prueba"));
    } else {
        statusBar()->showMessage(QStringLiteral("Abrí un mundo con Archivo > Abrir"));
    }
}

MainWindow::~MainWindow() = default;

void MainWindow::createProblemsPanel() {
    problemsDock = new QDockWidget(QStringLiteral("Problemas del mundo"), this);
    problemsDock->setFeatures(
            QDockWidget::NoDockWidgetFeatures);  // fijo: no se cierra ni se despega
    problemsList = new QListWidget(problemsDock);
    problemsList->setWordWrap(true);
    problemsList->setMinimumHeight(120);
    problemsDock->setWidget(problemsList);
    addDockWidget(Qt::BottomDockWidgetArea, problemsDock);
}

void MainWindow::updateProblems() {
    if (problemsList == nullptr) {
        return;  // el panel todavía no se creó (pasa durante el arranque de la ventana)
    }
    problemsList->clear();
    worldIsValid = false;
    if (!editor.has_value()) {
        problemsDock->setWindowTitle(QStringLiteral("Problemas del mundo"));
        return;
    }

    // El validador devuelve un mensaje por cada cosa que le falta o está mal al mundo.
    const std::vector<std::string> errors = MapValidator::validate(editor->map(), maxPlayers);
    if (errors.empty()) {
        worldIsValid = true;
        problemsDock->setWindowTitle(QStringLiteral("Problemas del mundo: ninguno"));
        QListWidgetItem* ok = new QListWidgetItem(
                QStringLiteral("El mundo es válido: no falta nada para poder jugarlo."),
                problemsList);
        ok->setForeground(QColor(40, 150, 60));
        return;
    }
    problemsDock->setWindowTitle(QStringLiteral("Problemas del mundo (%1)").arg(errors.size()));
    for (const std::string& error: errors) {
        new QListWidgetItem(QString::fromStdString(error), problemsList);
    }
}

void MainWindow::createPalette() {
    // Un panel acoplado a la derecha, dividido en pestañas por sección: primero los tiles de
    // paredes y suelos (una pestaña por hoja) y después los objetos, que son todos sprites (una
    // pestaña por categoría: edificios, árboles, arbustos...).
    QDockWidget* dock = new QDockWidget(QStringLiteral("Paleta"), this);
    dock->setFeatures(QDockWidget::NoDockWidgetFeatures);  // fijo: no se cierra ni se despega
    QWidget* content = new QWidget(dock);
    QVBoxLayout* layout = new QVBoxLayout(content);
    QLabel* chosenLabel = new QLabel(content);

    // A la izquierda, la lista de secciones; a la derecha, la paleta de la sección elegida. Se usa
    // una lista (y no pestañas) porque son muchas secciones y en pestañas no entran.
    QListWidget* sections = new QListWidget(content);
    sections->setFixedWidth(190);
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

    // Las paletas de las hojas de suelo. Al elegir un tile en una, las demás se desmarcan, porque
    // solo puede haber un tile de suelo elegido a la vez.
    auto groundPalettes = std::make_shared<std::vector<TilePalette*>>();
    const std::vector<TileSheet>& sheets = groundTileSheets();
    for (std::size_t i = 0; i < sheets.size(); ++i) {
        const TileSheet& sheet = sheets[i];
        const QString title = QString::fromStdString(sheet.name);
        const Tileset& image = groundAtlas->sheetImage(i);
        if (!image.isLoaded()) {
            addSection(title, new QLabel(QStringLiteral("No se encontró la imagen")));
            continue;
        }
        TilePalette* palette = new TilePalette(&image);
        palette->setOfferedFilter(
                [&sheet](int localIndex) { return isTileOffered(sheet, localIndex); });
        groundPalettes->push_back(palette);
        // Solo la primera hoja arranca con un tile marcado (el elegido por defecto).
        const TileSheet* chosenSheet = sheetOfTile(selectedGroundTile);
        palette->setSelectedTile(chosenSheet == &sheet ? localTileIndex(sheet, selectedGroundTile) :
                                                         0);
        QScrollArea* scroll = new QScrollArea();
        scroll->setWidget(palette);
        addSection(title, scroll);

        connect(palette, &TilePalette::tileSelected, this,
                [this, &sheet, palette, groundPalettes, chosenLabel, title](int localIndex) {
                    selectedGroundTile = globalTileNumber(sheet, localIndex);
                    for (TilePalette* other: *groundPalettes) {
                        if (other != palette) {
                            other->setSelectedTile(0);  // se desmarca
                        }
                    }
                    chosenLabel->setText(QStringLiteral("Suelo, hoja \"%1\": tile %2 (número en el "
                                                        "mapa: %3)")
                                                 .arg(title)
                                                 .arg(localIndex)
                                                 .arg(selectedGroundTile));
                });
    }

    // Una pestaña por cada categoría de sprites. Al elegir un sprite en una, se desmarca el de las
    // demás, porque solo puede haber un sprite elegido a la vez.
    paletteLabel = chosenLabel;
    const SpriteCategory categories[] = {
            SpriteCategory::BUILDINGS,  SpriteCategory::DOORS,          SpriteCategory::STAIRS,
            SpriteCategory::BEDS,       SpriteCategory::TREES,          SpriteCategory::BUSHES,
            SpriteCategory::DECORATION, SpriteCategory::SIGNS,          SpriteCategory::FENCES,
            SpriteCategory::NPCS,       SpriteCategory::DUNGEON_OBJECTS};
    for (const SpriteCategory category: categories) {
        SpritePalette* palette = new SpritePalette(spriteImages.get(), category);
        spritePalettes.push_back(palette);
        addSection(QString::fromStdString(spriteCategoryName(category)), palette);
        connect(palette, &SpritePalette::spriteSelected, this,
                [this, palette, chosenLabel](const QString& id) {
                    selectedSpriteId = id;
                    for (SpritePalette* other: spritePalettes) {
                        if (other != palette) {
                            other->clearSelection();
                        }
                    }
                    chosenLabel->setText(QStringLiteral("Sprite elegido: %1").arg(id));
                    if (placeSpriteAction != nullptr) {
                        placeSpriteAction->trigger();  // elegir un sprite activa "Colocar sprite"
                    }
                });
    }
    sections->setCurrentRow(0);
    chosenLabel->setText(QStringLiteral("Elegí un tile y pintá con la herramienta"));

    dock->setWidget(content);
    dock->setMinimumWidth(780);  // la paleta es la imagen agrandada al doble: 512 píxeles, y las
                                 // pestañas necesitan lugar
    addDockWidget(Qt::RightDockWidgetArea, dock);
}

void MainWindow::createToolBar() {
    QToolBar* bar = addToolBar(QStringLiteral("Herramientas"));
    bar->setMovable(false);
    QActionGroup* group = new QActionGroup(this);  // hace que solo un botón esté elegido a la vez

    // Suelo y objetos: son la misma herramienta (PaintHandler) con otra capa y otro valor. El valor
    // es el tile que esté elegido en la paleta en el momento del click (por eso se arma ahí).
    QAction* first =
            addToolButton(bar, group, QStringLiteral("Pintar suelo"),
                          QStringLiteral("Pone en la celda el tile de suelo elegido"), true,
                          [this]() -> std::shared_ptr<const ToolHandler> {
                              return std::make_shared<PaintHandler>(
                                      LayerId::GROUND, static_cast<uint16_t>(selectedGroundTile));
                          });
    addToolButton(bar, group, QStringLiteral("Balde"),
                  QStringLiteral("Rellena con el suelo elegido toda la zona conectada del mismo "
                                 "tipo"),
                  false, [this]() -> std::shared_ptr<const ToolHandler> {
                      return std::make_shared<FillHandler>(
                              LayerId::GROUND, static_cast<uint16_t>(selectedGroundTile));
                  });

    bar->addSeparator();
    addToolButton(bar, group, QStringLiteral("Bloquear paso"),
                  QStringLiteral("Marca la celda como bloqueada (no se puede caminar)"), true,
                  always(std::make_shared<PaintHandler>(LayerId::COLLISION, 1)));
    addToolButton(bar, group, QStringLiteral("Liberar paso"),
                  QStringLiteral("Marca la celda como libre (se puede caminar)"), true,
                  always(std::make_shared<PaintHandler>(LayerId::COLLISION, 0)));

    // Los marcadores (puertas, escaleras, camas, comerciantes y cabañas) ya no se ponen con botones
    // propios: son sprites que se eligen en la paleta y crean su marcador al colocarlos.
    bar->addSeparator();
    addToolButton(
            bar, group, QStringLiteral("Sacar marcador"),
            QStringLiteral("Saca un marcador suelto (los que no vienen de un sprite, como los de "
                           "mapas viejos)"),
            false, always(std::make_shared<RemoveMarkerHandler>()));

    // Objetos grandes (sprites): se elige el sprite en la pestaña "Sprites" de la paleta.
    bar->addSeparator();
    placeSpriteAction = addToolButton(
            bar, group, QStringLiteral("Colocar sprite"),
            QStringLiteral(
                    "Coloca el sprite elegido en la paleta. El fantasma se pone rojo si no se "
                    "puede poner ahí"),
            false,
            [this]() -> std::shared_ptr<const ToolHandler> {
                if (selectedSpriteId.isEmpty()) {
                    return nullptr;  // todavía no se eligió ningún sprite
                }
                const SpriteDefinition* sprite = findSprite(selectedSpriteId.toStdString());
                if (sprite == nullptr) {
                    return nullptr;
                }
                // Una puerta o escalera suelta no sabe a dónde lleva: se le pregunta al usuario.
                // (Los edificios sí saben a dónde lleva su puerta.)
                std::optional<Destination> destination;
                const bool linksSomewhere = sprite->createsMarker == MarkerType::DOOR ||
                                            sprite->createsMarker == MarkerType::STAIRS;
                if (linksSomewhere && !sprite->leadsToBuilding) {
                    destination = askDestination(*sprite);
                    if (!destination.has_value()) {
                        return nullptr;  // el usuario canceló: no se coloca nada
                    }
                }
                return std::make_shared<PlaceSpriteHandler>(selectedSpriteId.toStdString(),
                                                            destination);
            },
            SpriteToolMode::PLACE);
    addToolButton(
            bar, group, QStringLiteral("Mover sprite"),
            QStringLiteral("Agarrá un objeto, arrastralo y soltalo en otro lugar"), false,
            // Mover no usa una herramienta armada de antemano: se arma al soltar (ver
            // onStrokeFinished).
            [this]() -> std::shared_ptr<const ToolHandler> { return nullptr; },
            SpriteToolMode::MOVE);
    addToolButton(bar, group, QStringLiteral("Borrar sprite"),
                  QStringLiteral("Saca el objeto entero (y, si es un edificio, sus marcadores)"),
                  false, always(std::make_shared<RemoveSpriteHandler>()));

    first->trigger();  // al arrancar, la herramienta elegida es "Pintar suelo"
}

QAction* MainWindow::addToolButton(QToolBar* bar, QActionGroup* group, const QString& name,
                                   const QString& help, bool dragPaints, ToolFactory factory,
                                   SpriteToolMode mode) {
    QAction* action = bar->addAction(name);
    action->setCheckable(true);  // un botón "hundido" mientras es la herramienta elegida
    action->setToolTip(help);
    group->addAction(action);
    connect(action, &QAction::triggered, this, [this, name, dragPaints, factory, mode]() {
        currentTool = factory;
        currentToolDrags = dragPaints;
        currentMode = mode;
        movingIndex.reset();  // si se había agarrado un objeto, se suelta
        hideAllGhosts();
        statusBar()->showMessage(QStringLiteral("Herramienta: %1").arg(name), 3000);
    });
    return action;
}

void MainWindow::askForFileAndOpen() {
    if (!confirmDiscardChanges()) {
        return;  // el usuario canceló: no se abre nada y se sigue con el mapa actual
    }
    const QString path =
            QFileDialog::getOpenFileName(this, QStringLiteral("Abrir mundo"), QString(),
                                         QStringLiteral("Mundos (*.toml);;Todos los archivos (*)"));
    if (!path.isEmpty()) {
        openMap(path);
    }
}

void MainWindow::openMap(const QString& path) {
    // Leer el archivo. Si está mal escrito, MapSerializer avisa con una excepción.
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
        return;  // el usuario canceló: se sigue con el mundo actual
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
    const size_t dungeonLevels = map.dungeon.size();

    // 1. El cerebro pasa a trabajar con este mapa (con historial vacío).
    editor.emplace(std::move(map));
    currentPath = path;

    // 2. Reemplazar las pestañas viejas por las del mundo nuevo.
    while (tabs->count() > 0) {
        QWidget* old = tabs->widget(0);
        tabs->removeTab(0);
        delete old;
    }
    zoneTabs.clear();

    // La primera pestaña es el mapa mundi. Las viejas se borraron arriba, junto con la vista vieja.
    worldView = new WorldMapView();  // el QTabWidget se queda con la vista y la borra al cerrar
    tabs->addTab(worldView, QStringLiteral("Mapa mundi"));
    connect(worldView, &WorldMapView::zoneActivated, this,
            [this](MapZone zone) { onZoneActivated(zone); });

    // Una pestaña por zona del catálogo (las exteriores primero) y una por nivel de la mazmorra.
    for (const ZoneInfo& info: zoneCatalog()) {
        addZoneTab(zoneTabTitle(info), ZoneId{info.type, 0});
    }
    for (size_t level = 1; level <= dungeonLevels; ++level) {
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
        return saveAs();  // todavía no tiene archivo: hay que elegir uno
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
        return false;  // el usuario canceló
    }
    if (QFileInfo(path).suffix().isEmpty()) {
        path += QStringLiteral(".toml");  // si no escribió extensión, se la agregamos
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
        return true;  // no hay nada que perder
    }
    const QMessageBox::StandardButton answer = QMessageBox::question(
            this, QStringLiteral("Cambios sin guardar"),
            QStringLiteral("El mundo tiene cambios sin guardar. ¿Querés guardarlos?"),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
    if (answer == QMessageBox::Save) {
        return save();  // si el guardado falla o se cancela, no se sigue
    }
    return answer == QMessageBox::Discard;
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (confirmDiscardChanges()) {
        event->accept();  // se cierra la ventana
    } else {
        event->ignore();  // el usuario canceló: la ventana sigue abierta
    }
}

void MainWindow::addZoneTab(const QString& title, const ZoneId& id) {
    ZoneView* view = new ZoneView();  // el QTabWidget se queda con la vista y la borra al cerrar
    tabs->addTab(view, title);
    zoneTabs.push_back(ZoneTab{id, view});
    view->setCollisionVisible(collisionVisible);
    redrawZone(id);

    // Cuando la vista avisa que el mouse cambió de celda, se muestra en la barra de abajo.
    // [this, title] son las cosas que el bloque de código necesita "recordar" para usar después.
    connect(view, &ZoneView::cellHovered, this, [this, title, id](int x, int y) {
        lastCellX = x;
        lastCellY = y;
        if (x < 0) {
            cellLabel->clear();
            updateGhost(id, -1, -1);
            return;
        }
        QString text = QStringLiteral("%1: celda (%2, %3)").arg(title).arg(x).arg(y);
        const QString problem = updateGhost(id, x, y);  // si hay fantasma, dice por qué no se puede
        if (!problem.isEmpty()) {
            text += QStringLiteral(" - %1").arg(problem);
        }
        cellLabel->setText(text);
    });
    // Cuando se aprieta el botón, se arrastra o se suelta, se le pide el cambio al cerebro.
    connect(view, &ZoneView::cellClicked, this,
            [this, id](int x, int y) { onCellClicked(id, x, y); });
    connect(view, &ZoneView::cellDragged, this,
            [this, id](int x, int y) { onCellDragged(id, x, y); });
    connect(view, &ZoneView::strokeFinished, this, [this]() { onStrokeFinished(); });
}

void MainWindow::onZoneActivated(MapZone zone) {
    for (const ZoneTab& tab: zoneTabs) {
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

void MainWindow::onCellClicked(const ZoneId& id, int x, int y) {
    if (!editor.has_value()) {
        return;
    }
    // Mover un sprite: se agarra el objeto que está bajo el mouse. Se suelta en onStrokeFinished.
    if (currentMode == SpriteToolMode::MOVE) {
        const Zone* zone = editor->map().findZone(id.zone, id.level);
        const std::optional<std::size_t> index =
                zone != nullptr ? spriteIndexAt(*zone, x, y) : std::nullopt;
        if (!index.has_value()) {
            return;  // no hay ningún objeto ahí
        }
        movingIndex = index;
        movingZone = id;
        const PlacedSprite& grabbed = zone->sprites[*index];
        lastCellX = grabbed.x;  // el fantasma arranca sobre el objeto, en su celda de abajo a la
                                // izquierda
        lastCellY = grabbed.y + grabbed.height - 1;
        updateGhost(id, lastCellX, lastCellY);
        return;
    }

    // Empieza una pasada: todo lo que se haga hasta soltar el botón se deshace junto.
    editor->beginStroke();
    applyTool(id, x, y);

    // Las herramientas que no se repiten al arrastrar terminan su pasada ya mismo. Es necesario
    // (y no solo prolijo): algunas abren un diálogo, y mientras el diálogo está abierto la vista
    // no recibe el aviso de que se soltó el botón.
    if (!currentToolDrags) {
        editor->endStroke();
        updateActions();
    }
}

void MainWindow::onCellDragged(const ZoneId& id, int x, int y) {
    if (movingIndex.has_value()) {
        updateGhost(id, x, y);  // el fantasma sigue al mouse (el mouse ya avisó la celda por hover)
        return;
    }
    if (!editor.has_value() || !currentToolDrags) {
        return;  // las herramientas como el balde o los marcadores actúan solo con el click
    }
    applyTool(id, x, y);
}

void MainWindow::onStrokeFinished() {
    if (!editor.has_value()) {
        return;
    }
    // Se soltó un objeto que se estaba moviendo: si la posición es válida, se mueve de verdad (un
    // solo paso para deshacer). Si no, queda donde estaba.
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

std::optional<Destination> MainWindow::askDestination(const SpriteDefinition& sprite) {
    // La lista de destinos posibles: el texto que ve el usuario y, en paralelo, la zona que
    // representa cada texto.
    QStringList names;
    std::vector<ZoneId> zones;
    for (const ZoneInfo& info: zoneCatalog()) {
        names.append(zoneTabTitle(info));
        zones.push_back(ZoneId{info.type, 0});
    }
    const size_t dungeonLevels = editor->map().dungeon.size();
    for (size_t level = 1; level <= dungeonLevels; ++level) {
        names.append(QStringLiteral("Mazmorra, nivel %1").arg(level));
        zones.push_back(ZoneId{MapZone::DUNGEON, static_cast<uint8_t>(level)});
    }

    const QString what = sprite.createsMarker == MarkerType::STAIRS ? QStringLiteral("escalera") :
                                                                      QStringLiteral("puerta");
    bool accepted = false;
    const QString chosen = QInputDialog::getItem(
            this, QStringLiteral("Destino de la %1").arg(what),
            QStringLiteral(
                    "¿A dónde lleva esta %1?\n(El jugador aparece al frente (abajo) de la %1 que "
                    "vuelve, en el destino.)")
                    .arg(what),
            names, lastDestinationChoice, false, &accepted);
    if (!accepted) {
        return std::nullopt;
    }
    lastDestinationChoice = static_cast<int>(names.indexOf(chosen));
    return zones[static_cast<size_t>(lastDestinationChoice)];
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

    // Qué sprite se va a mostrar: el elegido en la paleta (colocar) o el que se tiene agarrado
    // (mover). Al mover, el lugar donde estaba el objeto no cuenta como ocupado.
    const SpriteDefinition* sprite = nullptr;
    std::optional<std::size_t> ignore;
    if (currentMode == SpriteToolMode::PLACE && !selectedSpriteId.isEmpty()) {
        sprite = findSprite(selectedSpriteId.toStdString());
    } else if (currentMode == SpriteToolMode::MOVE && movingIndex.has_value() &&
               sameZone(movingZone, id) && *movingIndex < zone->sprites.size()) {
        sprite = findSprite(zone->sprites[*movingIndex].sprite);
        ignore = movingIndex;
    }
    if (sprite == nullptr || x < 0) {
        view->hideGhost();
        return QString();
    }

    // LAS REGLAS están todas en placementProblem (common/map/SpritePlacement.h).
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

void MainWindow::applyTool(const ZoneId& id, int x, int y) {
    // La herramienta elegida decide el cambio y el cerebro lo hace.
    // use() devuelve false si no había nada para cambiar (por ejemplo, la celda ya tenía ese tile).
    if (!currentTool) {
        return;
    }
    // Al colocar un sprite, primero se mira si la posición sirve: así no se pregunta el destino de
    // una puerta que de todos modos no se podría poner.
    if (currentMode == SpriteToolMode::PLACE && !selectedSpriteId.isEmpty()) {
        const Zone* zone = editor->map().findZone(id.zone, id.level);
        const SpriteDefinition* sprite = findSprite(selectedSpriteId.toStdString());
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
    const std::shared_ptr<const ToolHandler> tool = currentTool();  // se arma con el tile actual
    if (tool == nullptr) {
        return;  // la herramienta no se pudo armar (por ejemplo, se canceló el diálogo)
    }
    if (editor->use(*tool, id, x, y)) {
        redrawZone(id);
        // Un sprite se coloca de a uno: al colocarlo se corta la selección. Para poner otro hay que
        // elegirlo de nuevo en la paleta. (Si el click era inválido, use() devuelve false y la
        // selección se mantiene, para poder probar otro lugar.)
        if (currentMode == SpriteToolMode::PLACE) {
            clearSpriteSelection();
        }
    }
}

void MainWindow::clearSpriteSelection() {
    selectedSpriteId.clear();
    hideAllGhosts();
    for (SpritePalette* palette: spritePalettes) {
        palette->clearSelection();
    }
    if (paletteLabel != nullptr) {
        paletteLabel->setText(
                QStringLiteral("Sprite colocado. Elegí otro en la pestaña Sprites para "
                               "seguir colocando."));
    }
}

void MainWindow::undo() {
    if (!editor.has_value()) {
        return;
    }
    // undo() devuelve qué zona cambió, para redibujar solo esa.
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

    // El título muestra el nombre del archivo y un * si hay cambios sin guardar.
    QString title = QStringLiteral("Editor de mapas");
    if (editor.has_value()) {
        const QString file = currentPath.isEmpty() ? QStringLiteral("(sin guardar)") :
                                                     QFileInfo(currentPath).fileName();
        title = QStringLiteral("%1%2 - Editor de mapas")
                        .arg(file, editor->isModified() ? QStringLiteral(" *") : QString());
    }
    setWindowTitle(title);

    // Cada cambio, deshacer o rehacer pasa por acá: el mapa mundi se vuelve a dibujar con lo nuevo.
    if (editor.has_value() && worldView != nullptr) {
        worldView->showWorld(editor->map());
    }

    updateProblems();
}
