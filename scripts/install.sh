#!/usr/bin/env bash
# Instalador del TP: instala las dependencias del sistema, compila en Release e instala los
# binarios y datos en $HOME/.local.
# Uso: scripts/install.sh
# Variables opcionales: APP_NAME, BUILD_DIR, JOBS, QT6_PREFIX, PREFIX.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP_NAME="${APP_NAME:-stardew-tpg}"
PREFIX="${PREFIX:-${HOME}/.local}"
BUILD_DIR="${BUILD_DIR:-${ROOT_DIR}/build/install}"
JOBS="${JOBS:-$(nproc)}"
CONFIG_HOME="${XDG_CONFIG_HOME:-${HOME}/.config}"
QT6_PREFIX="${QT6_PREFIX:-${HOME}/.local/qt6}"

BIN_DIR="${PREFIX}/bin"
SHARE_DIR="${PREFIX}/share/${APP_NAME}"
CONFIG_DIR="${CONFIG_HOME}/${APP_NAME}"

say() { printf '\n==> %s\n' "$*"; }
die() { printf 'ERROR: %s\n' "$*" >&2; exit 1; }

# Qt puede venir del sistema o de una instalación local en QT6_PREFIX. No es una dependencia que
# CMake pueda descargar sola, así que hay que verificar que esté antes de configurar.
qt_is_installed() {
    if [[ -d "${QT6_PREFIX}/usr/lib/x86_64-linux-gnu/cmake/Qt6" ]]; then
        return 0
    fi
    if command -v pkg-config >/dev/null 2>&1; then
        pkg-config --exists Qt6Core 2>/dev/null || pkg-config --exists Qt5Core 2>/dev/null
        return $?
    fi
    for dir in /usr/lib/*/cmake/Qt6 /usr/lib/*/cmake/Qt5; do
        if [[ -d "${dir}" ]]; then
            return 0
        fi
    done
    return 1
}

