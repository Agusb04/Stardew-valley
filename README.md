# Stardew Valley — TP Final de Taller de Programación

Juego de granja y aventura multijugador inspirado en *Stardew Valley*, hecho en C++20 para la materia
Taller de Programación. Se cultiva, se cría ganado, se baja a una mazmorra de 10 niveles, se comercia
con cuatro vendedores y se gana completando los cinco *bundles* del Centro Comunitario.

El proyecto tiene tres programas:

| Programa | Qué es |
|---|---|
| `taller_server` | Servidor de la partida (sin interfaz). |
| `taller_client` | El juego (Qt + SDL2). |
| `taller_editor` | Editor de mundos (Qt). |

## Inicio rápido (Ubuntu 24.04 o equivalente)

```bash
# 1. Dependencias (o usá directamente scripts/install.sh, que las instala solo)
sudo apt-get update
sudo apt-get install -y build-essential cmake git qt6-base-dev
# En sistemas con Qt5 en lugar de Qt6: qtbase5-dev

# 2. Compilar (la primera vez descarga librerías: hace falta internet)
make compile-debug

# 3. Servidor (terminal 1)
cd build && ./taller_server 1234

# 4. Cliente (terminal 2)
cd build && ./taller_client
```

En la pantalla de conexión usá `127.0.0.1` y el puerto `1234`.

## Documentación

| Documento | Para qué |
|---|---|
| [Manual del usuario](docs/manual_usuario.md) | Compilar, configurar, jugar y usar el editor. |
| [Documentación técnica](docs/documentacion_tecnica.md) | Arquitectura, diagramas, protocolo y formato de archivos. |
| [Manual del proyecto](docs/manual_proyecto.md) | Organización del equipo, herramientas y lecciones. |


## Estructura

```
client/   cliente (pantallas Qt, dibujo con SDL2, red)
server/   servidor (red, lobby, GameLoop, modelo del juego, persistencia)
editor/   editor de mundos (controlador sin Qt + vista Qt)
common/   código compartido (protocolo, DTOs, configuración, modelo de mapas)
config/   game.toml: toda la configuración del juego
assets/   imágenes y sonidos
scripts/  build.sh y run-server.sh
tests/    pruebas con GoogleTest
docs/     documentación
```

## Comandos útiles

| Comando | Qué hace |
|---|---|
| `make compile-debug` | Compila servidor, cliente, editor y tests en `build/`. |
| `make run-tests` | Compila y corre las pruebas. |
| `./scripts/build.sh` | Compila cliente/editor (`build/`) y servidor/tests (`build-server/`) y corre los tests. |
| `./scripts/run-server.sh [puerto]` | Levanta el servidor desde `build-server/` (puerto 1234 por defecto). |
| `./scripts/install.sh` | Instala las dependencias del sistema, compila en Release y deja todo en `~/.local` (no corre tests). |
| `make install-hooks` | Activa el hook de pre-commit (formato y análisis estático). |
| `make clean` | Borra `build/`. |

Más detalles de dependencias, versiones y configuración en el
[manual del usuario](docs/manual_usuario.md).
