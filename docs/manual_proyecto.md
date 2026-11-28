# Manual del proyecto

Documento corto sobre **cómo trabajó el equipo**: quién hizo qué, cómo se organizó el tiempo, qué
herramientas se usaron y qué se aprendió.

> **Cómo está armado este borrador.** Todo lo que se puede **comprobar con el historial de git** (cantidad de
> commits, áreas del código, orden cronológico) ya está completado. Lo que **solo el equipo sabe** (el plan
> inicial, las dificultades, la opinión sobre la materia) está marcado con
> **`COMPLETAR (equipo)`** y trae una pregunta guía o una propuesta basada en lo que se ve en el
> código. Hay que revisarlo, corregirlo y borrar los carteles antes de entregar.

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

El equipo son **cuatro integrantes**. El historial tiene **281 commits** entre el 13 de octubre y el
28 de noviembre de 2026 (la tabla agrupa las distintas identidades de git de cada persona).

| Integrante | Commits (aprox.) | Áreas donde más trabajó (según git) |
|---|---|---|
| **Agustín Beltrame** | 100 | Red del servidor (protocolo base, `ClientConnection`, `Lobby`, ciclo del `GameLoop`), chat y regalos, Centro Comunitario y condición de victoria, trucos (*cheats*), refactors de arquitectura del servidor (servicios de `GameWorld`, persistencia, mensajes salientes), y en el cliente cofres, decoraciones, animaciones y ordenamiento de dibujo. |
| **Franco Martin Alonso** | ~80 | Configuración del repositorio (`.clang-format`, *hooks*), modelo del juego (`Player`, entidades, cultivos, minería, mazmorra), interacción con NPC, dibujo del mapa en el cliente y, al final, **el modelo de mapas (`common/map/`) y el editor**. |
| **Tomás Van de Velde** | ~46 | Firmas del `Lobby` y de los comandos, `CommandFactory`, `Snapshot` y `ServerProtocol`, comandos del lobby, **pantallas del cliente** (nueva partida, personalización del personaje, lobby, retomar partida), `ClientState`, pruebas de protocolo, conexión del editor al menú. |
| **Lucas Correa** | ~52 | Configuración tipada y sus pruebas, procesamiento de comandos en el `GameLoop`, comercio y validaciones, **persistencia** (un archivo por partida), **audio** (música y efectos), proyectiles de calaveras y colisiones de decoraciones. |

> **COMPLETAR (equipo):** revisen la tabla. Los commits cuentan líneas y archivos, no el trabajo de
> diseño, de revisión ni de pareja. ¿Hubo tareas hechas en conjunto que git no refleja (sesiones de
> *pair programming*, revisiones de *pull requests*, debugging)? ¿Cómo se repartieron las tareas al
> principio y cambió con el tiempo? Agreguen una frase por persona con **lo que cada uno considera su
> aporte principal**.

## 2. Organización por semana

Semanas calendario (lunes a domingo) y cantidad de commits de cada una:

| Semana | Fechas | Commits | Qué se hizo (según el historial) |
|---|---|---|---|
| 1 | 12–18 oct | 37 | Repositorio inicial, `clang-format`, *pre-commit hook*, `Player`, esqueleto de `Lobby` y de los comandos, `CommandFactory`, `GameWorld` base. |
| 2 | 19–25 oct | 28 | Cultivos, minería, animales y mazmorra; `Snapshot` y `ServerProtocol`; comandos del lobby; configuración tipada con pruebas; protocolo base completo. |
| 3 | 26 oct–1 nov | 24 | El `GameLoop` ejecuta comandos sobre su `GameWorld`; arreglos de CMake para compilar todo junto; tipos de ítems. |
| 4 | 2–8 nov | 32 | Chat y regalos; comercio con NPC; estado de partida y reconexión; reloj y granja en segundos; `MapPosition` en el jugador; fachada segura de acceso al jugador; pantalla de nueva partida con personalización. |
| 5 | 9–15 nov | 34 | Centro Comunitario y victoria; primera versión de la persistencia (un archivo por partida); servicios del modelo (`SocialService`, reloj, notificaciones); conexión cliente–servidor y primera interfaz de punta a punta. |
| 6 | 16–22 nov | 41 | Trucos del enunciado; audio inicial; `ClientState`; carga del mapa en el cliente; refactors de ubicación de constantes y de servicios; **mapas y editor**. |
| 7 | 23–28 nov | 85 | Pulido: sensación de movimiento (posiciones en centi-celdas), animaciones, orden de dibujo, cofres de 30 casilleros, regalos, proyectiles de calaveras, popups del lobby, controlador de overlays, refactors de audio, de configuración y del editor, y esta documentación. |

