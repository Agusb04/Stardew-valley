#!/usr/bin/env bash
# Instalador del TP: compila, corre los tests y deja los binarios y datos en $HOME/.local.
# Uso: scripts/install.sh
# Variables opcionales: APP_NAME, BUILD_DIR, JOBS, QT6_PREFIX, PREFIX.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP_NAME="${APP_NAME:-stardew-tpg}"
PREFIX="${PREFIX:-${HOME}/.local}"
BUILD_DIR="${BUILD_DIR:-${ROOT_DIR}/build/install}"
JOBS="${JOBS:-$(nproc)}"
CONFIG_HOME="${XDG_CONFIG_HOME:-${HOME}/.config}"

BIN_DIR="${PREFIX}/bin"
SHARE_DIR="${PREFIX}/share/${APP_NAME}"
CONFIG_DIR="${CONFIG_HOME}/${APP_NAME}"

say() { printf '\n==> %s\n' "$*"; }
die() { printf 'ERROR: %s\n' "$*" >&2; exit 1; }

for tool in cmake ctest; do
    command -v "${tool}" >/dev/null 2>&1 || die "Falta ${tool}. Instalá cmake antes de continuar."
done

# Qt es la única dependencia que CMake no baja solo: las demás vienen por FetchContent.
CMAKE_ARGS=(
    -S "${ROOT_DIR}" -B "${BUILD_DIR}"
    -DCMAKE_BUILD_TYPE=Release
    -DTALLER_CLIENT=ON -DTALLER_SERVER=ON -DTALLER_EDITOR=ON
    -DTALLER_TESTS=ON -DTALLER_REQUIRE_GUI=ON
    # Los codecs opcionales de SDL2_mixer y FreeType de SDL2_ttf no están en una Ubuntu limpia.
    -DSDL2MIXER_OPUS=OFF -DSDL2MIXER_MOD=OFF -DSDL2MIXER_MIDI=OFF
    -DSDL2MIXER_WAVPACK=OFF -DSDL2TTF_VENDORED=ON
)

QT6_PREFIX="${QT6_PREFIX:-${HOME}/.local/qt6}"
if [[ -d "${QT6_PREFIX}/usr/lib/x86_64-linux-gnu/cmake/Qt6" ]]; then
    CMAKE_ARGS+=(
        "-DCMAKE_PREFIX_PATH=${QT6_PREFIX}/usr"
        "-DQt6_DIR=${QT6_PREFIX}/usr/lib/x86_64-linux-gnu/cmake/Qt6"
    )
elif pkg-config --exists Qt6Core 2>/dev/null || pkg-config --exists Qt5Core 2>/dev/null; then
    : # Qt del sistema: CMake lo encuentra solo.
else
    die "No se encontró Qt. Instalá qt6-base-dev (o qtbase5-dev), o pasá QT6_PREFIX=/ruta/a/qt6."
fi

say "Configurando en ${BUILD_DIR}"
cmake "${CMAKE_ARGS[@]}"

say "Compilando con ${JOBS} trabajos"
cmake --build "${BUILD_DIR}" --parallel "${JOBS}"

say "Corriendo tests unitarios"
# Secuencial: algunos tests de red usan puertos fijos y colisionan con ctest -j.
ctest --test-dir "${BUILD_DIR}" --output-on-failure

say "Instalando en ${PREFIX} (nombre: ${APP_NAME})"
mkdir -p "${BIN_DIR}" "${SHARE_DIR}/assets" "${SHARE_DIR}/maps" "${SHARE_DIR}/saves" "${CONFIG_DIR}"

cp -f "${BUILD_DIR}/taller_client" "${BUILD_DIR}/taller_server" \
      "${BUILD_DIR}/taller_editor" "${BIN_DIR}/"
cp -a "${ROOT_DIR}/assets/." "${SHARE_DIR}/assets/"
cp -f "${ROOT_DIR}"/common/map/*.toml "${SHARE_DIR}/maps/"
cp -f "${ROOT_DIR}/config/game.toml" "${CONFIG_DIR}/game.toml"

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
