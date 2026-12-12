# Manual del usuario

Este manual explica cómo **compilar, configurar y jugar** al juego, y cómo crear mundos nuevos con
el editor. Está pensado para alguien que **no** es experto en C++: alcanza con copiar y pegar los
comandos en una terminal.



## Índice

1. [Qué es este juego](#1-qué-es-este-juego)
2. [Requisitos](#2-requisitos)
3. [Compilar el proyecto](#3-compilar-el-proyecto)
4. [Configuración](#4-configuración)
5. [Levantar el servidor](#5-levantar-el-servidor)
6. [Abrir el cliente y empezar a jugar](#6-abrir-el-cliente-y-empezar-a-jugar)
7. [Cómo se juega](#7-cómo-se-juega)
8. [Jugar con amigos (multijugador)](#8-jugar-con-amigos-multijugador)
9. [Crear mundos nuevos con el editor](#9-crear-mundos-nuevos-con-el-editor)
10. [Partidas guardadas](#10-partidas-guardadas)
11. [Problemas frecuentes](#11-problemas-frecuentes)

---

## 1. Qué es este juego

Es un juego de granja y aventura inspirado en *Stardew Valley*, para uno o varios jugadores
conectados por red. En él vas a:

- cultivar y cosechar frutillas, cebollas de verdeo, papas y calabazas;
- criar vacas y gallinas y recolectar leche y huevos;
- bajar a la **mazmorra** (10 niveles) a minar carbón, lapislázuli, plata y oro, y a pelear con
  esqueletos, orcos, vampiros y calaveras;
- vender lo que juntes y comprar semillas, animales y decoraciones a los cuatro comerciantes del
  pueblo (Pierre, Clint, Marnie y Robin);
- **completar los cinco "bundles" del Centro Comunitario** para ganar la partida.

El proyecto tiene **tres programas**:

| Programa | Para qué sirve | Ejecutable |
|---|---|---|
| **Servidor** | Corre la partida. Tiene que estar encendido antes de jugar. | `taller_server` |
| **Cliente** | Es el juego: la ventana donde se juega. | `taller_client` |
| **Editor** | Crea y modifica los mundos (mapas). | `taller_editor` |

![Pantalla de juego](img/01-juego.png)

---

## 2. Requisitos

### Sistema operativo

**Linux (Ubuntu 24.04 LTS o equivalente, como Xubuntu 24.04).** El proyecto usa sockets POSIX y no
compila en Windows ni en macOS.

### Dependencias

| Dependencia | Versión mínima | Para qué |
|---|---|---|
| Compilador C++ con soporte de **C++20** (`g++`) | el de Ubuntu 24.04 (g++ 13) | todo |
| **CMake** | 3.24 | configurar la compilación |
| **Git** | cualquiera reciente | CMake descarga algunas librerías |
| **Qt** (módulos `Core` y `Widgets`) | Qt 5.15 o Qt 6 | cliente y editor |
| **SDL2**, **SDL2_image**, **SDL2_mixer**, **SDL2_ttf** | 2.30 / 2.8 / 2.8 / 2.22 | dibujo y audio del cliente |
| **libSDL2pp** | (se descarga sola) | envoltorio C++ de SDL2 |
| **toml++** | 3.4.0 (se descarga sola) | lectura de archivos `.toml` |
| **GoogleTest** | (se descarga sola) | tests (opcional) |
| **Conexión a internet** | — | la **primera** vez que se compila, CMake descarga SDL2, SDL2pp, toml++ y GoogleTest |

> Las versiones de SDL2 y compañía las fija el propio `CMakeLists.txt` (SDL2 2.30.8, SDL2_image
> 2.8.2, SDL2_mixer 2.8.0, SDL2_ttf 2.22.0): CMake las baja y las compila, no hay que instalarlas
> a mano. Lo que sí hay que tener instalado son las librerías de desarrollo del sistema que esas
> bibliotecas necesitan (ver el siguiente paso).

### Instalar las dependencias (Ubuntu / Debian / Linux Mint)

Copiá y pegá en una terminal:

```bash
sudo apt-get update
sudo apt-get install -y \
    build-essential cmake git \
    qtbase5-dev \
    libsdl2-dev libsdl2-image-dev libsdl2-mixer-dev libsdl2-ttf-dev
```

Para comprobar que quedó todo, estos comandos tienen que imprimir una versión:

```bash
g++ --version        # con soporte de C++20 (g++ 13 en Ubuntu 24.04)
cmake --version      # 3.24 o superior
git --version
```

> **Solo servidor.** Si en una máquina solo querés levantar el servidor, no hace falta Qt ni SDL2:
> alcanza con `build-essential cmake git`.

---

## 3. Compilar el proyecto

### 3.1. Descargar el código

```bash
git clone <URL-DEL-REPOSITORIO> taller-tp
cd taller-tp
```

### 3.2. Compilar todo (la forma más simple)

Dentro de la carpeta del proyecto:

```bash
make compile-debug
```

Eso hace tres cosas: crea la carpeta `build/`, configura el proyecto con CMake y compila el servidor,
el cliente, el editor y los tests. **La primera vez tarda varios minutos** (compila SDL2 y Qt
precompilado) y necesita internet.

Al terminar, los programas quedan en `build/`:

```
build/taller_server
build/taller_client
build/taller_editor
build/taller_tests
```

Junto a ellos CMake copia automáticamente lo que los programas necesitan para correr:
`build/config/game.toml` (la configuración), `build/maps/mundo_ejemplo.toml` (el mundo de ejemplo) y
`build/assets/` (imágenes y sonidos).

> Si Qt no está instalado, CMake **no falla**: avisa con una advertencia y compila solo el servidor
> y los tests. Si ves el aviso *"Qt no encontrado: se deshabilitan el cliente y el editor"* y querías
> jugar, instalá `qtbase5-dev` (o Qt 6) y volvé a ejecutar `make compile-debug`.

### 3.3. Compilar con el script (cliente/editor por un lado, servidor por otro)

El script `scripts/build.sh` hace la compilación en dos carpetas separadas y además **corre los
tests**:

```bash
./scripts/build.sh
```

- Cliente y editor quedan en `build/`.
- Servidor y tests quedan en `build-server/`.

Este script exige que Qt esté instalado (si falta, termina con error).

### 3.4. Opciones de compilación

Se pueden prender y apagar partes del proyecto al configurar:

| Opción | Por defecto | Efecto |
|---|---|---|
| `-DTALLER_SERVER=ON/OFF` | ON | compila el servidor |
| `-DTALLER_CLIENT=ON/OFF` | ON | compila el cliente |
| `-DTALLER_EDITOR=ON/OFF` | ON | compila el editor |
| `-DTALLER_TESTS=ON/OFF` | ON | compila los tests |
| `-DTALLER_MAKE_WARNINGS_AS_ERRORS=ON/OFF` | OFF | los *warnings* del compilador cuentan como error (el CI lo prende para el servidor y los tests) |

Ejemplo: compilar solo el servidor, sin tests:

```bash
cmake -S . -B build -DTALLER_CLIENT=OFF -DTALLER_EDITOR=OFF -DTALLER_TESTS=OFF
cmake --build build -j"$(nproc)"
```

### 3.5. Comprobar que todo anda (opcional)

```bash
make run-tests
```

Compila (si hace falta) y corre las pruebas automáticas. Si todas pasan, la compilación es correcta.

### 3.6. Empezar de cero

```bash
make clean
```

Borra la carpeta `build/`.

---

## 4. Configuración

Todo lo configurable está en **un solo archivo**: [`config/game.toml`](../config/game.toml). Al
compilar, CMake lo copia a `build/config/game.toml`, y **los programas leen esa copia** (por eso hay
que ejecutarlos desde la carpeta `build/`, ver más abajo). Si lo modificás, **reiniciá el servidor**
para que tome los cambios.

Los parámetros más útiles:

| Sección | Parámetro | Qué hace |
|---|---|---|
| `[game]` | `day_speed` | Velocidad del día: `"slow"`, `"medium"` o `"fast"`. |
| `[game]` | `max_players` | Máximo de jugadores por partida (por defecto 4). |
| `[game.day_duration]` | `slow` / `medium` / `fast` | Segundos reales que dura un día de juego (1200 / 840 / 480). |
| `[player]` | `initial_health`, `initial_energy` | Vida y energía iniciales (100). |
| `[player]` | `movement_speed`, `run_speed_multiplier` | Velocidad al caminar y al correr. |
| `[player]` | `initial_gold_min`, `initial_gold_max` | Rango del oro inicial aleatorio (0–100). |
| `[audio]` | `sound_volume`, `music_volume` | Volumen de 0 a 100. |
| `[persistence]` | `save_dir` | Carpeta donde se guardan las partidas (`saves`). |
| `[maps]` | `dir`, `default_map` | Carpeta de mundos (`maps`) y mundo por defecto (`mundo_ejemplo`). |
| `[enemies.*]` | `health`, `damage`, `speed`, … | Vida, daño y velocidad de cada tipo de enemigo. |
| `[crops.*]`, `[animals.*]` | | Tiempos de crecimiento y producción. |
| `[prices.*]` | `buy`, `sell` | Precios de cada producto. |
| `[community]` y `[[community.*]]` | | Qué pide cada bundle del Centro Comunitario. |

Si el archivo tiene un error (un valor fuera de rango, una clave mal escrita), el programa se niega a
arrancar y muestra el motivo.

### Recursos (imágenes y sonidos)

No hay que descargar nada aparte: **los recursos ya vienen en la carpeta `assets/` del repositorio**
y CMake los copia a `build/assets/` en cada compilación. Si agregás o cambiás una imagen, alcanza con
volver a ejecutar `make compile-debug`.

### Mundos

Los mundos son archivos `.toml` en la carpeta `maps/`. Se copia `mundo_ejemplo.toml`
automáticamente a `build/maps/`. Para sumar uno propio, copiá su `.toml` a esa carpeta (ver la
sección del editor).

---

## 5. Levantar el servidor

El servidor tiene que estar corriendo **antes** de abrir el cliente. Se ejecuta desde la carpeta
donde está su configuración (`build/`, o `build-server/` si usaste `scripts/build.sh`) indicando el
**puerto** en el que va a escuchar:

```bash
cd build
./taller_server 1234
```

Debería imprimir:

```
Server running on port 1234. Enter q to quit.
```

Para apagarlo escribí `q` y Enter. **Al apagarse guarda todas las partidas.** `Ctrl+C` corta el servidor sin guardar.

Atajo con el script (usa `build-server/` y el puerto 1234 si no indicás otro):

```bash
./scripts/run-server.sh          # puerto 1234
./scripts/run-server.sh 5000     # otro puerto
```

> Si querés jugar con otras computadoras, abrí ese puerto en el firewall y pasales la IP de la
> máquina del servidor.

---

## 6. Abrir el cliente y empezar a jugar

Con el servidor encendido, en **otra terminal**:

```bash
cd build
./taller_client
```

También se puede indicar el servidor al abrir y saltear la pantalla de conexión:

```bash
./taller_client <IP-del-servidor> <puerto>
./taller_client 127.0.0.1 1234
```

> Hay que ejecutar el cliente **desde la carpeta `build/`**: ahí están `config/` y `assets/`. Si lo
> abrís desde otro lado, aparece el error *"No se pudo cargar config/game.toml"*.

### Las pantallas, en orden

1. **Conectar al servidor.** Escribí la dirección (`127.0.0.1` si el servidor está en tu misma
   máquina) y el puerto, y apretá *Conectar*.
   ![Pantalla de conexión](img/02-conectar.png)
2. **Menú principal.** Desde acá podés:
   - **Nueva partida:** crear una partida propia.
   - **Unirse (lobby):** entrar a la partida de otro jugador con su código de invitación.
   - **Retomar partida:** continuar una partida guardada.
   - **Editor:** abrir el editor de mundos.
   - **Configuración:** subir o bajar el volumen de la música y los sonidos, y la pantalla completa.
   - **Salir.**
   ![Menú principal](img/03-menu.png)
3. **Nueva partida.** Elegí el nombre de la partida, el nombre y el aspecto de tu personaje (piel,
   pelo, color de pelo, camisa, pantalón, sombrero y accesorio), la cantidad máxima de jugadores, si
   va a ser multijugador, **en qué mundo** jugar y si los **trucos** (*cheats*) están habilitados.
   ![Crear partida](img/04-nueva-partida.png)
4. Al crearla, el servidor te da un **código de invitación**: es lo que tus amigos usan para unirse.

---

## 7. Cómo se juega

![HUD del juego](img/05-hud.png)

En la pantalla ves: el reloj con el día y la hora, tu oro, las barras de **vida** y **energía** y la
barra de **inventario** de 9 casilleros (en la parte de abajo).

### Controles

| Tecla / botón | Acción |
|---|---|
| **W A S D** o **flechas** | Moverte |
| **Shift** (mantener) | Correr |
| **Click izquierdo** sobre una celda | Usar el objeto que tenés en la mano (herramienta o espada) hacia esa celda |
| **C** | Usar el objeto de la mano hacia donde estás mirando |
| **Click derecho** sobre una celda (o **X** con el mouse encima) | Interactuar: cosechar, plantar, recolectar, abrir un cofre, hablar con un comerciante, dormir en la cama, regalar, colocar una decoración |
| **1 … 9** | Elegir el casillero del inventario |
| **R** (con el mouse sobre un mueble) | Girar el mueble colocado |
| **G** | Tirar al suelo lo que tenés en la mano (con **Shift**, de a una unidad) |
| **E** o **Esc** | Abrir el menú |
| **M** | Abrir el mapa del mundo |
| **F** | Abrir el Centro Comunitario |
| **T** o **Enter** | Abrir el chat |
| **F1** | Abrir el panel de trucos (*cheats*), si la partida se creó con trucos habilitados |

### Herramientas del inicio

Empezás con cuatro objetos: **pico** (rocas y minerales), **pala** (arar la tierra), **regadera**
(regar) y **espada** (pelear).

### La granja

1. **Arar:** elegí la pala y usala sobre la tierra de la granja.
2. **Plantar:** elegí una semilla (se compran a Pierre) y hacé click derecho sobre la tierra arada.
3. **Regar:** usá la regadera. Las plantas que necesitan agua o cuidado te avisan con un ícono.
4. **Cosechar:** click derecho sobre el cultivo maduro. La **calidad** de la cosecha va de *base*
   hasta *perfecta* y cambia el precio.
5. **Animales:** comprá vacas y gallinas a Marnie; cuando tienen un producto listo (leche o huevo),
   click derecho sobre ellos para recolectarlo.

### La mazmorra

Entrá por la puerta de la zona de la mazmorra. Tiene **10 niveles** que se bajan por escaleras.
Adentro:

- picá **rocas** para conseguir carbón, lapislázuli, plata y oro (a veces una roca despierta una
  horda de orcos);
- pelea con **esqueletos, orcos, vampiros y calaveras** con la espada;
- cuidado con las **trampas** (lanzallamas y pinchos);
- abrí los **cofres del tesoro** para ganar oro.

Si tu vida o tu energía llegan a cero **caés inconsciente**. Al caer inconsciente **el día termina
automáticamente** y, al empezar el día siguiente, reaparecés en la cama de tu cabaña con la mitad de la
vida y la energía. En **multijugador** se revive a todos los caídos al cambiar el día, también con la
mitad.

### Los comerciantes

Hacé click derecho sobre el comerciante dentro de su tienda para abrir el comercio.

| Comerciante | Compra | Vende |
|---|---|---|
| **Pierre** | cultivos, leche y huevos | semillas |
| **Clint** | minerales | — |
| **Marnie** | animales | vacas y gallinas |
| **Robin** | — | decoraciones y muebles (el surtido rota cada día) |

También se puede operar por **chat** con estos comandos: `/consultar_catalogo`,
`/comprar -producto- -cantidad-` y `/vender -producto- -cantidad-`.

### Dormir y pasar de día

Hacé click derecho sobre tu **cama** para dormir. El día termina cuando **se acaba el tiempo del día**
(su duración depende de `day_speed`) o cuando **todos los jugadores conectados están durmiendo**. Ahí
aparece un aviso, se **guarda la partida** y empieza el día siguiente.

### Decorar

Las decoraciones (cofres, sillas, estatuas, flores, vallas…) se compran a Robin. Elegilas en el
inventario y hacé click derecho en el lugar donde las querés poner. Los **cofres** guardan hasta 30
objetos: se abren con click derecho y se arrastran los objetos entre el cofre y tu inventario.

### Ganar la partida

Abrí el **Centro Comunitario** (tecla **F**). Hay **cinco bundles**:

| Bundle | Qué pide |
|---|---|
| **Cultivos** | entregar cantidades de los cuatro cultivos con calidad *increíble* |
| **Metales** | entregar carbón, lapislázuli, plata y oro |
| **Productos animales** | entregar leche y huevos |
| **Combate** | derrotar enemigos en la mazmorra: una racha de esqueletos, una horda de orcos, una pareja de vampiros y sobrevivir a un nivel con calaveras |
| **Dinero** | donar una suma de oro |

Los números exactos están en la sección `[community]` de `config/game.toml`. **Cuando los cinco
están completos, se gana la partida.**

### Chat y regalos

- Mensaje a todos: abrí el chat (**T**) y escribí.
- Mensaje privado: empezá con `@NombreDelJugador mensaje`.
- Regalo: poné en la mano lo que querés regalar y hacé click derecho sobre otro jugador; el otro
  puede aceptarlo o rechazarlo.

### Panel de trucos (F1)

Si al crear la partida dejaste tildado *Cheats habilitados*, **F1** abre un panel con atajos: recuperar vida o energía, sumar 1000 de
oro, completar un bundle o todos, saltar de nivel en la mazmorra y cuidar todos los cultivos o los
animales.

---

## 8. Jugar con amigos (multijugador)

1. Una persona levanta el servidor ([sección 5](#5-levantar-el-servidor)) en una máquina accesible
   por todos.
2. Cada jugador abre su cliente y se conecta a la **IP y puerto** del servidor.
3. El **dueño** crea la partida marcando *multijugador* y elige el máximo de jugadores.
4. El dueño comparte el **código de invitación**.
5. Los demás eligen **Unirse**, escriben el código y su personaje.

Cada jugador duerme en su propia cama de la cabaña. Si alguien se desconecta, **conserva su lugar**:
al volver a entrar con el mismo nombre retoma su personaje.

---

## 9. Crear mundos nuevos con el editor

El editor es un programa aparte para dibujar los mapas del juego.

### Abrirlo

Desde el menú principal del cliente (botón **Editor**), o por terminal:

```bash
cd build
./taller_editor                              # editor vacío
./taller_editor maps/mundo_ejemplo.toml      # abre un mundo existente
```

![Editor de mundos](img/06-editor.png)

### Qué se edita

Un mundo está formado por **13 zonas** más **10 niveles de mazmorra**. Hay 7 zonas **exteriores** (la
granja, las zonas de Pierre, Clint, Marnie y Robin, el exterior del centro comunitario y la entrada
a la mazmorra), que se ubican una al lado de otra en el **mapa mundi** y se recorren caminando, y 6
**interiores** (la cabaña, las cuatro tiendas y el interior del centro comunitario), a las que se
entra por puertas.

### Paso a paso

1. **Archivo → Nuevo mundo…** y poné un nombre. Se crean las 13 zonas y los 10 niveles vacíos.
2. Cada zona tiene su **pestaña**. Hay además una pestaña **Mapa mundi** para ver cómo encajan las
   zonas exteriores (los bordes en **verde** coinciden, en **rojo** no coinciden).
3. **Dibujá el suelo** con las herramientas *Pintar suelo* y *Balde*, y elegí el tile en el panel de la
   derecha.
4. **Bloqueá o liberá celdas** con *Bloquear paso* y *Liberar paso* (las bloqueadas se ven con un velo
   rojo; el menú *Ver → Ver colisión* lo muestra u oculta): ahí no se puede caminar.
5. **Colocá objetos** con *Colocar sprite*: casas, árboles, cabaña, camas, puertas, escaleras, los
   comerciantes y las trampas de la mazmorra. Los sprites crean solos las puertas, las camas y los
   comerciantes que el juego necesita. *Mover sprite* y *Borrar sprite* corrigen lo que ya colocaste.
6. Mirá el panel **Problemas del mundo** (abajo): lista **todo lo que falta** para que el mundo sea
   jugable (la cabaña, las puertas de ida y vuelta, los 4 comerciantes, una cama por jugador, los
   bordes que coinciden…). Cuando dice *"El mundo es válido"*, está listo.
7. **Deshacer / Rehacer** con `Ctrl+Z` / `Ctrl+Y` (menú *Editar*).
8. **Archivo → Guardar** (`Ctrl+S`) y guardá el archivo `.toml`. El editor deja guardar un mundo con problemas
   para que puedas seguir otro día, pero **el servidor no lo acepta** hasta que sea válido.

### Usar el mundo en el juego

Copiá el `.toml` a la carpeta `maps/` (junto al ejecutable: `build/maps/`). Al crear una partida
nueva, aparecerá en el selector **Mundo**. El nombre del archivo (sin `.toml`) es el identificador del
mundo, y solo puede tener letras, números, `-` y `_` (hasta 32 caracteres).

> **Importante:** el servidor y el cliente leen el mismo archivo, así que el mundo tiene que estar
> en la carpeta `maps/` de **ambos**.

El formato del archivo y la arquitectura del editor están en la
[documentación técnica](documentacion_tecnica.md#5-editor-y-formato-de-los-mapas).

---

## 10. Partidas guardadas

- El servidor guarda cada partida **al terminar cada día** y **al apagarse**, en la carpeta `saves/`
  (dentro de la carpeta desde la que se ejecutó el servidor, por ejemplo `build/saves/`), en un archivo
  `CODIGO.toml` por partida.
- Para continuar, en el cliente elegí **Retomar partida**: lista las partidas guardadas con su día y
  su estado. Una partida **ya ganada** figura como *Completada* y no se puede retomar.
- Para unirse a una partida guardada que no está cargada en memoria alcanza con el **código de
  invitación**: el servidor la lee del disco.
- Al reiniciar el servidor, quien estaba dentro de la mazmorra reaparece en su cabaña (la mazmorra se
  regenera).

---

## 11. Problemas frecuentes

| Síntoma | Causa probable | Solución |
|---|---|---|
| *"Qt no encontrado: se deshabilitan el cliente y el editor"* al compilar | Falta Qt | `sudo apt-get install qtbase5-dev` y volver a compilar |
| CMake falla al descargar librerías | Sin internet o sin `git` | Revisar la conexión; instalar `git` |
| El cliente dice *"No se pudo cargar config/game.toml"* | Se ejecutó fuera de `build/` | `cd build` y volver a ejecutar |
| El cliente no se conecta | Servidor apagado, IP o puerto incorrectos, firewall | Verificar que el servidor diga *"Server running on port …"* y usar el mismo puerto |
| *"No se encontró el editor"* al tocar *Editor* | No se compiló el editor | `make compile-debug` (con Qt instalado) |
| Al crear la partida aparece *mundo inválido* | El mundo tiene problemas o no existe en `maps/` del servidor | Abrirlo en el editor, corregir lo que lista el panel de problemas y copiarlo a `maps/` |
| No se oye nada | Volumen en 0 o falta de audio en el sistema | Configuración del menú; revisar `libsdl2-mixer-dev` |
| El servidor no arranca: *"Usage: ./taller_server <port>"* | Falta el puerto | `./taller_server 1234` |
