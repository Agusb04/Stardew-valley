#pragma once

#include <QMainWindow>
#include <QString>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "editor/controller/MapEditor.h"

class QAction;
class QActionGroup;
class QCloseEvent;
class QDockWidget;
class QListWidget;
class QLabel;
class SpritePalette;
struct SpriteDefinition;
class QTabWidget;
class QToolBar;
class TilePalette;
class WorldMapView;
class SpriteImages;
class TileAtlas;
class Tileset;
class ZoneView;

// Una "receta" para armar una herramienta en el momento del click. Hace falta (y no basta con una
// herramienta ya armada) porque las herramientas de pintar dependen del tile que esté elegido en la
// paleta, y ese puede cambiar entre un click y el siguiente.
using ToolFactory = std::function<std::shared_ptr<const ToolHandler>()>;

// Las herramientas de sprites que muestran un "fantasma" del objeto siguiendo al mouse.
enum class SpriteToolMode {
    NONE,   // cualquier otra herramienta
    PLACE,  // colocar el sprite elegido en la paleta
    MOVE    // mover un objeto ya colocado: se lo agarra, se lo arrastra y se lo suelta
};

// La ventana principal del editor.
//
// Con "Archivo > Abrir" se elige un archivo de mundo y la ventana muestra una pestaña por cada zona
// (granja, cabaña, mercado, centro comunitario y los 10 pisos de la mazmorra).
//
// Esta ventana NO modifica el mapa por su cuenta. Cuando el usuario hace click en una celda, le
// pide el cambio al "cerebro" (MapEditor, en editor/controller/) y después vuelve a dibujar la zona
// que cambió. La herramienta que se usa en cada click es la que está elegida en la barra de
// herramientas de arriba, y los dibujos con los que se pinta se eligen en la paleta de la derecha.
class MainWindow: public QMainWindow {
public:
    MainWindow();
    ~MainWindow() override;  // definido en el .cpp: hace falta ahí porque Tileset está incompleto

    // Lo llama Qt cuando se intenta cerrar la ventana: si hay cambios sin guardar, pregunta antes.
    void closeEvent(QCloseEvent* event) override;

    // Lee el archivo y muestra sus zonas. Si el archivo está mal, muestra un cartel con el motivo
    // y deja lo que estaba.
    void openMap(const QString& path);

private:
    // Una pestaña: qué zona muestra y el panel que la dibuja.
    struct ZoneTab {
        ZoneId id;
        ZoneView* view;
    };

    // Arma la barra de herramientas de arriba, con un botón por herramienta.
    void createToolBar();

    // Arma el panel de abajo que lista los problemas del mundo (lo que le falta para ser válido).
    void createProblemsPanel();

    // Vuelve a revisar el mundo con el validador y actualiza la lista del panel de abajo.
    void updateProblems();

    // Arma el panel de la derecha para elegir con qué dibujo pintar (suelo y objetos).
    void createPalette();

    // Agrega un botón a la barra. Al elegirlo, esa herramienta pasa a ser la que se usa al hacer
    // click. Los botones de un mismo grupo funcionan como "radio": solo uno puede estar elegido.
    // Devuelve el botón, para poder dejarlo elegido desde el principio.
    // `dragPaints` indica si la herramienta se repite al arrastrar el mouse con el botón apretado
    // (pintar, borrar, bloquear: sí; balde y marcadores: no, serían un desastre).
    // `mode` dice si es una herramienta de sprites (colocar o mover), que muestran un fantasma.
    QAction* addToolButton(QToolBar* bar, QActionGroup* group, const QString& name,
                           const QString& help, bool dragPaints, ToolFactory factory,
                           SpriteToolMode mode = SpriteToolMode::NONE);

    // Abre una ventanita para elegir el archivo, y lo carga con openMap().
    void askForFileAndOpen();

    // Crea un mundo nuevo: pide el nombre y arranca con la estructura mínima (ver NewWorld.h).
    void createWorld();

    // Pasa a editar este mapa: arma las pestañas con sus zonas y reinicia el historial. `path` es
    // el archivo del que vino, o vacío si es un mundo nuevo que todavía no se guardó.
    void showMap(WorldMap map, const QString& path);

    // Guarda el mapa en el archivo del que vino. Si todavía no tiene archivo, pregunta cuál usar.
    // Devuelve false si no se guardó (el usuario canceló o hubo un error).
    bool save();

    // Pregunta en qué archivo guardar y guarda ahí. Devuelve false si no se guardó.
    bool saveAs();

    // Escribe el mapa en el archivo indicado. Si falla, muestra un cartel con el motivo.
    bool saveTo(const QString& path);

    // Si hay cambios sin guardar, pregunta si guardarlos, descartarlos o cancelar. Devuelve true si
    // se puede seguir (se guardó o se eligió descartar) y false si el usuario canceló.
    bool confirmDiscardChanges();

    // Agrega una pestaña con la zona dibujada y se conecta a los avisos de su vista.
    void addZoneTab(const QString& title, const ZoneId& id);

    // Vuelve a dibujar la zona indicada con los datos actuales del mapa.
    void redrawZone(const ZoneId& id);