# Instala con apt lo que falte (build-essential, cmake, git y Qt). Las demás librerías (SDL2,
# SDL2pp, toml++, GoogleTest) las baja y compila CMake por FetchContent.
install_dependencies() {
    local missing=()
    if ! command -v cmake >/dev/null 2>&1; then
        missing+=("cmake")
    fi
    if ! command -v git >/dev/null 2>&1; then
        missing+=("git")
    fi
    if ! command -v g++ >/dev/null 2>&1 || ! command -v make >/dev/null 2>&1; then
        missing+=("build-essential")
    fi
    if ! qt_is_installed; then
        missing+=("qt")
    fi
    if [[ ${#missing[@]} -eq 0 ]]; then
        return
    fi
    if ! command -v apt-get >/dev/null 2>&1; then
        die "Faltan dependencias (${missing[*]}) y no hay apt-get. Instalalas manualmente y reintentá."
    fi

    local sudo_cmd=()
    if [[ "${EUID}" -ne 0 ]]; then
        if ! command -v sudo >/dev/null 2>&1; then
            die "Faltan dependencias (${missing[*]}) y no hay sudo. Ejecutá el instalador como root."
        fi
        sudo_cmd=(sudo)
    fi

    local packages=(build-essential cmake git)
    if [[ " ${missing[*]} " == *" qt "* ]]; then
        if apt-cache show qt6-base-dev >/dev/null 2>&1; then
            packages+=(qt6-base-dev)
        else
            packages+=(qtbase5-dev)
        fi
    fi

    say "Instalando dependencias del sistema: ${packages[*]}"
    "${sudo_cmd[@]}" apt-get update
    "${sudo_cmd[@]}" env DEBIAN_FRONTEND=noninteractive apt-get install -y "${packages[@]}"

    if ! qt_is_installed; then
        die "Se instalaron los paquetes pero no se encontró Qt. Probá con QT6_PREFIX=/ruta/a/qt6."
    fi
}

install_dependencies

CMAKE_ARGS=(
    -S "${ROOT_DIR}" -B "${BUILD_DIR}"
    -DCMAKE_BUILD_TYPE=Release
    -DTALLER_CLIENT=ON -DTALLER_SERVER=ON -DTALLER_EDITOR=ON
    # El instalador no compila ni corre tests: eso es parte del flujo de desarrollo.
    -DTALLER_TESTS=OFF
    # Un warning de un header de terceros (por ejemplo Qt6) no debe romper un build Release.
    -DTALLER_MAKE_WARNINGS_AS_ERRORS=OFF
    -DTALLER_REQUIRE_GUI=ON
    # Los codecs opcionales de SDL2_mixer y FreeType de SDL2_ttf no están en una Ubuntu limpia.
    -DSDL2MIXER_OPUS=OFF -DSDL2MIXER_MOD=OFF -DSDL2MIXER_MIDI=OFF
    -DSDL2MIXER_WAVPACK=OFF -DSDL2TTF_VENDORED=ON
)

if [[ -d "${QT6_PREFIX}/usr/lib/x86_64-linux-gnu/cmake/Qt6" ]]; then
    CMAKE_ARGS+=(
        "-DCMAKE_PREFIX_PATH=${QT6_PREFIX}/usr"
        "-DQt6_DIR=${QT6_PREFIX}/usr/lib/x86_64-linux-gnu/cmake/Qt6"
    )
fi

say "Configurando en ${BUILD_DIR}"
cmake "${CMAKE_ARGS[@]}"

say "Compilando con ${JOBS} trabajos"
cmake --build "${BUILD_DIR}" --parallel "${JOBS}"

say "Instalando en ${PREFIX} (nombre: ${APP_NAME})"
mkdir -p "${BIN_DIR}" "${SHARE_DIR}/assets" "${SHARE_DIR}/maps" "${SHARE_DIR}/saves" "${CONFIG_DIR}"

cp -f "${BUILD_DIR}/taller_client" "${BUILD_DIR}/taller_server" \
      "${BUILD_DIR}/taller_editor" "${BIN_DIR}/"
cp -a "${ROOT_DIR}/assets/." "${SHARE_DIR}/assets/"
cp -f "${ROOT_DIR}"/common/map/*.toml "${SHARE_DIR}/maps/"
# No pisar la configuración si ya existe: puede tener cambios hechos por el usuario.
if [[ ! -f "${CONFIG_DIR}/game.toml" ]]; then
    cp -f "${ROOT_DIR}/config/game.toml" "${CONFIG_DIR}/game.toml"
fi

# El servidor y el cliente buscan config/game.toml y maps/ relativos al cwd.
ln -sfn "${CONFIG_DIR}" "${SHARE_DIR}/config"

# Los binarios van a ~/.local/bin; los launchers hacen cd al directorio de datos para que
# las rutas relativas (assets, maps, saves, config) resuelvan sin tocar el código.
make_launcher() {
    local name="$1" binary="$2"
    cat > "${BIN_DIR}/${name}" <<EOF
#!/usr/bin/env bash
set -euo pipefail
cd "${SHARE_DIR}"
exec "${BIN_DIR}/${binary}" "\$@"
EOF
    chmod +x "${BIN_DIR}/${name}"
}

make_launcher "stardew-client" "taller_client"
make_launcher "stardew-server" "taller_server"
make_launcher "stardew-editor" "taller_editor"

say "Listo"
echo "  Binarios:      ${BIN_DIR}/taller_{client,server,editor}"
echo "  Assets:        ${SHARE_DIR}/assets"
echo "  Mundos:        ${SHARE_DIR}/maps"
echo "  Configuración: ${CONFIG_DIR}/game.toml"
echo "  Launchers:     stardew-client | stardew-server <puerto> | stardew-editor [mapa.toml]"
if [[ ":${PATH}:" != *":${BIN_DIR}:"* ]]; then
    echo "  Agregá ${BIN_DIR} a tu PATH para usar los launchers."
fi
