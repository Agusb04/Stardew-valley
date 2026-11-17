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
class QTabWidget;
class QToolBar;
class TilePalette;
class Tileset;
class ZoneView;

// Una "receta" para armar una herramienta en el momento del click. Hace falta (y no basta con una
// herramienta ya armada) porque las herramientas de pintar dependen del tile que esté elegido en la
// paleta, y ese puede cambiar entre un click y el siguiente.
using ToolFactory = std::function<std::shared_ptr<const ToolHandler>()>;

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
    QAction* addToolButton(QToolBar* bar, QActionGroup* group, const QString& name,
                           const QString& help, bool dragPaints, ToolFactory factory);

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

    // El usuario apretó el botón del mouse en la celda (x, y) de la zona: empieza una pasada.
    void onCellClicked(const ZoneId& id, int x, int y);

    // El usuario arrastró el mouse (con el botón apretado) hasta otra celda de la misma pasada.
    void onCellDragged(const ZoneId& id, int x, int y);

    // El usuario soltó el botón: termina la pasada, que queda como un solo paso para deshacer.
    void onStrokeFinished();

    // Arma la herramienta de puerta o escalera. Le pregunta al usuario a dónde lleva con una lista
    // de zonas (y de niveles de la mazmorra). Devuelve nullptr si el usuario cancela.
    std::shared_ptr<const ToolHandler> makeLinkTool(MarkerType type);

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
    std::unique_ptr<Tileset> groundTileset;
    std::unique_ptr<Tileset> objectTileset;

    // Los números de tile elegidos en la paleta (0 = vacío).
    int selectedGroundTile = 1;
    int selectedObjectTile = 1;

    // Receta de la herramienta elegida en la barra, y si se repite al arrastrar.
    ToolFactory currentTool;
    bool currentToolDrags = false;

    // Posición (en la lista de destinos) de lo último que se eligió para una puerta o escalera:
    // sirve para ofrecer esa misma opción la próxima vez, ya que suelen ponerse varias seguidas.
    int lastDestinationChoice = 0;

    // Si se muestra el velo rojo de colisión (menú Ver).
    bool collisionVisible = true;

    // El cerebro con el mapa que se está editando. "optional" porque al arrancar todavía no hay
    // ningún mapa abierto (la caja está vacía hasta que se abre uno).
    std::optional<MapEditor> editor;
    std::vector<ZoneTab> zoneTabs;
};
