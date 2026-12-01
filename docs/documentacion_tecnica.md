# Documentación técnica

Este documento explica **cómo está armado el proyecto** para que otra persona pueda entenderlo y
seguir desarrollándolo: la arquitectura, los hilos, las clases más importantes, el protocolo de
comunicación y el formato de los archivos.

Los diagramas están escritos en [Mermaid](https://mermaid.js.org/), un lenguaje basado en texto que
**GitHub dibuja directamente** dentro del `.md` (no hace falta generar imágenes). Son equivalentes a
los de PlantUML y se editan igual de rápido.

## Índice

1. [Visión general](#1-visión-general)
2. [Estructura del repositorio](#2-estructura-del-repositorio)
3. [Servidor](#3-servidor)
4. [Cliente](#4-cliente)
5. [Editor y formato de los mapas](#5-editor-y-formato-de-los-mapas)
6. [Protocolo de comunicación](#6-protocolo-de-comunicación)
7. [Formato de los archivos](#7-formato-de-los-archivos)
8. [Concurrencia: resumen](#8-concurrencia-resumen)
9. [Calidad de código y pruebas](#9-calidad-de-código-y-pruebas)
10. [Cómo extender el proyecto](#10-cómo-extender-el-proyecto)

---

## 1. Visión general

El proyecto son **tres ejecutables** que comparten una biblioteca común (`taller_common`):

```mermaid
flowchart LR
    subgraph common["taller_common (biblioteca estática)"]
        proto["protocolo<br/>(Protocol, Socket)"]
        dto["DTOs y constantes<br/>(Snapshot, enums)"]
        map["modelo de mundo<br/>(common/map)"]
        cfg["configuración<br/>(game.toml)"]
    end
    Server["taller_server<br/>(sin interfaz)"]
    Client["taller_client<br/>(Qt + SDL2)"]
    Editor["taller_editor<br/>(Qt)"]

    Client -- "TCP: comandos →<br/>← snapshots" --> Server
    Server --- common
    Client --- common
    Editor --- common
    Editor -- "escribe .toml" --> Mundo[("maps/*.toml")]
    Server -- "lee y valida" --> Mundo
    Client -- "lee (para dibujar)" --> Mundo
    Server -- "escribe" --> Saves[("saves/*.toml")]
```

Ideas de diseño que atraviesan todo el proyecto:

1. **El servidor es la autoridad.** El cliente solo manda *intenciones* ("moverme hacia arriba",
   "usar la pala") y dibuja lo que el servidor le devuelve. Toda regla (colisión, daño, precios,
   victoria) se resuelve en el servidor.
2. **Cliente "tonto" con estado reconstruido.** El servidor manda **snapshots** del estado visible
   (jugadores, entidades, ítems, cofres, centro comunitario); el cliente los guarda en `ClientState`
   y los dibuja.
3. **Un solo modelo de mundo** (`WorldMap`, en `common/map/`) compartido por editor, servidor y cliente.
   El mundo es un archivo, no código.
4. **Patrón Command** en ambos sentidos: el cliente envía operaciones que el servidor convierte en
   objetos `GameCommand`; el servidor encola mensajes salientes como objetos `OutGoingMessage`.
5. **Comunicación entre hilos solo con colas** (`Queue<T>`) y mutex con `lock_guard`; los recursos
   se liberan con RAII.

---

## 2. Estructura del repositorio

```
.
├── CMakeLists.txt        compilación (ver el manual del usuario)
├── Makefile              atajos: compile-debug, run-tests, clean, install-hooks
├── config/game.toml      toda la configuración del juego
├── assets/               imágenes y sonidos (se copian a build/assets)
├── scripts/              build.sh (compila y corre tests), run-server.sh, install.sh
├── common/               código compartido
│   ├── networking/       Socket, Resolver (provistos por la cátedra)
│   ├── thread.h, queue.h Thread y Queue<T> (provistos por la cátedra)
│   ├── protocolo/        Protocol (primitivas de bytes) y ServerOperation
│   ├── GameOperation.h   operaciones que manda el cliente
│   ├── snapshots/        DTOs que viajan del servidor al cliente
│   ├── messages/         DTOs de chat y regalos
│   ├── notifications/    avisos (cultivo sin regar, etc.)
│   ├── constants/        enums y constantes compartidas
│   ├── config/           lectura y validación de game.toml
│   └── map/              modelo, serializador y validador de mundos (+ mundo_ejemplo.toml,
│                         que CMake copia a build/maps/)
├── server/
│   ├── main.cpp          arranque y apagado ordenado con `q`
│   ├── network/          AcceptorThread, ClientConnection, Receiver, Sender
│   ├── protocol/         ServerProtocol (escribe snapshots y respuestas)
│   ├── lobby/            Lobby y comandos del lobby
│   ├── gameLoop.*        GameLoop: el hilo de cada partida
│   ├── commands/         un GameCommand por operación del cliente
│   ├── model/            las reglas del juego (GameWorld y sus servicios)
│   ├── contracts/persistence/  SaveData (estructura de un guardado)
│   └── infrastructure/persistence/  SaveCodec, SaveStore (TOML en disco)
├── client/
│   ├── network/          NetworkClient (2 hilos), ClientProtocol, ServerConnection
│   ├── game/             ClientState, reglas de interacción
│   ├── audio/            AudioManager y catálogo de recursos de audio
│   ├── render/           dibujo con SDL2 (mapa, entidades, jugadores) y personaje por capas
│   ├── settings/         preferencias del cliente (audio)
│   └── ui/               pantallas Qt, controladores y widgets
├── editor/
│   ├── controller/       lógica del editor (sin Qt)
│   └── view/             ventana y vistas Qt
└── tests/                pruebas con GoogleTest
```

---

## 3. Servidor

### 3.1. Hilos

Por cada partida y por cada cliente conectado hay hilos propios. Todos heredan de `Thread`
(`common/thread.h`).

| Hilo | Clase | Cuántos | Qué hace |
|---|---|---|---|
| Principal | `main` | 1 | Arranca todo, espera `q` por stdin y después apaga y guarda. |
| Aceptador | `AcceptorThread` | 1 | `accept()` de conexiones nuevas y limpieza de las que murieron. |
| Receptor | `Receiver` | 1 por cliente | Lee operaciones del socket; ejecuta comandos del lobby o encola comandos de juego. |
| Emisor | `Sender` | 1 por cliente | Saca mensajes de su cola saliente y los escribe en el socket. |
| Partida | `GameLoop` | 1 por partida | Corre el *tick*: procesa comandos, actualiza el mundo y manda snapshots. |

```mermaid
flowchart LR
    Net((red)) --> Acc["AcceptorThread"]
    Acc -- "crea" --> CC["ClientConnection"]
    subgraph CC["ClientConnection (por cliente)"]
        Rx["Receiver<br/>(hilo)"]
        Tx["Sender<br/>(hilo)"]
        OQ[["OutgoingQueue"]]
        Tx -- "pop()" --- OQ
    end
    Rx -- "comandos del lobby" --> Lobby
    Rx -- "push(GameCommand)" --> CQ
    subgraph GL["GameLoop (hilo, uno por partida)"]
        CQ[["commandQueue"]]
        World["GameWorld"]
        CQ --> World
    end
    World -- "try_push(Snapshot, …)" --> OQ
    Lobby -- "crea / busca" --> GL
```

### 3.2. Clases principales

```mermaid
classDiagram
    class AcceptorThread {
        +run()
        +stop()
        -reap_dead_connections()
    }
    class ClientConnection {
        -ServerProtocol protocol
        -shared_ptr~OutgoingQueue~ outgoingQueue
        +start()
        +stop()
    }
    class Receiver {
        +run()
    }
    class Sender {
        +run()
    }
    class Lobby {
        -map games
        -map gamesByInviteCode
        -WorldMapCatalog mapCatalog
        +createGame(...) CreateGameResult
        +joinGame(...) JoinGameResult
        +quitGame(clientId)
        +saveAll()
    }
    class GameLoop {
        -Queue~GameCommand~ commandQueue
        -GameWorld gameWorld
        -map senders
        -mutex loopMtx
        +run()
        +pushCommand(cmd) bool
        +joinPlayer(...)
        +addSender(id, queue)
    }
    class GameWorld {
        +updateTick(dt)
        +makeSnapshot(viewerId)
        +addPlayer(...)
        +applyMove(...)
    }
    class GameCommand {
        <<interface>>
        +execute(GameWorld)*
    }
    class OutGoingMessage {
        <<interface>>
        +send(ServerProtocol)*
    }
    AcceptorThread "1" o-- "*" ClientConnection
    ClientConnection *-- Receiver
    ClientConnection *-- Sender
    Receiver ..> Lobby : comandos de lobby
    Receiver ..> GameLoop : pushCommand
    Lobby "1" o-- "*" GameLoop
    GameLoop *-- GameWorld
    GameLoop o-- GameCommand : cola
    GameLoop ..> OutGoingMessage : encola
    Sender ..> OutGoingMessage : send()
```

- **`Lobby`** (`server/lobby/Lobby.h`): crea y busca partidas por código de invitación; asigna a cada
  jugador a su `GameLoop`; carga partidas guardadas desde disco; tiene un mutex propio (`lobbyMtx`).
  Resuelve los mundos con **`WorldMapCatalog`** (lee, valida y **cachea** cada `WorldMap` como
  `shared_ptr<const>`, así varias partidas comparten el mismo objeto de solo lectura).
- **`GameLoop`** (`server/gameLoop.h`): el hilo de una partida. Todo acceso al `GameWorld` desde otros
  hilos pasa por `loopMtx` (`withGameWorld`). Las operaciones sobre jugadores usan `withPlayer` en
  `GameWorld`. Genera los *session tokens* de reconexión (16 bytes aleatorios en hexadecimal).
- **`GameWorld`** (`server/model/gameWorld.h`): **fachada** del modelo del juego. No tiene reglas
  propias: reparte el trabajo en servicios.

#### El modelo: `GameWorld` y sus servicios

```mermaid
classDiagram
    class GameWorld
    class PlayerService
    class PlayerActionService
    class WorldProgressionService
    class WorldObjectService
    class PlacedObjectService
    class GroundItemService
    class CommunityCenterService
    class NpcInteractionService
    class AnimalTradeService
    class SocialService
    class ChatService
    class CheatService
    class WorldPersistenceService
    class GameMap
    class Farm
    class Dungeon
    class WorldClock
    class NotificationBus
    GameWorld *-- PlayerService
    GameWorld *-- PlayerActionService
    GameWorld *-- WorldProgressionService
    GameWorld *-- WorldObjectService
    GameWorld *-- PlacedObjectService
    GameWorld *-- GroundItemService
    GameWorld *-- CommunityCenterService
    GameWorld *-- NpcInteractionService
    GameWorld *-- AnimalTradeService
    GameWorld *-- SocialService
    GameWorld *-- ChatService
    GameWorld *-- CheatService
    GameWorld *-- GameMap
    GameWorld *-- Farm
    GameWorld *-- Dungeon
    GameWorld *-- WorldClock
    GameWorld *-- NotificationBus
    GameWorld ..> WorldPersistenceService : guardar / restaurar
    PlayerService --> GameMap : colisión y puertas
    PlayerActionService --> Farm
    PlayerActionService --> Dungeon
    WorldProgressionService --> Dungeon : enemigos y trampas
    WorldProgressionService --> GameMap
```

| Servicio | Responsabilidad |
|---|---|
| `PlayerService` | Altas y bajas de jugadores, movimiento con colisión, camas, reconexión. |
| `PlayerActionService` | Herramientas (pala, regadera, pico), plantar, cosechar, atacar. |
| `WorldProgressionService` | Cambio de zona, combate y movimiento de enemigos, trampas, proyectiles. |
| `WorldObjectService` / `PlacedObjectService` | Cofres y decoraciones colocados por los jugadores; colisión de objetos. |
| `GroundItemService` | Ítems tirados en el suelo. |
| `CommunityCenterService` | Bundles del Centro Comunitario y condición de victoria. |
| `NpcInteractionService`, `AnimalTradeService` | Comercio con Pierre, Clint, Marnie y Robin. |
| `SocialService`, `ChatService` | Chat (general y privado) y regalos. |
| `CheatService` | Los "trucos" del panel F1. |
| `WorldPersistenceService` | Captura y restaura el estado completo (ver 7.3). |

`Farm` (cultivos, tierra arada, animales), `Dungeon`/`DungeonLevel` (10 niveles con rocas, enemigos,
cofres y trampas), `WorldClock` (reloj del día) y `NotificationBus` (avisos pendientes) son las
entidades que esos servicios manipulan.

### 3.3. El tick del `GameLoop`

`GameLoop::run()` repite, mientras no se pida parar:

```mermaid
sequenceDiagram
    participant Rx as Receiver (hilo del cliente)
    participant Q as commandQueue
    participant GL as GameLoop::run (hilo de la partida)
    participant W as GameWorld
    participant OQ as OutgoingQueue (por cliente)
    participant Tx as Sender (hilo del cliente)

    Rx->>Q: pushCommand(MoveCommand)
    loop cada tick (5 ms)
        GL->>Q: processPendingCommands() (hasta 256)
        GL->>W: command.execute(world)
        GL->>W: updateTick(dt) — reloj, cultivos, enemigos…
        GL->>OQ: sendChat / sendGifts
        GL->>W: makeSnapshot(viewerId)
        GL->>OQ: try_push(SnapshotMessage)
        GL->>OQ: sendDayEnd / sendNotifications
        GL->>GL: sleep_until(tickStart + 5 ms)
    end
    Tx->>OQ: pop()
    Tx->>Tx: message.send(protocol)
```

Detalles importantes:

- El **tick dura 5 ms** (`TICK_DURATION`) y el `dt` de cada actualización se acota a 0,25 s
  (`MAX_TICK_DELTA_SECONDS`) para que una pausa larga no "teletransporte" nada.
- Se procesan **hasta 256 comandos por tick**. La `commandQueue` tiene tope: si un cliente la llena,
  `pushCommand` devuelve `false` y el `Receiver` corta esa conexión.
- Los snapshots se mandan con **`try_push`**: si la cola de un cliente lento está llena, el mensaje se
  descarta en vez de bloquear al `GameLoop`. El siguiente snapshot lo reemplaza.
- Los **avisos** (agua, cosecha, leche, huevos) se envían con `GameLoopOutbound::sendNotifications`. Los de
  la granja le llegan a cada jugador **cuando está en la granja**: si se generan mientras está en otra
  zona (por ejemplo al pasar de día), quedan pendientes y se entregan **una sola vez** cuando entra. Los
  de la mazmorra y la sangre solo llegan a quien está en esa zona y nivel.
- Cada cliente recibe **su propio snapshot** (`makeSnapshot(playerId)`): solo el snapshot del dueño
  incluye su inventario; los demás ven a ese jugador sin inventario.
- Las posiciones viajan en **centi-celdas** (`uint16`, 1 celda = 100 unidades; `PositionScale`).

### 3.4. Comandos y mensajes (patrón Command)

**Entrante.** El `Receiver` lee un byte de operación y le pide a una *factory* que construya el
comando, que lee sus propios parámetros del socket:

```mermaid
classDiagram
    class CommandFactoryBase~T~ {
        #map commands
        +createCommand(clientId, op, protocol)
    }
    class GameCommandFactory
    class LobbyCommandFactory
    class GameCommand {
        <<interface>>
        #clientId
        +execute(GameWorld)*
    }
    class MoveCommand
    class UseToolCommand
    class AttackCommand
    class OtrosComandos
    CommandFactoryBase <|-- GameCommandFactory
    CommandFactoryBase <|-- LobbyCommandFactory
    GameCommand <|-- MoveCommand
    GameCommand <|-- UseToolCommand
    GameCommand <|-- AttackCommand
    GameCommand <|-- OtrosComandos
    GameCommandFactory ..> GameCommand : crea
```

Los comandos de juego están agrupados en `server/commands/` (`action/`, `movement/`, `interaction/`,
`chat/`, `gift/`, `community/`, `cheat/`). Los del lobby, en `server/lobby/commands/`. Las factories
son una tabla `operación → función que crea el comando` (`CommandFactoryBase`).

**Saliente.** Todo lo que el servidor envía es un `OutGoingMessage` con un método `send(ServerProtocol&)`
(en `server/network/SenderMessages/`): `SnapshotMessage`, `NotificationMessage`, `ChatMessage`,
`GiftOfferMessage`, `GiftResultMessage`, `LobbyResponseMessage`, `EndDayOkMessage`, `DayEndedMessage`.
Así **solo el `Sender` toca el socket para escribir**, y los demás hilos solo encolan.

### 3.5. Flujo: crear una partida

```mermaid
sequenceDiagram
    participant C as Cliente
    participant Rx as Receiver
    participant L as Lobby
    participant MC as WorldMapCatalog
    participant GL as GameLoop (nuevo)
    participant OQ as OutgoingQueue
    participant Tx as Sender

    C->>Rx: CREATE_GAME (nombre, jugador, máx., aspecto, mapId)
    Rx->>L: createGame(...)
    L->>MC: get(mapId)
    MC-->>L: mundo compartido de solo lectura (lee, valida y cachea)
    L->>GL: new GameLoop(config, info, mundo) + start()
    L->>GL: addPlayer(...) → token de sesión
    L-->>Rx: gameId, código de invitación, token, playerId
    Rx->>GL: addSender(clientId, outgoingQueue)
    Rx->>OQ: push(LobbyResponseMessage)
    OQ-->>Tx: pop()
    Tx-->>C: LOBBY_RESPONSE OK …
    loop cada tick
        GL->>OQ: try_push(SnapshotMessage)
        Tx-->>C: GAME_STATE_SNAP
    end
```

Si el mundo no existe o no es válido, `Lobby::createGame` responde `INVALID_MAP`. El `mapId` solo
puede tener letras, números, `-` y `_` (para que un cliente no pueda leer archivos arbitrarios).

### 3.6. Apagado ordenado

Al escribir `q` por stdin, `main` detiene el aceptador y sus conexiones, **guarda todas las partidas**
(`Lobby::saveAll`) y recién después detiene los `GameLoop` (`Lobby::stopAll`), para no perder el
progreso del día en curso. `SIGINT`/`SIGTERM` no se manejan: cortan el proceso sin guardar.

---

## 4. Cliente

### 4.1. Hilos

| Hilo | Qué hace |
|---|---|
| **Principal (Qt)** | La interfaz, el temporizador de sondeo de red (16 ms) y el de dibujo (16 ms, SDL2). |
| `NetworkClient::Sender` | Saca *pedidos* de la cola `outgoing` y los escribe en el socket. |
| `NetworkClient::Receiver` | Lee mensajes del socket y los pone en la cola `incoming`. |

```mermaid
flowchart LR
    UI["Pantallas Qt<br/>(hilo principal)"] -- "send(Request)" --> OUT[["outgoing<br/>Queue&lt;Request&gt;"]]
    OUT --> S["Sender<br/>(hilo)"] --> Sock((socket))
    Sock --> R["Receiver<br/>(hilo)"] --> IN[["incoming<br/>Queue&lt;ServerMessage&gt;"]]
    IN -- "tryPopMessage() cada 16 ms" --> SC["ServerConnection<br/>(QObject)"]
    SC -- "señales Qt" --> UI
```

El hilo de Qt **nunca bloquea en la red**: encola pedidos y lee mensajes con `tryPopMessage()`
(no bloqueante). Si la conexión se cae, `NetworkClient` lo avisa con un mensaje `ConnectionLost`.

### 4.2. Clases principales

```mermaid
classDiagram
    class MainWindow {
        +onConnectRequested(host, port)
    }
    class ServerConnection {
        <<QObject>>
        -NetworkClient client
        -QTimer pollTimer
        +signal snapshotReceived
        +signal lobbyResponse
        +signal chatReceived
    }
    class NetworkClient {
        -ClientProtocol protocol
        -Queue~Request~ outgoing
        -Queue~ServerMessage~ incoming
        +send(Request)
        +tryPopMessage() optional
        +move(dir, running)
        +useTool(tool)
    }
    class ClientProtocol {
        +receiveMessage() ServerMessage
        +sendMoveCommand(...)
    }
    class ClientState {
        -Snapshot snapshot_
        +apply(Snapshot)
        +ownPlayer() PlayerDTO
        +entityAt(x, y)
    }
    class InGameScreen {
        +keyPressEvent()
        +interactAt(x, y)
    }
    class GameView {
        -QTimer renderTimer_
        +renderFrame()
    }
    class SceneRenderer {
        +render(...)
    }
    class MapRenderer
    class EntityRenderer
    class PlayerRenderer
    MainWindow *-- ServerConnection
    MainWindow *-- InGameScreen
    ServerConnection *-- NetworkClient
    NetworkClient *-- ClientProtocol
    InGameScreen *-- GameView
    InGameScreen o-- ClientState
    GameView *-- SceneRenderer
    SceneRenderer *-- MapRenderer
    SceneRenderer *-- EntityRenderer
    SceneRenderer *-- PlayerRenderer
    SceneRenderer ..> ClientState : lee
```

- **`ServerConnection`** es el puente entre la red y Qt: convierte cada mensaje del servidor en una
  **señal** (`snapshotReceived`, `chatReceived`, `lobbyResponse`, `dayEndedReceived`…).
- **`ClientState`** guarda el último `Snapshot` y responde preguntas de la interfaz: *¿qué hay en esta
  celda?*, *¿quién soy yo?*, *¿qué tengo en el casillero 3?*
- **`InteractionResolver`** (en `client/game/`) decide, a partir de lo que hay bajo el mouse y lo que
  el jugador tiene en la mano, **qué comando mandar** (cosechar, plantar, abrir un cofre, dormir…). Es
  una función pura, fácil de probar.
- **Render.** `GameView` tiene un `QTimer` de 16 ms que llama a `SceneRenderer::render`, que dibuja con
  **SDL2** sobre la ventana nativa de Qt: primero el mapa (`MapRenderer`), después —ordenados por la
  coordenada Y para que se tapen bien— jugadores, entidades, ítems y sprites (`EntityRenderer`,
  `PlayerRenderer`); por último las alertas, la oscuridad de la noche, el HUD y el fundido al cambiar
  de zona. El personaje se dibuja por capas (`client/render/character/`).
- **Audio.** `AudioManager` usa SDL2_mixer; el catálogo de recursos y el dispositivo están separados
  (`AudioResourceCache`, `AudioDevice`).

### 4.3. Flujo: moverse

```mermaid
sequenceDiagram
    participant K as Teclado
    participant IG as InGameScreen
    participant NC as NetworkClient
    participant TX as Sender (hilo)
    participant SV as Servidor
    participant RX as Receiver (hilo)
    participant SC as ServerConnection
    participant CS as ClientState
    participant GV as GameView

    K->>IG: tecla W apretada
    IG->>NC: move(dirección, corriendo)
    NC->>TX: outgoing.push(Request)
    TX->>SV: MOVE (0x10) dirección corriendo
    SV->>SV: MoveCommand → colisión, puertas
    SV-->>RX: GAME_STATE_SNAP (0xA0)
    RX->>SC: incoming.push(SnapshotMsg)
    SC->>CS: snapshotReceived → apply(snapshot)
    GV->>CS: (cada 16 ms) lee el estado
    GV->>GV: SceneRenderer.render()
```

El cliente **no predice** el movimiento: dibuja la posición que manda el servidor (en centi-celdas,
sin interpolar). Mientras hay una tecla apretada, un temporizador (`moveTimer`, cada 25 ms) vuelve a
enviar el comando de movimiento.

---

## 5. Editor y formato de los mapas

El editor (`taller_editor`) y el modelo de mundo (`common/map/`) se resumen a continuación; el
formato del archivo está en la [sección 7.2](#72-mundos-mapsmapidtoml).

- **Modelo (`common/map/`, sin Qt ni SDL):** `WorldMap` = 13 zonas + una lista de 10 niveles de
  mazmorra + el `layout` (posición de cada zona exterior en el mapa mundi). Cada `Zone` tiene **dos
  capas** (`ground`, `collision`), **marcadores** (`DOOR`, `STAIRS`, `BED`, `NPC`, `CABIN`)
  y **sprites** (objetos grandes que se colocan por celdas).
- **Serialización:** `MapSerializer::load/save` (TOML, falla con mensajes claros si el
  archivo es inválido).
- **Validación:** `MapValidator::validate` devuelve la lista completa de problemas (10 niveles, 4
  comerciantes, una cama por jugador, puertas de ida y vuelta, bordes coincidentes…). **El mismo
  validador corre en el editor y en el servidor.**
- **Editor (MVC):** el controlador (`editor/controller/`, sin Qt) usa el patrón *Command* para
  deshacer/rehacer (`CommandStack`) y el patrón *Strategy* para las herramientas (`Tools`); la vista
  (`editor/view/`) solo dibuja y emite señales.

```mermaid
classDiagram
    class MapEditor {
        -WorldMap map
        -CommandStack history
        +use(tool, zone, x, y)
        +beginStroke()
        +endStroke()
        +undo()
        +redo()
    }
    class CommandStack {
        -undoStack
        -redoStack
        +execute(cmd)
        +undo()
        +redo()
    }
    class Command {
        <<interface>>
        +apply(WorldMap)*
        +revert(WorldMap)*
    }
    class ToolHandler {
        <<interface>>
        +use(map, zone, x, y) Command*
    }
    class MainWindow
    class ZoneView
    MapEditor *-- CommandStack
    CommandStack o-- Command
    ToolHandler ..> Command : devuelve
    MainWindow --> MapEditor : pide cada cambio
    MainWindow *-- ZoneView
```

El servidor usa el mundo así: `WorldMapCatalog` lo carga y valida; `GameMap` (por partida) responde
colisión, puertas, vecinos entre zonas exteriores y puntos de interés, **todos derivados de los
marcadores del archivo** (no hay coordenadas fijas en el código).

---

## 6. Protocolo de comunicación

Es un protocolo **binario sobre TCP**, sin cabecera de longitud: cada mensaje empieza con **un byte
de operación** y el receptor sabe, por esa operación, cuántos campos leer.

### 6.1. Primitivas (`common/protocolo/protocol.cpp`)

| Tipo | Tamaño | Codificación |
|---|---|---|
| `U8` | 1 byte | tal cual |
| `U16` | 2 bytes | **big-endian** (`htons`) |
| `U32` | 4 bytes | **big-endian** (`htonl`) |
| `string` | 2 + N bytes | `U16` con el largo N, seguido de los N bytes (sin terminador). Máximo 65 535. |
| `bool` | 1 byte | `0` o `1` |

Si el otro extremo cierra la conexión, cualquier lectura o escritura lanza `ConnectionClosedError`
(una condición esperada, no un error del protocolo).

**Posiciones:** `U16` en **centi-celdas** (`celda × 100`). Una posición de 12,5 celdas viaja como 1250.

### 6.2. Cliente → Servidor

El primer byte de cada mensaje es una operación. Hay dos familias.

**Lobby** (`LobbyOperation`, `common/constants/lobby/LobbyOperation.h`):

| Op | Nombre | Campos que siguen |
|---|---|---|
| `0x01` | `JOIN_GAME` | `string` código de invitación, `string` nombre del jugador, `string` token de sesión (vacío si es nuevo), aspecto (7 × `U8`) |
| `0x02` | `CREATE_GAME` | `string` nombre de la partida, `string` nombre del jugador, `U8` máx. jugadores, aspecto (7 × `U8`), `string` mapId, `U8` trucos habilitados (0/1) |
| `0x04` | `CONVERT_TO_MULTIPLAYER` | `U8` máx. jugadores |
| `0x05` | `QUIT_GAME` | — |
| `0x06` | `LIST_SAVED_GAMES` | — |

El **aspecto** son 7 bytes en este orden: piel, pelo, color de pelo, camisa, pantalón, sombrero,
accesorio.

**Juego** (`GameOperation`, `common/GameOperation.h`):

| Op | Nombre | Campos que siguen |
|---|---|---|
| `0x10` | `MOVE` | `U8` dirección, `U8` corriendo |
| `0x11` | `SELECT_SLOT` | `U8` casillero |
| `0x12` | `DROP_ITEM` | `U8` casillero, `U8` cantidad |
| `0x13` | `PLACE_DECORATION` | `U8` casillero, `U32` x, `U32` y |
| `0x14` | `INTERACT_CHEST` | `U16` id del cofre, `U8` casillero jugador, `U8` casillero cofre, `U8` cantidad, `U8` acción |
| `0x15` | `INTERACT_NPC` | `U8` punto de interés (comerciante) |
| `0x16` | `FACE_DIRECTION` | `U8` dirección |
| `0x17` | `RESPAWN` | — |
| `0x18` | `MOVE_DECORATION` | `U16` id, `U8` tipo de objeto, `U32` x, `U32` y |
| `0x19` | `PICKUP_OBJECT` | `U16` id, `U8` tipo de objeto |
| `0x1A` | `ROTATE_OBJECT` | `U16` id |
| `0x20` | `USE_TOOL` | `U8` herramienta |
| `0x21` | `PLANT_CROP` | `U8` cultivo |
| `0x22` | `HARVEST_CROP` | — |
| `0x23` | `ATTACK` | `U8` dirección |
| `0x24` | `COLLECT_ANIMAL_PRODUCT` | — |
| `0x30` | `CHAT_COMMAND` | `string` comando |
| `0x31` | `CHAT_BROADCAST` | `string` mensaje |
| `0x32` | `CHAT_PRIVATE` | `string` destinatario, `string` mensaje |
| `0x33` | `GIVE_GIFT` | `U16` id del destinatario, `U8` casillero, `U8` cantidad |
| `0x34` | `RESPOND_GIFT` | `U32` id del regalo, `U8` aceptar (0/1) |
| `0x40` | `DONATE_BUNDLE_ITEM` | `U8` bundle, `U8` casillero, `U8` cantidad |
| `0x41` | `DONATE_MONEY` | `U32` monto |
| `0x42` | `ACCEPT_END_DAY` | — |
| `0x43` | `SLEEP` | `U8` durmiendo (0/1) |
| `0x90` | `CHEAT_CODE` | `U8` código, `U8` bundle, `U32` monto |

Valores usados: **dirección** `0` arriba, `1` abajo, `2` izquierda, `3` derecha; **herramienta** `0`
pico, `1` regadera, `2` espada, `3` pala. Las operaciones de compra y venta de animales (`0x35` y
`0x36`) están reservadas en `GameOperation`; hoy el comercio se hace por los comandos de chat
`/comprar` y `/vender`.

### 6.3. Servidor → Cliente

Todo mensaje del servidor empieza con una operación de `ServerOperation`:

| Op | Nombre | Contenido |
|---|---|---|
| `0xA0` | `GAME_STATE_SNAP` | Un snapshot completo (ver 6.4). |
| `0xA1` | `END_DAY_OK` | — (el día está terminando: pedir confirmación). |
| `0xA2` | `DAY_ENDED` | `U16` número del nuevo día. |
| `0xA3` | `LOBBY_RESPONSE` | `U8` operación del lobby respondida, `U8` código de resultado, y si es `OK` los datos de esa operación (ver abajo). |
| `0xA4` | `NOTIFICATION` | `U16` cantidad; por cada una: `U8` tipo, `U16` x, `U16` y, `U8` cantidad, `U8` zona, `U8` nivel de mazmorra. |
| `0xA5` | `CHAT` | `U16` id del emisor, `string` nombre, `string` texto, `U8` privado. |
| `0xA6` | `GIFT_OFFER` | `U32` id, `U16` emisor, `string` nombre, `U16` ítem, `U8` cantidad, `U8` calidad. |
| `0xA7` | `GIFT_RESULT` | `U32` id, `U16` emisor, `U16` receptor, `U16` ítem, `U8` cantidad, `U8` calidad, `U8` estado, `string` mensaje. |

**Códigos de resultado del lobby** (`GameResultCode`): `0x00` OK, `0x01` partida no encontrada, `0x02`
partida llena, `0x03` jugador no encontrado, `0x04` operación inválida, `0x05` falló la creación,
`0x06` sesión inválida, `0x07` código de invitación inválido, `0x08` mundo inválido.

**Datos de `LOBBY_RESPONSE` cuando el resultado es OK:**

| Operación | Datos |
|---|---|
| `CREATE_GAME` | `U16` gameId, `string` código de invitación, `string` token de sesión, `U8` máx. jugadores, `U16` playerId |
| `JOIN_GAME` | `U16` gameId, `string` token de sesión, `U16` playerId |
| `LIST_SAVED_GAMES` | `U16` cantidad; por partida: `string` código, `string` nombre, `string` jugador, aspecto (7 × `U8`), `U8` multijugador, `U8` máx., `U16` día, `U8` completada, `U32` segundos transcurridos, `U8` trucos habilitados |
| `CONVERT_TO_MULTIPLAYER`, `QUIT_GAME` | — |

### 6.4. Snapshot

```
U32  tickId
U16  dayNumber
U8   hour, U8 minute
U8   isDayEnding, U8 isGameWon, U8 cheatsEnabled
string mapId
-- Centro Comunitario
U8   cantidad de bundles
  por bundle: U8 id, U8 completado, U32 progreso, U32 requerido,
              U32 cantidad de requisitos,
                por requisito: U16 ítem, U8 requerido, U8 donado, U8 calidad mínima
U8   todos completados
-- Jugadores
U8   cantidad
  por jugador: U16 id, string nombre, U16 x, U16 y, U8 dirección, U8 estado,
               U16 vida, U16 vida máx., U16 energía, U16 energía máx., U32 oro,
               U8 casillero elegido,
               U8 cantidad de ítems, por ítem: U16 id, U8 cantidad, U8 calidad, U8 casillero,
               aspecto (7 × U8), U8 zona, U8 nivel de mazmorra, U8 durmiendo
-- Entidades (cultivos, animales, enemigos, rocas, cofres, decoraciones, trampas, proyectiles, tierra)
U16  cantidad
  por entidad: U16 id, U8 tipo, U16 x, U16 y, U16 subtipo, U8 estado, U8 zona, U8 nivel
-- Ítems en el suelo
U16  cantidad
  por ítem: ítem (U16 id, U8 cantidad, U8 calidad, U8 casillero), U16 x, U16 y, U8 zona, U8 nivel
-- Cofres
U16  cantidad
  por cofre: U16 id, U8 cantidad de ítems, por ítem: (como arriba)
```

El snapshot **no incluye el mapa**: el cliente lo lee del archivo `maps/<mapId>.toml` y, al ver el
`mapId` del snapshot, carga el que corresponde. La zona y el nivel de cada jugador y entidad permiten
al cliente dibujar solo lo que está en la misma zona que el jugador local.

### 6.5. Robustez

- Los comandos de lobby validan largos máximos (`ProtocolLimits.h`: nombres de 32 bytes, mapId de 32,
  código de invitación de 16, token de 64) y que el texto sea UTF-8 válido sin caracteres de control.
- Un byte de operación desconocido corta la conexión de ese cliente (los demás no se afectan).
- El servidor limita la cantidad de partidas simultáneas (`NetworkLimits`).

---

## 7. Formato de los archivos

Todos los archivos de datos son **TOML** (legibles y comparables con `git diff`). Se leen con la
biblioteca `toml++`.

### 7.1. Configuración: `config/game.toml`

Se carga una sola vez al arrancar (`ConfigLoader::load`, dividido en varios *loaders* en
`common/config/loaders/`) y se pasa a todo por referencia constante. Un valor faltante o fuera de
rango hace fallar el arranque con un mensaje.

```toml
[game]
day_speed = "medium"          # "slow" | "medium" | "fast"
max_players = 4
[game.day_duration]
slow = 1200                   # segundos reales por día de juego
medium = 840
fast = 480

[player]
initial_health = 100.0
movement_speed = 7.5          # celdas por segundo
# ...

[persistence]   save_dir = "saves"
[maps]          dir = "maps"  default_map = "mundo_ejemplo"
[enemies.skeleton]   health = 40.0  damage = 8.0  speed = 5.0  gold_min = 5  gold_max = 25
                     spawn_probability = 0.60  minimum_dungeon_level = 1
[crops.*]  [animals.*]  [materials.*]  [prices.*]   # economía y balance
[community]                                          # lo que pide cada bundle
[[community.crops]]   item = "strawberry"  quantity = 3  min_quality = "incredible"
```

### 7.2. Mundos: `maps/<mapId>.toml`

Es el archivo que escribe el editor y leen el servidor y el cliente. Resumen del formato:

```toml
name = 'Valle de Pelican'

[farm]                                    # una tabla por zona
width = 62
height = 62
name = 'Granja'
collision = [ 1, 1, 1, ... ]              # width*height números: 0 libre, 1 bloqueado
ground    = [ 0, 0, 5, ... ]              # número de tile de suelo por celda

    [[farm.markers]]                      # puntos con significado para el juego
    type = 'DOOR'                         # DOOR | STAIRS | BED | NPC | CABIN
    x = 9
    y = 13
    destination = { level = 0, zone = 'CABIN' }

    [[farm.sprites]]                      # objetos grandes
    sprite = 'cabin_house'
    x = 6
    y = 8
    width = 5
    height = 6

[[dungeon]]                               # 10 veces: nivel 1, 2, …, 10
[[layout]]                                # dónde está cada zona exterior en el mapa mundi
zone = 'PIERRE_LAND'
x = 62
y = 0
```

- Cada capa es una **lista plana en orden de filas**: la celda `(x, y)` está en `y * width + x`.
- Las claves de cada tabla salen en **orden alfabético** (así guarda `toml++`).
- Un sprite guarda solo su `id` y su huella; el dibujo sale del `SpriteCatalog`.
- El archivo no lleva número de versión: un archivo con datos inválidos (largos de capa que no
  coinciden, zonas desconocidas…) se rechaza con un mensaje, pero no hay migración entre formatos.

### 7.3. Partidas guardadas: `saves/<CODIGO>.toml`

`WorldPersistenceService` captura el estado del mundo en un `SaveData` (`server/contracts/persistence/`),
`SaveCodec` lo convierte a TOML y `SaveStore` lo escribe en disco.

- **Cuándo:** al terminar cada día (el `GameLoop` marca `saveRequested_` y guarda en el siguiente
  tick con el lock tomado) y al apagar el servidor.
- **Atomicidad:** se escribe primero a un archivo temporal y después se hace `rename`, que reemplaza
  el destino de forma atómica: nunca queda un archivo a medias.
- **Qué contiene:** `version`, datos de la partida (nombre, dueño, modo, `mapId`, código de invitación),
  jugadores (posición, vida, energía, oro, inventario, aspecto…), la granja (tierra, cultivos,
  animales, productos caídos), ítems en el suelo, objetos colocados, el reloj, el centro comunitario
  (bundles, rachas de combate, parejas de vampiros) y los **tokens de sesión**.
- **Qué no contiene:** la mazmorra (se regenera al cargar; quien estaba adentro reaparece en la cabaña).
- **Validación:** un archivo con otra `version` o con datos inválidos lanza `SaveError` y la partida
  no se carga.
- **Reconexión:** el token de sesión de cada jugador está en el guardado, así que quien vuelve con su
  nombre y su token recupera su personaje, también después de reiniciar el servidor.

---

## 8. Concurrencia: resumen

| Recurso | Quién lo toca | Cómo se protege |
|---|---|---|
| `GameWorld` | `GameLoop` (tick) y los hilos que lo consultan | `loopMtx` en `GameLoop`; todo acceso externo por `withGameWorld`. |
| `commandQueue` | muchos `Receiver` (productores), un `GameLoop` (consumidor) | `Queue<T>` (interna, thread-safe, con tope). |
| `OutgoingQueue` de cada cliente | el `GameLoop` y el `Receiver` (productores), el `Sender` (consumidor) | `Queue<T>` thread-safe; el `GameLoop` usa `try_push`. |
| Tabla de partidas | varios `Receiver` | `lobbyMtx` en `Lobby`. |
| Caché de mundos | varias partidas creándose | `mutex` en `WorldMapCatalog`, que protege solo la caché (leer el disco va fuera del lock). |
| Socket de un cliente | `Receiver` solo lee, `Sender` solo escribe | Un hilo por sentido: no hay dos hilos escribiendo. |

Reglas del proyecto: nunca se usa `mutex.lock()`/`unlock()` a mano (siempre `lock_guard` /
`unique_lock`), los hilos se unen (`join`) en los destructores y los recursos del sistema se envuelven
en objetos RAII. El cierre ordenado se hace cerrando las colas: los hilos bloqueados en `pop()` reciben
`ClosedQueue` y terminan.

---

## 9. Calidad de código y pruebas

- **Formato:** `clang-format` (`.clang-format`). **Análisis estático:** `cppcheck` y `cpplint`
  (`CPPLINT.cfg`).
- **Hook de pre-commit** (`.githooks/pre-commit`, se activa con `make install-hooks`): formatea los
  archivos del commit y corre los análisis.
- **Integración continua** (`.github/workflows/code-quality.yml`): en cada *push* y *pull request*
  verifica formato, `cppcheck` y `cpplint`, y compila el servidor y los tests.
- **Warnings como errores:** `TALLER_MAKE_WARNINGS_AS_ERRORS=ON` por defecto
  (`cmake/CompilerWarnings.cmake`).
- **Pruebas:** GoogleTest, ejecutable `taller_tests` (`make run-tests`). Cubren el protocolo (ida y
  vuelta de cada mensaje), la carga de configuración, las reglas del dominio, la colisión de objetos
  colocados, la selección de audio y la red del cliente.

---

## 10. Cómo extender el proyecto

### Agregar una operación nueva del cliente

1. Sumá el valor a `GameOperation` (`common/GameOperation.h`).
2. Creá `server/commands/<grupo>/MiCommand.{h,cpp}` heredando de `GameCommand`; en el constructor
   leé del `Protocol` los campos, y en `execute(GameWorld&)` aplicá la regla.
3. Registralo en `GameCommandFactory` (tabla `operación → creador`).
4. Agregá el método de envío en `ClientProtocol` y en `NetworkClient`.
5. Sumá el `.cpp` a `server/CMakeLists.txt` (y a `tests/CMakeLists.txt` si lo cubrís con pruebas).
6. Documentalo en la tabla de la sección 6.2.

### Agregar un mensaje nuevo del servidor

1. Valor nuevo en `ServerOperation`.
2. Un método `send...` en `ServerProtocol` y una clase `OutGoingMessage` en
   `server/network/SenderMessages/`.
3. La lectura correspondiente en `ClientProtocol::receiveMessage` y un tipo en `ServerMessage`.
4. Una señal en `ServerConnection` si la interfaz debe reaccionar.

### Agregar un tipo de ítem o de cultivo

1. Valor en `ItemId` (`common/constants/model/ItemId.h`) y su definición en el catálogo de ítems.
2. Precios en `config/game.toml` (`[prices.*]`) y, si es un cultivo, su sección `[crops.*]`.
3. Sprite en el cliente (`ItemSpriteCatalog`, `ItemIcon`).
4. Si se vende o se compra, ofrecelo en `MarketCatalog`.

### Agregar un sprite al editor

Una línea en `SpriteCatalog.cpp` (`common/map/`): id, imagen, recorte y, si corresponde, qué marcador
crea. Los mapas viejos siguen funcionando. Si es una categoría nueva, sumala también a la lista de la
paleta (`editor/view/Panels.cpp`).

### Agregar un enemigo

Clase derivada de `Enemy` (`server/model/entities/`) con sus comportamientos propios (los métodos
virtuales de `Enemy` tienen valores neutros por defecto), una sección `[enemies.<nombre>]` en
`game.toml` y su sprite en el cliente (`EntityRenderer`).

---

*Limitaciones conocidas:* el cliente lee el archivo del mundo del disco (debe tener el mismo `.toml` que
el servidor); el cliente no predice el movimiento (depende de la latencia); no hay migración de
formatos de mundo ni de partidas guardadas.