> **COMPLETAR (equipo):** agregar las **reuniones** que no aparecen en git (entregas
> intermedias, correcciones de la cátedra, decisiones de diseño) y quién se ocupó de qué en cada semana.

## 3. Plan inicial vs. lo que pasó

> **COMPLETAR (equipo):** pegar acá el cronograma original y compararlo con el real. Preguntas guía:
>
> - ¿Qué parte quedó lista antes de lo previsto y cuál se atrasó?
> - ¿Cuánto del plan original se cumplió (servidor, cliente, editor, persistencia, audio, documentación)?
> - ¿Qué funcionalidades se agregaron que no estaban planeadas?
>
> **Lo que se nota en el historial** (para validarlo con el equipo): la semana 7 concentra el 30 % de
> los commits del proyecto (85 de 281), lo que sugiere que parte del pulido de la interfaz y la
> integración final se dejó para el final; el editor y el modelo de mapas se integraron al servidor en
> las últimas semanas, después de que el cliente y el servidor ya funcionaban con un mapa fijo.

## 4. Herramientas utilizadas

Las que se pueden ver en el repositorio:

| Categoría | Herramienta |
|---|---|
| Lenguaje y compilación | C++20, **CMake** (con `FetchContent` para SDL2, SDL2pp, toml++ y GoogleTest), `make` |
| Interfaz y gráficos | **Qt** (5 o 6) para las pantallas y el editor; **SDL2**, SDL2_image, SDL2_mixer y SDL2_ttf (con el envoltorio **libSDL2pp**) para dibujar y el audio |
| Datos | **toml++** (configuración, mundos y partidas guardadas) |
| Pruebas | **GoogleTest** (`taller_tests`) |
| Formato y análisis estático | **clang-format**, **cppcheck**, **cpplint** |
| Automatización | *Hook* de pre-commit (`.githooks/pre-commit`, `make install-hooks`) y **GitHub Actions** (`.github/workflows/code-quality.yml`: formato, análisis y compilación del servidor con sus tests) |
| Control de versiones | Git y GitHub (ramas por componente, *pull requests*) |
| Diagramas | Mermaid (dentro de los `.md`) |

> **COMPLETAR (equipo):** IDEs y editores que usó cada uno (VS Code, CLion, Qt Creator…),
> depuradores y herramientas de memoria (*gdb*, *valgrind*), si usaron *sanitizers*, y si usaron
> asistentes de IA y para qué (el historial tiene al menos un commit con autoría de una herramienta
> externa).

## 5. Documentación que usamos para aprender

> **COMPLETAR (equipo):** listar las fuentes usadas. Los temas donde el proyecto exigió
> aprender cosas nuevas son estos; agreguen los enlaces y libros concretos:
>
> - **Qt:** señales y slots, `QTimer`, `QGraphicsView` (editor), modelo de propiedad padre–hijo, MOC.
> - **SDL2 / SDL2pp:** dibujo de texturas sobre una ventana nativa de Qt, audio con SDL2_mixer.
> - **toml++:** lectura y escritura de tablas y arreglos.
> - **CMake:** `FetchContent`, opciones, `AUTOMOC`, `configure_file`.
> - **Concurrencia en C++:** `std::thread`, `std::mutex`/`lock_guard`, colas bloqueantes, cierre ordenado.
> - **Sockets TCP y protocolos binarios:** endianness, serialización campo a campo.
> - **GoogleTest** y diseño de pruebas.
> - Material de la cátedra: clases, TPs individuales y *recaps*.

## 6. Qué debería darse en Taller


