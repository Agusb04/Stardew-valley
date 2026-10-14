# Guía de Instalación del Entorno y Configuración del Repositorio

Este documento contiene las instrucciones paso a paso para instalar las dependencias necesarias, configurar las herramientas de calidad de código y compilar el proyecto del TP Final.

---

## 1. Instalación de Dependencias del Sistema

En sistemas basados en **Ubuntu / Debian / Linux Mint**, ejecutá el siguiente comando para instalar las herramientas de compilación, las librerías de `SDL2`, `GoogleTest` y las herramientas de análisis de código (`clang-format`, `cppcheck`, `cpplint`):

```bash
sudo apt-get update && sudo apt-get install -y \
    build-essential \
    cmake \
    clang-format \
    cppcheck \
    python3-pip \
    libsdl2-dev \
    libsdl2-image-dev \
    libsdl2-mixer-dev \
    libsdl2-ttf-dev \
    libgtest-dev

pip3 install cpplint
```

---

## 2. Instalación de SDL2pp (Wrapper de C++)

`SDL2pp` debe compilarse e instalarse localmente desde su repositorio oficial:

```bash
rm -rf libSDL2pp
git clone https://github.com/libSDL2pp/libSDL2pp.git
cd libSDL2pp
mkdir build && cd build
cmake ..
make -j$(nproc)
sudo make install
cd ../..
rm -rf libSDL2pp
```

---

## 3. Configuración del Git Pre-Commit Hook (Formateo Automático)

Para activar el script local que aplica `clang-format` automáticamente a los archivos modificados antes de cada `git commit`, ejecutá **una sola vez** estos comandos en la raíz de tu repositorio local:

```bash
chmod +x .githooks/pre-commit
git config core.hooksPath .githooks
```

> **Nota:** A partir de este momento, cada vez que hagas `git add` y `git commit`, el código se formateará automáticamente respetando las reglas definidas en `.clang-format`.

---

## 4. Compilación del Proyecto

Para compilar todos los componentes del proyecto (cliente, servidor, editor y tests):

```bash
# 1. Crear y entrar a la carpeta de build
mkdir -p build && cd build

# 2. Configurar y compilar con CMake
cmake ..
make -j$(nproc)
```

Los ejecutables resultantes se encontrarán generados dentro de la carpeta `build/`.