# Manual del proyecto

Documento corto sobre **cómo trabajó el equipo**: quién hizo qué, cómo se organizó el tiempo, qué
herramientas se usaron y qué se aprendió.


## Índice

1. [Equipo y distribución del trabajo](#1-equipo-y-distribución-del-trabajo)
2. [Organización por semana](#2-organización-por-semana)
3. [Plan inicial vs. lo que pasó](#3-plan-inicial-vs-lo-que-pasó)
4. [Herramientas utilizadas](#4-herramientas-utilizadas)
5. [Documentación que usamos para aprender](#5-documentación-que-usamos-para-aprender)
6. [Qué debería darse en Taller](#6-qué-debería-darse-en-taller)
7. [Puntos más problemáticos](#7-puntos-más-problemáticos)
8. [Estado final y errores conocidos](#8-estado-final-y-errores-conocidos)
9. [Si volviéramos a empezar](#9-si-volviéramos-a-empezar)

---

## 1. Equipo y distribución del trabajo

El equipo son **cuatro integrantes**. El historial tiene **303 commits** entre el 13 de octubre y el
1 de diciembre de 2026 (la tabla agrupa las distintas identidades de git de cada persona).

| Integrante | Áreas donde más trabajó |
|---|---|
| **Agustín Beltrame** | Red del servidor (protocolo base, `ClientConnection`, `Lobby`, ciclo del `GameLoop`), chat y regalos, Centro Comunitario y condición de victoria, trucos (*cheats*), refactors de arquitectura del servidor (servicios de `GameWorld`, persistencia, mensajes salientes), y en el cliente cofres, decoraciones, animaciones y ordenamiento de dibujo. |
| **Franco Martin Alonso** | Configuración del repositorio (`.clang-format`, *hooks*), modelo del juego (`Player`, entidades, cultivos, minería, mazmorra), interacción con NPC, dibujo del mapa en el cliente y, al final, **el modelo de mapas (`common/map/`) y el editor**. |
| **Tomás Van de Velde** | Firmas del `Lobby` y de los comandos, `CommandFactory`, `Snapshot` y `ServerProtocol`, comandos del lobby, **pantallas del cliente** (nueva partida, personalización del personaje, lobby, retomar partida), `ClientState`, pruebas de protocolo, conexión del editor al menú. |
| **Lucas Correa** | Configuración tipada y sus pruebas, procesamiento de comandos en el `GameLoop`, comercio y validaciones, **persistencia** (un archivo por partida), **audio** (música y efectos), proyectiles de calaveras y colisiones de decoraciones. |



## 2. Organización por semana

Semanas calendario (lunes a domingo) y cantidad de commits de cada una:

| Semana | Fechas | Qué se hizo (según el historial) |
|---|---|---|
| 1 | 12–18 oct | Repositorio inicial, `clang-format`, *pre-commit hook*, `Player`, esqueleto de `Lobby` y de los comandos, `CommandFactory`, `GameWorld` base. |
| 2 | 19–25 oct | Cultivos, minería, animales y mazmorra; `Snapshot` y `ServerProtocol`; comandos del lobby; configuración tipada ; protocolo base completo. |
| 3 | 26 oct–1 nov | El `GameLoop` ejecuta comandos sobre su `GameWorld`; arreglos de CMake para compilar todo junto; tipos de ítems. |
| 4 | 2–8 nov |Chat y regalos; comercio con NPC; estado de partida y reconexión; reloj y granja en segundos; `MapPosition` en el jugador; fachada segura de acceso al jugador; pantalla de nueva partida con personalización. |
| 5 | 9–15 nov | Centro Comunitario y victoria; primera versión de la persistencia (un archivo por partida); servicios del modelo (`SocialService`, reloj, notificaciones); conexión cliente–servidor y primera interfaz de punta a punta. |
| 6 | 16–22 nov | Trucos del enunciado; audio inicial; `ClientState`; carga del mapa en el cliente; refactors de ubicación de constantes y de servicios; **mapas y editor**. |
| 7 | 23–28 nov | Pulido: sensación de movimiento (posiciones en centi-celdas), animaciones, orden de dibujo, cofres de 30 casilleros, regalos, proyectiles de calaveras, popups del lobby, controlador de overlays, refactors de audio, de configuración y del editor, y esta documentación. |

## 3. Plan inicial vs. lo que pasó


- **¿Qué parte quedó lista antes de lo previsto y cuál se atrasó?**
- Completamos rapidamente todo lo que seria la logica en el servidor, lo que mas costo hacer despues es asociarlo con la UI del cliente.
- **¿Cuánto del plan original se cumplió**?
- Cumplimos con absolutamente todos los entregables solicitados.
- **Funcionalidades extras que agregamos**:
- Dormir cuando el jugador quiera hacerlo yendo hacia su cama.
- Mini mapa accesible con la letra M
- UI de menu de compra en los comerciantes


## 4. Herramientas utilizadas

Las que se pueden ver en el repositorio:

| Categoría | Herramienta |
|---|---|
| Lenguaje y compilación | C++20, **CMake** (con `FetchContent` para SDL2, SDL2pp, toml++ y GoogleTest), `make` |
| Interfaz y gráficos | **Qt** 6 para las pantallas y el editor; **SDL2**, SDL2_image, SDL2_mixer y SDL2_ttf (con el envoltorio **libSDL2pp**) para dibujar y el audio |
| Datos | **toml++** (configuración, mundos y partidas guardadas) |
| Pruebas | **GoogleTest** (`taller_tests`) |
| Formato y análisis estático | **clang-format**, **cppcheck**, **cpplint** |
| Automatización | *Hook* de pre-commit (`.githooks/pre-commit`, `make install-hooks`) y **GitHub Actions** (`.github/workflows/code-quality.yml`: formato, análisis y compilación del servidor con sus tests) |
| Control de versiones | Git y GitHub (ramas por componente, *pull requests*) |
| Diagramas | Mermaid (dentro de los `.md`) |
|IDEs utilizadas |VS Code |
|depuradores y herramientas de memoria|valgrind|
|Asistentes de IA|Claude y ChatGPT para recorte y creacion de sprites ademas de usarlo como auditor del repositorio y en la creacion de mapas |

## 5. Documentación que usamos para aprender

 - **Qt:** señales y slots, `QTimer`, `QGraphicsView` (editor), modelo de propiedad padre–hijo, MOC. https://wiki-qt-io.translate.goog/Qt_for_Beginners?_x_tr_sl=en&_x_tr_tl=es&_x_tr_hl=es&_x_tr_pto=tc
 - **SDL2 / SDL2pp:** dibujo de texturas sobre una ventana nativa de Qt, audio con SDL2_mixer. https://github.com/libsdl-org
 - **toml++:** lectura y escritura de tablas y arreglos. https://marzer.github.io/tomlplusplus/#mainpage-example-manipulations
 - **Concurrencia en C++:** `std::thread`, `std::mutex`/`lock_guard`, colas bloqueantes, cierre ordenado. Material de la cátedra: clases, TPs individuales y *recaps*.
## 6. Qué debería darse en Taller


**Qt y programación de interfaces**: el cliente y el editor dependen mucho de Qt, que no se enseña practicamente nada en la materia.
**Cómo armar un instalador o paquete**



## 7. Puntos más problemáticos


 | Tema | Qué se ve en el historial |
 |---|---|
 | **Propiedad y tiempos de vida de los objetos** entre `Lobby`, `GameLoop` y `GameWorld` | Varios refactors de punteros y referencias internas, inversión de la dependencia Lobby–GameLoop y arreglos de *lifetimes* (semanas 4–5). |
 | **Concurrencia** | Un lock explícito en el `GameLoop` con invariante verificable, separación de los mensajes salientes, cierre ordenado de colas e hilos. |
 | **Integrar la compilación** del servidor, el cliente y el editor | Arreglos de CMake y scripts separados para compilar el servidor y el cliente. |
**Movimiento y colisión** | La velocidad pasó de 100 a unas 7 celdas por segundo y las posiciones a centi-celdas para evitar atravesar paredes y saltos visuales. |
| **Coherencia entre editor, servidor y cliente** | Un modelo de mundo único en `common/map/`, el mismo validador en el editor y el servidor, y reglas de colocación compartidas. |
| **Persistencia** | Pasar de un archivo global a un archivo por partida, guardado atómico y regeneración de la mazmorra al cargar. |

## 8. Estado final y errores conocidos

Limitaciones conocidas:

- **El cliente lee el archivo del mundo desde el disco** para dibujarlo: tiene que tener el mismo
  `.toml` que el servidor.
- **El cliente no predice el movimiento**: dibuja la posición que manda el servidor, así que depende de
  la latencia.
- **No hay migración** de formatos de mundo ni de partidas guardadas.
- `Ctrl+C` (`SIGINT`/`SIGTERM`) corta el servidor **sin guardar**: hay que apagarlo con `q`.
- Solo compila en **Linux** (sockets POSIX).

## 9. Si volviéramos a empezar


**A nivel código**
- Definir **el protocolo y los DTOs primero** (con pruebas de ida y vuelta desde el día 1) y
diseñar el modelo del servidor en servicios chicos desde el comienzo, para no tener que refactorizarlo mas adelante.
Decidir el **modelo de mundo y de coordenadas** (una celda = una unidad, posiciones en centi-celdas)
**A nivel organización**
Fijar un **cronograma con hitos semanales verificables** y repartir el pulido de la interfaz a lo largo del proyecto, no en la última semana.

