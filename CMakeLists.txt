cmake_minimum_required(VERSION 3.24)

if (POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

if (NOT DEFINED CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 20)
endif()

set(CMAKE_CXX_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # Genera compile_commands.json para VS Code

project(taller_tp
    VERSION 1.0
    HOMEPAGE_URL "https://github.com/URL-HERE"
    LANGUAGES CXX
)

# CMake 4 eliminó la compatibilidad con dependencias que declaran
# cmake_minimum_required < 3.5. El FreeType vendorizado por SDL2_ttf (y otras
# dependencias de FetchContent) todavía lo hacen, así que les permitimos seguir
# configurándose con versiones nuevas de CMake.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "Minimum policy version for legacy third-party deps")

option(TALLER_TESTS "Enable / disable tests." ON)
option(TALLER_CLIENT "Enable / disable client program." ON)
option(TALLER_SERVER "Enable / disable server program." ON)
option(TALLER_EDITOR "Enable / disable editor program." ON)
# Por defecto los warnings no cortan la compilación: los headers de Qt6 (y otros third-party)
# pueden emitir warnings con -Werror en Release y romper un build que debería funcionar. El modo
# estricto sigue disponible con -DTALLER_MAKE_WARNINGS_AS_ERRORS=ON (lo usa el CI).
option(TALLER_MAKE_WARNINGS_AS_ERRORS "Enable / disable warnings as errors." OFF)
option(TALLER_REQUIRE_GUI "Fail if Qt is missing instead of disabling the client and the editor." OFF)

message(STATUS "CXX Compiler: ${CMAKE_CXX_COMPILER_ID}")

# Common lib
add_library(taller_common STATIC)

# TOML
find_package(tomlplusplus CONFIG QUIET)
if(NOT tomlplusplus_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        tomlplusplus
        GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
        GIT_TAG v3.4.0
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(tomlplusplus)
endif()

target_link_libraries(taller_common PUBLIC tomlplusplus::tomlplusplus)

# Config file
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/config")
configure_file(
    "${CMAKE_SOURCE_DIR}/config/game.toml"
    "${CMAKE_BINARY_DIR}/config/game.toml"
    COPYONLY
)

# Mundos jugables: el servidor lee `maps/<mapId>.toml` (ver [maps] en config/game.toml). El mundo de
# ejemplo hecho con el editor se copia junto al ejecutable, igual que la config.
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/maps")
configure_file(
    "${CMAKE_SOURCE_DIR}/common/map/mundo_ejemplo.toml"
    "${CMAKE_BINARY_DIR}/maps/mundo_ejemplo.toml"
    COPYONLY
)

add_subdirectory(common/)

include(cmake/CompilerWarnings.cmake)
set_project_warnings(taller_common ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)

target_include_directories(taller_common PUBLIC .)

# Qt (cliente y editor): el servidor y los tests no lo necesitan. Si Qt no está instalado se
# deshabilitan el cliente y el editor con un aviso, salvo que se pida lo contrario con
# -DTALLER_REQUIRE_GUI=ON (lo usan scripts/build.sh y el CI para que la falta de Qt sea un error).
if(TALLER_CLIENT OR TALLER_EDITOR)
    # Qt6 con fallback a Qt5
    find_package(Qt6 COMPONENTS Core Widgets QUIET
        HINTS /usr/lib/x86_64-linux-gnu/cmake/Qt6
    )
    if(Qt6_FOUND)
        message(STATUS "Using Qt6")
        set(QT_LIBRARIES Qt6::Core Qt6::Widgets)
    else()
        find_package(Qt5 COMPONENTS Core Widgets QUIET
            HINTS /usr/lib/x86_64-linux-gnu/cmake/Qt5
        )
        if(Qt5_FOUND)
            message(STATUS "Using Qt5")
            set(QT_LIBRARIES Qt5::Core Qt5::Widgets)
        endif()
    endif()

    if(NOT Qt6_FOUND AND NOT Qt5_FOUND)
        if(TALLER_REQUIRE_GUI)
            message(FATAL_ERROR "Qt no encontrado (instalar qtbase5-dev o Qt6) y TALLER_REQUIRE_GUI=ON.")
        endif()
        message(WARNING "Qt no encontrado: se deshabilitan el cliente y el editor. "
                        "Instalá qtbase5-dev (o Qt6), o pasá -DTALLER_CLIENT=OFF -DTALLER_EDITOR=OFF "
                        "para no ver este aviso.")
        set(TALLER_CLIENT OFF)
        set(TALLER_EDITOR OFF)
    else()
        # Qt MOC/UIC/RCC auto-generation (solo si hay Qt; antes de crear los targets que lo usan)
        set(CMAKE_AUTOMOC ON)
        set(CMAKE_AUTOUIC ON)
        set(CMAKE_AUTORCC ON)
    endif()
endif()

# SDL2 (solo el cliente: el editor no dibuja con SDL)
if(TALLER_CLIENT)
    include(FetchContent)

    # Desactivar tests/ejemplos de SDL2 antes de incluirlo para evitar errores de build
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_STATIC_PIC ON CACHE BOOL "" FORCE)
    set(SDL_TEST OFF CACHE BOOL "" FORCE)
    set(SDL_TESTS OFF CACHE BOOL "" FORCE)
    set(SDL2PP_STATIC ON CACHE BOOL "" FORCE)

    # SDL2_mixer 2.8 falla al configurar si falta libopusfile-dev. El juego usa
    # mp3/ogg/wav, que se decodifican con minimp3/stb_vorbis vendorizados, así que
    # desactivamos los codecs opcionales que exigen librerías del sistema y
    # vendorizamos FreeType en SDL2_ttf. Así el build no depende de paquetes extra.
    set(SDL2MIXER_OPUS OFF CACHE BOOL "" FORCE)
    set(SDL2MIXER_MOD OFF CACHE BOOL "" FORCE)
    set(SDL2MIXER_MIDI OFF CACHE BOOL "" FORCE)
    set(SDL2MIXER_WAVPACK OFF CACHE BOOL "" FORCE)
    set(SDL2TTF_VENDORED ON CACHE BOOL "" FORCE)

    FetchContent_Declare(
        SDL2
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-2.30.8
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )
    FetchContent_Declare(
        SDL2_image
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
        GIT_TAG release-2.8.2
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )
    FetchContent_Declare(
        SDL2_mixer
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
        GIT_TAG release-2.8.0
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )
    FetchContent_Declare(
        SDL2_ttf
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
        GIT_TAG release-2.22.0
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )
    FetchContent_Declare(
        libSDL2pp
        OVERRIDE_FIND_PACKAGE
        URL https://github.com/libSDL2pp/libSDL2pp/archive/cc198c9a5657048bee67ece82de620b2d5661084.zip
    )

    FetchContent_MakeAvailable(SDL2 SDL2_image SDL2_mixer SDL2_ttf libSDL2pp)
endif()

# Cliente
if(TALLER_CLIENT)
    add_executable(taller_client)
    add_subdirectory(client)
    
    add_dependencies(taller_client taller_common SDL2pp::SDL2pp)
    set_project_warnings(taller_client ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)
    target_include_directories(taller_client PRIVATE ${libSDL2pp_SOURCE_DIR})
    
    target_link_libraries(taller_client
        PRIVATE
        taller_common
        SDL2pp::SDL2pp
        SDL2_mixer::SDL2_mixer-static
        ${QT_LIBRARIES}
    )

    # Qt es pesado y casi todas las unidades del cliente lo usan: se compila una sola vez y se
    # reutiliza. Cada .cpp sigue incluyendo lo que usa (el PCH no reemplaza a los includes).
    target_precompile_headers(taller_client PRIVATE
        <QtCore>
        <QtGui>
        <QtWidgets>
        <algorithm>
        <cstdint>
        <memory>
        <optional>
        <string>
        <utility>
        <vector>
    )
endif()

# Servidor
if(TALLER_SERVER)
    add_executable(taller_server)
    add_subdirectory(server)
    add_dependencies(taller_server taller_common)
    set_project_warnings(taller_server ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)
    target_link_libraries(taller_server PRIVATE taller_common)
endif()

# Editor
if(TALLER_EDITOR)
    add_executable(taller_editor)
    add_subdirectory(editor)

    add_dependencies(taller_editor taller_common)
    set_project_warnings(taller_editor ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)

    target_link_libraries(taller_editor
        PRIVATE
        taller_common
        ${QT_LIBRARIES}
    )
endif()

# Tests
if(TALLER_TESTS)
    enable_testing()

    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
    )

    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    include(GoogleTest)

    add_executable(taller_tests)
    add_subdirectory(tests/)

    add_dependencies(taller_tests taller_common)
    # Para que los tests encuentren archivos del repo (por ejemplo el mapa de ejemplo).
    target_compile_definitions(taller_tests PRIVATE TALLER_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
    set_project_warnings(taller_tests ${TALLER_MAKE_WARNINGS_AS_ERRORS} TRUE)
    target_include_directories(taller_tests
        PUBLIC
        .
        ${gtest_SOURCE_DIR}/include
        ${gmock_SOURCE_DIR}/include
    )
    target_link_libraries(taller_tests
        PRIVATE
        taller_common
        GTest::gtest_main
    )
    gtest_discover_tests(taller_tests)
endif()

# Copiar assets al build en cada compilación: así un asset recién agregado aparece sin
# necesidad de volver a configurar CMake (file(COPY) sólo corría al configurar).
add_custom_target(copy_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/assets" "${CMAKE_BINARY_DIR}/assets"
    COMMENT "Copiando assets al directorio de build"
    VERBATIM)
if(TALLER_CLIENT)
    add_dependencies(taller_client copy_assets)
endif()