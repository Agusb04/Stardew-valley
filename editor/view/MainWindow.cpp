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
#include <QInputDialog>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QScrollArea>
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
#include "editor/controller/NewWorld.h"
#include "editor/controller/Tools.h"
#include "editor/view/TilePalette.h"
#include "editor/view/Tileset.h"
#include "editor/view/ZoneView.h"

namespace {

// Archivos de imagen de los dos tilesets, dentro de la carpeta assets.
const char* const GROUND_TILESET_FILE = "Farm/Environment/ground_01_16x16.png";
const char* const OBJECT_TILESET_FILE = "Farm/Environment/objects_01_16x16.png";

bool sameZone(const ZoneId& a, const ZoneId& b) { return a.zone == b.zone && a.level == b.level; }

// Busca la carpeta "assets". CMake la copia al lado del ejecutable; si no está ahí, se prueba en la
// carpeta desde donde se lanzó el programa. Devuelve vacío si no la encuentra.
QString findAssetsDir() {
    const QStringList candidates = {QCoreApplication::applicationDirPath() + "/assets",
                                    QDir::currentPath() + "/assets"};
    const auto found = std::find_if(candidates.begin(), candidates.end(),
                                    [](const QString& dir) { return QDir(dir).exists(); });
    return found != candidates.end() ? *found : QString();
}

// Arma un marcador "modelo" del tipo dado (sin posición ni destino: la herramienta le pone la
// posición de la celda clickeada).
Marker makeMarker(MarkerType type, std::optional<NpcType> npc = std::nullopt) {
    Marker marker{};
    marker.type = type;
    marker.npc = npc;
    return marker;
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
    groundTileset = std::make_unique<Tileset>(assets + "/" + GROUND_TILESET_FILE);
    objectTileset = std::make_unique<Tileset>(assets + "/" + OBJECT_TILESET_FILE);
    if (groundTileset->isLoaded()) {
        selectedGroundTile = groundTileset->firstUsedTile();
    }
    if (objectTileset->isLoaded()) {
        selectedObjectTile = objectTileset->firstUsedTile();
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
    if (!groundTileset->isLoaded() || !objectTileset->isLoaded()) {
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
    // Un panel acoplado a la derecha, con dos pestañas: una para el suelo y otra para los objetos.
    QDockWidget* dock = new QDockWidget(QStringLiteral("Paleta de tiles"), this);
    dock->setFeatures(QDockWidget::NoDockWidgetFeatures);  // fijo: no se cierra ni se despega
    QWidget* content = new QWidget(dock);
    QVBoxLayout* layout = new QVBoxLayout(content);
    QTabWidget* paletteTabs = new QTabWidget(content);
    QLabel* chosenLabel = new QLabel(content);
    layout->addWidget(paletteTabs);
    layout->addWidget(chosenLabel);

    // Agrega una pestaña con la paleta de un tileset. `selected` es el número que se actualiza al
    // elegir un tile.
    auto addPalette = [this, paletteTabs, chosenLabel](const QString& title, const Tileset* tileset,
                                                       int* selected) {
        if (!tileset->isLoaded()) {
            paletteTabs->addTab(new QLabel(QStringLiteral("No se encontró la imagen")), title);
            return;
        }
        TilePalette* palette = new TilePalette(tileset);
        palette->setSelectedTile(*selected);
        QScrollArea* scroll = new QScrollArea();
        scroll->setWidget(palette);
        paletteTabs->addTab(scroll, title);
        connect(palette, &TilePalette::tileSelected, this,
                [selected, chosenLabel, title](int index) {
                    *selected = index;
                    chosenLabel->setText(QStringLiteral("%1: tile %2").arg(title).arg(index));
                });
    };
    addPalette(QStringLiteral("Suelo"), groundTileset.get(), &selectedGroundTile);
    addPalette(QStringLiteral("Objetos"), objectTileset.get(), &selectedObjectTile);
    chosenLabel->setText(QStringLiteral("Elegí un tile y pintá con la herramienta"));

    dock->setWidget(content);
    dock->setMinimumWidth(560);  // la paleta es la imagen agrandada al doble: 512 píxeles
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
    addToolButton(bar, group, QStringLiteral("Pintar objeto"),
                  QStringLiteral("Pone en la celda el objeto elegido, encima del suelo"), true,
                  [this]() -> std::shared_ptr<const ToolHandler> {
                      return std::make_shared<PaintHandler>(
                              LayerId::OBJECTS, static_cast<uint16_t>(selectedObjectTile));
                  });
    addToolButton(bar, group, QStringLiteral("Borrar objeto"),
                  QStringLiteral("Saca el objeto de la celda (deja el suelo)"), true,
                  always(std::make_shared<PaintHandler>(LayerId::OBJECTS, 0)));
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

    // Marcadores.
    bar->addSeparator();
    // Las puertas y escaleras preguntan a dónde llevan cada vez que se usan.
    addToolButton(bar, group, QStringLiteral("Puerta"),
                  QStringLiteral("Pone una puerta y pregunta a dónde lleva"), false,
                  [this]() { return makeLinkTool(MarkerType::DOOR); });
    addToolButton(bar, group, QStringLiteral("Escalera"),
                  QStringLiteral("Pone una escalera y pregunta a dónde lleva"), false,
                  [this]() { return makeLinkTool(MarkerType::STAIRS); });
    addToolButton(bar, group, QStringLiteral("Cabaña"),
                  QStringLiteral("Marca dónde está la cabaña (en la granja)"), false,
                  always(std::make_shared<MarkerHandler>(makeMarker(MarkerType::CABIN))));
    addToolButton(bar, group, QStringLiteral("Cama"),
                  QStringLiteral("Pone una cama (en la cabaña). Hace falta una por jugador"), false,
                  always(std::make_shared<MarkerHandler>(makeMarker(MarkerType::BED))));
    addToolButton(
            bar, group, QStringLiteral("Marnie"), QStringLiteral("Pone a Marnie (mercado)"), false,
            always(std::make_shared<MarkerHandler>(makeMarker(MarkerType::NPC, NpcType::MARNIE))));
    addToolButton(
            bar, group, QStringLiteral("Clint"), QStringLiteral("Pone a Clint (mercado)"), false,
            always(std::make_shared<MarkerHandler>(makeMarker(MarkerType::NPC, NpcType::CLINT))));
    addToolButton(
            bar, group, QStringLiteral("Pierre"), QStringLiteral("Pone a Pierre (mercado)"), false,
            always(std::make_shared<MarkerHandler>(makeMarker(MarkerType::NPC, NpcType::PIERRE))));
    addToolButton(
            bar, group, QStringLiteral("Robin"), QStringLiteral("Pone a Robin (mercado)"), false,
            always(std::make_shared<MarkerHandler>(makeMarker(MarkerType::NPC, NpcType::ROBIN))));
    addToolButton(bar, group, QStringLiteral("Sacar marcador"),
                  QStringLiteral("Saca el marcador de la celda"), false,
                  always(std::make_shared<RemoveMarkerHandler>()));

    first->trigger();  // al arrancar, la herramienta elegida es "Pintar suelo"
}

QAction* MainWindow::addToolButton(QToolBar* bar, QActionGroup* group, const QString& name,
                                   const QString& help, bool dragPaints, ToolFactory factory) {
    QAction* action = bar->addAction(name);
    action->setCheckable(true);  // un botón "hundido" mientras es la herramienta elegida
    action->setToolTip(help);
    group->addAction(action);
    connect(action, &QAction::triggered, this, [this, name, dragPaints, factory]() {
        currentTool = factory;
        currentToolDrags = dragPaints;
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
    addZoneTab(QStringLiteral("Granja"), ZoneId{MapZone::FARM, 0});
    addZoneTab(QStringLiteral("Cabaña"), ZoneId{MapZone::CABIN, 0});
    addZoneTab(QStringLiteral("Mercado"), ZoneId{MapZone::TOWN_MARKET, 0});
    addZoneTab(QStringLiteral("Centro comunitario"), ZoneId{MapZone::COMMUNITY_CENTER, 0});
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
    connect(view, &ZoneView::cellHovered, this, [this, title](int x, int y) {
        if (x < 0) {
            cellLabel->clear();
        } else {
            cellLabel->setText(QStringLiteral("%1: celda (%2, %3)").arg(title).arg(x).arg(y));
        }
    });
    // Cuando se aprieta el botón, se arrastra o se suelta, se le pide el cambio al cerebro.
    connect(view, &ZoneView::cellClicked, this,
            [this, id](int x, int y) { onCellClicked(id, x, y); });
    connect(view, &ZoneView::cellDragged, this,
            [this, id](int x, int y) { onCellDragged(id, x, y); });
    connect(view, &ZoneView::strokeFinished, this, [this]() { onStrokeFinished(); });
}

void MainWindow::redrawZone(const ZoneId& id) {
    const Zone* zone = editor->map().findZone(id.zone, id.level);
    for (const ZoneTab& tab: zoneTabs) {
        if (zone != nullptr && sameZone(tab.id, id)) {
            tab.view->showZone(*zone, groundTileset.get(), objectTileset.get());
        }
    }
}

void MainWindow::onCellClicked(const ZoneId& id, int x, int y) {
    if (!editor.has_value()) {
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
    if (!editor.has_value() || !currentToolDrags) {
        return;  // las herramientas como el balde o los marcadores actúan solo con el click
    }
    applyTool(id, x, y);
}

void MainWindow::onStrokeFinished() {
    if (!editor.has_value()) {
        return;
    }
    editor->endStroke();
    updateActions();
}

std::shared_ptr<const ToolHandler> MainWindow::makeLinkTool(MarkerType type) {
    // La lista de destinos posibles: el texto que ve el usuario y, en paralelo, la zona que
    // representa cada texto.
    QStringList names = {QStringLiteral("La granja"), QStringLiteral("La cabaña"),
                         QStringLiteral("El mercado"), QStringLiteral("El centro comunitario")};
    std::vector<ZoneId> zones = {ZoneId{MapZone::FARM, 0}, ZoneId{MapZone::CABIN, 0},
                                 ZoneId{MapZone::TOWN_MARKET, 0},
                                 ZoneId{MapZone::COMMUNITY_CENTER, 0}};
    const size_t dungeonLevels = editor->map().dungeon.size();
    for (size_t level = 1; level <= dungeonLevels; ++level) {
        names.append(QStringLiteral("Mazmorra, nivel %1").arg(level));
        zones.push_back(ZoneId{MapZone::DUNGEON, static_cast<uint8_t>(level)});
    }

    const QString what =
            type == MarkerType::DOOR ? QStringLiteral("puerta") : QStringLiteral("escalera");
    bool accepted = false;
    const QString chosen = QInputDialog::getItem(
            this, QStringLiteral("Destino de la %1").arg(what),
            QStringLiteral(
                    "¿A dónde lleva esta %1?\n(El jugador aparece al frente (abajo) de la %1 que "
                    "vuelve, en el destino.)")
                    .arg(what),
            names, lastDestinationChoice, false, &accepted);
    if (!accepted) {
        return nullptr;  // el usuario canceló: no se pone nada
    }
    lastDestinationChoice = static_cast<int>(names.indexOf(chosen));

    Marker marker = makeMarker(type);
    marker.destination = zones[static_cast<size_t>(lastDestinationChoice)];
    return std::make_shared<MarkerHandler>(marker);
}

void MainWindow::applyTool(const ZoneId& id, int x, int y) {
    // La herramienta elegida decide el cambio y el cerebro lo hace.
    // use() devuelve false si no había nada para cambiar (por ejemplo, la celda ya tenía ese tile).
    if (!currentTool) {
        return;
    }
    const std::shared_ptr<const ToolHandler> tool = currentTool();  // se arma con el tile actual
    if (tool == nullptr) {
        return;  // la herramienta no se pudo armar (por ejemplo, se canceló el diálogo)
    }
    if (editor->use(*tool, id, x, y)) {
        redrawZone(id);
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

    updateProblems();
}