    // Doble click en una zona del mapa mundi: abre la pestaña de esa zona.
    void onZoneActivated(MapZone zone);

    // El usuario apretó el botón del mouse en la celda (x, y) de la zona: empieza una pasada.
    void onCellClicked(const ZoneId& id, int x, int y);

    // El usuario arrastró el mouse (con el botón apretado) hasta otra celda de la misma pasada.
    void onCellDragged(const ZoneId& id, int x, int y);

    // El usuario soltó el botón: termina la pasada, que queda como un solo paso para deshacer.
    void onStrokeFinished();

    // Le pregunta al usuario a dónde lleva una puerta o escalera suelta, con una lista de zonas (y
    // de niveles de la mazmorra). Devuelve nada si el usuario cancela.
    std::optional<Destination> askDestination(const SpriteDefinition& sprite);

    // Muestra (o saca) el fantasma del sprite en la vista de la zona, según la herramienta elegida,
    // con su esquina de abajo a la izquierda en la celda (x, y). Devuelve el motivo si la posición
    // no es válida (y el fantasma se pinta en rojo), o un texto vacío si es válida o no hay
    // fantasma. Con x negativo, saca el fantasma.
    QString updateGhost(const ZoneId& id, int x, int y);

    // Corta la selección de sprite: ya no hay ninguno elegido, se saca el fantasma y se desmarca la
    // lista de la paleta. Se llama después de colocar un sprite, para no seguir colocando de más.
    void clearSpriteSelection();

    // Saca el fantasma de todas las zonas.
    void hideAllGhosts();

    // Usa la herramienta elegida en esa celda y vuelve a dibujar la zona si algo cambió.
    void applyTool(const ZoneId& id, int x, int y);

    // Deshacer / rehacer el último cambio, y redibujar la zona que cambió.
    void undo();
    void redo();

    // Pone al día todo lo que depende del estado del mapa: los botones Deshacer, Rehacer y Guardar
    // (activados o no) y el título de la ventana (con un * si hay cambios sin guardar).
    void updateActions();

    QTabWidget* tabs;   // las pestañas, una por zona
    QLabel* cellLabel;  // en la barra de abajo: en qué celda está el mouse
    QAction* undoAction;
    QAction* redoAction;
    QAction* saveAction;
    QAction* saveAsAction;

    // El panel de abajo con la lista de problemas del mundo.
    QDockWidget* problemsDock;
    QListWidget* problemsList;

    // Cuántos jugadores como máximo tiene una partida (game.max_players): el validador pide una
    // cama por cada uno. Se lee de config/game.toml si se encuentra, y si no vale 4.
    std::size_t maxPlayers = 4;

    // Resultado de la última revisión: true si el validador no encontró ningún problema.
    bool worldIsValid = false;

    // El archivo del que se abrió el mapa o en el que se guardó por última vez. Vacío si todavía
    // no tiene archivo.
    QString currentPath;

    // Las imágenes de los dibujos. Si no se encuentran los archivos, quedan sin cargar y el editor
    // dibuja colores de reemplazo.
    std::unique_ptr<TileAtlas> groundAtlas;  // todas las hojas de suelo, con numeración seguida
    std::unique_ptr<Tileset> objectTileset;
    std::unique_ptr<SpriteImages> spriteImages;  // los dibujos de los sprites

    // El número de tile de suelo elegido en la paleta (0 = vacío). Es global: sirve para cualquiera
    // de las hojas de suelo (ver TileSheets.h).
    int selectedGroundTile = 1;

    // Receta de la herramienta elegida en la barra, y si se repite al arrastrar.
    ToolFactory currentTool;
    bool currentToolDrags = false;
    SpriteToolMode currentMode = SpriteToolMode::NONE;

    // El sprite elegido en la paleta (su id), o vacío si todavía no se eligió ninguno.
    QString selectedSpriteId;
    QAction* placeSpriteAction = nullptr;        // el botón "Colocar sprite"
    std::vector<SpritePalette*> spritePalettes;  // las pestañas de sprites, una por categoría
    QLabel* paletteLabel = nullptr;              // el texto de abajo de la paleta (qué hay elegido)

    // Para la herramienta de mover: el objeto agarrado (posición en la lista de sprites de la zona
    // `movingZone`) y la última celda sobre la que pasó el mouse (-1 si salió de la zona).
    std::optional<std::size_t> movingIndex;
    ZoneId movingZone{MapZone::FARM, 0};
    int lastCellX = -1;
    int lastCellY = -1;

    // Posición (en la lista de destinos) de lo último que se eligió para una puerta o escalera:
    // sirve para ofrecer esa misma opción la próxima vez, ya que suelen ponerse varias seguidas.
    int lastDestinationChoice = 0;

    // Si se muestra el velo rojo de colisión (menú Ver).
    bool collisionVisible = true;

    // El cerebro con el mapa que se está editando. "optional" porque al arrancar todavía no hay
    // ningún mapa abierto (la caja está vacía hasta que se abre uno).
    std::optional<MapEditor> editor;
    std::vector<ZoneTab> zoneTabs;
    WorldMapView* worldView = nullptr;  // la primera pestaña: el mapa mundi (no está en zoneTabs)
};