> - **Qt y programación de interfaces**: el cliente y el editor dependen mucho de Qt, que no se enseña practicamente nada en la materia.
> - **Diseño de protocolos** y manejo de versiones/compatibilidad.
> - **Cómo armar un instalador o paquete** el manual del usuario lo pide y es un problema real de distribución.


## 7. Puntos más problemáticos

> **COMPLETAR (equipo):** confirmen o corrijan esta lista, que sale de los *commits* de arreglos y
> refactors del historial, y agreguen lo que vivieron:
>
> | Tema | Qué se ve en el historial |
> |---|---|
> | **Propiedad y tiempos de vida de los objetos** entre `Lobby`, `GameLoop` y `GameWorld` | Varios refactors de punteros y referencias internas, inversión de la dependencia Lobby–GameLoop y arreglos de *lifetimes* (semanas 4–5). |
> | **Concurrencia** | Un lock explícito en el `GameLoop` con invariante verificable, separación de los mensajes salientes, cierre ordenado de colas e hilos. |
> | **Integrar la compilación** del servidor, el cliente y el editor | Arreglos de CMake en la semana 3 y scripts separados para compilar el servidor y el cliente. |
> | **Movimiento y colisión** | La velocidad pasó de 100 a unas 7 celdas por segundo y las posiciones a centi-celdas para evitar atravesar paredes y saltos visuales. |
> | **Coherencia entre editor, servidor y cliente** | Un modelo de mundo único en `common/map/`, el mismo validador en el editor y el servidor, y reglas de colocación compartidas. |
> | **Persistencia** | Pasar de un archivo global a un archivo por partida, guardado atómico y regeneración de la mazmorra al cargar. |

## 8. Estado final y errores conocidos

> **COMPLETAR (equipo):** ¿llegaron con todo lo que pedía el enunciado? Marquen qué quedó afuera.

Limitaciones que se conocen a partir del código (confirmar y completar):

- **No hay instalador.** La compilación se hace con `make compile-debug` o `scripts/build.sh`; el
  manual del usuario lista las dependencias. El `README.md` de la raíz sigue siendo el de la
  plantilla de la cátedra y hay que reemplazarlo.
- **El cliente lee el archivo del mundo desde el disco** para dibujarlo: tiene que tener el mismo
  `.toml` que el servidor.
- **No hay pruebas automáticas del editor ni del modelo de mapas** (`common/map/`): se borraron del
  repositorio en un commit anterior y se pueden recuperar del historial.
- **No hay migración de formatos**: un mundo o un guardado con otra versión se rechaza.
- **Operaciones reservadas sin usar:** `BUY_ANIMAL` y `SELL_ANIMAL` existen en el protocolo, pero el
  comercio de animales se hace por los comandos de chat.
- **Conversión a multijugador:** existe en el servidor y el protocolo, pero la interfaz del cliente
  no tiene un botón para pedirla.
- **Clases con mucha responsabilidad:** `GameWorld` (fachada con muchos métodos que delegan) e
  `InGameScreen` (la pantalla de juego del cliente) son las más grandes y las más difíciles de probar.
- **No se compiló ni se corrió la suite de pruebas** con los últimos cambios de refactor y de
  documentación al momento de escribir esto: hay que hacerlo antes de entregar.

## 9. Si volviéramos a empezar

> **COMPLETAR (equipo):** acá van las lecciones. Propuestas que salen del historial, para que las
> discutan:
>
> **A nivel código**
> - Definir **el protocolo y los DTOs primero** (con pruebas de ida y vuelta desde el día 1) y
>   diseñar el modelo del servidor en servicios chicos desde el comienzo, en vez de refactorizarlo en
>   las semanas 4 a 6.
> - Decidir el **modelo de mundo y de coordenadas** (una celda = una unidad, posiciones en centi-celdas)
>   antes de escribir movimiento, colisión y render.
> - Mantener las **pruebas** durante todo el proyecto (no borrarlas al refactorizar).
>
> **A nivel organización**
> - Fijar un **cronograma con hitos semanales verificables** y repartir el pulido de la interfaz a lo
>   largo del proyecto, no en la última semana.
> - Definir **quién es dueño de cada módulo** y cómo se revisan los *pull requests*.
> - Integrar el **instalador y la documentación** desde temprano, no al final.
