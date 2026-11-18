# AGENTS.md

C++20 multiplayer farming / dungeon game (Stardew Valley-like). Client-server over blocking
sockets; the authoritative game logic lives in `server/model/`. Comments, configuration and
most docs are in Spanish. This file is kept in English.

## Build and test

- Requires CMake >= 3.24 and a C++20 compiler. CMake always fetches `tomlplusplus` and
  GoogleTest. SDL2 / SDL2_image / SDL2_mixer / SDL2_ttf / libSDL2pp are fetched **only** when
  `TALLER_CLIENT=ON`; the editor does not use SDL (it links `taller_common` + Qt only).
- Qt6 is tried first, with a Qt5 fallback, for the client and the editor. If neither is found,
  both targets are disabled with a warning unless `TALLER_REQUIRE_GUI=ON` (used by
  `scripts/build.sh` and CI to turn a missing Qt into an error). Qt5 5.15.13 is available in
  this environment.
- Warnings are errors by default (`TALLER_MAKE_WARNINGS_AS_ERRORS=ON`).

Fast path (server + tests, no GUI dependencies):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DTALLER_CLIENT=OFF -DTALLER_EDITOR=OFF
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure \
  -E 'LowFindingsTest.AcceptorStopIsIdempotentAndReleasesThePort'
```

- `make compile-debug` reuses `build/` with the default options. With Qt installed that
  enables the client and the editor and triggers the slow SDL source fetch; pass
  `EXTRA_GENERATE`/`EXTRA_COMPILE` or configure manually to avoid it.
- `make run-tests` = `compile-debug` + `./build/taller_tests`.
- Single test: `./build/taller_tests --gtest_filter='FarmTickTest.*'`.
- Avoid `make all` unless a clean build is needed: it deletes `build/` and re-downloads
  dependencies.
- Verified on 2026-11-17 (`rama-servidor @ 1615767`): server and tests build clean,
  **463/463 tests pass** (464 defined; the one excluded test below is flaky), the editor builds
  with Qt5, and the client builds with the additional SDL flags listed below.
- Client build gotcha: `SDL2_mixer` enables codec backends by default whose system dev
  libraries are absent in this environment (OpusFile, libxmp, FluidSynth, WavPack), and
  `SDL2_ttf` looks for system FreeType. Either install those dev packages or configure with
  `-DSDL2MIXER_OPUS=OFF -DSDL2MIXER_MOD=OFF -DSDL2MIXER_MIDI=OFF
  -DSDL2MIXER_WAVPACK=OFF -DSDL2TTF_VENDORED=ON`. With those flags the client compiles clean.
  CI's `build-client` job installs only `qtbase5-dev`, so it may hit the same problem.
- Known flaky test: `LowFindingsTest.AcceptorStopIsIdempotentAndReleasesThePort`. Exclude it
  locally. Note that the CI job `build-server-and-tests` runs plain `ctest` without excluding
  it, so CI can fail intermittently.
- `.gitignore` ignores `build/` and `build-server/`. `AGENTS.md` and the external audit file
  are **not** ignored; they show up as untracked.

## Layout and CMake gotchas

- `common/` -> static library `taller_common`, linked by server, client, editor and tests.
  Holds config, command factories, constants, items, protocol, DTOs/snapshots and the map
  model (`common/map/`: `WorldMap`, TOML serializer, validator, sprite catalog).
- `server/` -> executable `taller_server`. `server/model/` is game logic (farming, dungeon,
  merchants, community center, social, snapshots), `server/network/` is sockets/threads,
  `server/lobby/` manages games, `server/persistence/` writes one TOML file per game.
- `client/` is real code, not a stub: `client/network/` (`ClientProtocol`, `NetworkClient`),
  `client/ui/screens/` (Qt menu, lobby, character creation; `InGameScreen` and
  `SettingsScreen` are provisional). There is no SDL game view yet.
- `editor/` is a full map editor, not a stub: `editor/controller/` (`MapEditor`,
  `CommandStack`, tools, `NewWorld`) and `editor/view/` (Qt).
- Source lists are explicit in each `CMakeLists.txt`; new files are not picked up
  automatically. Add new `.cpp`/headers to `common/CMakeLists.txt`, `server/CMakeLists.txt`,
  `client/CMakeLists.txt`, `editor/CMakeLists.txt` or `tests/CMakeLists.txt` as appropriate.
- `tests/CMakeLists.txt` compiles server `.cpp` files directly (the server is not a library).
  A new server source used by tests must be added to **both** `server/CMakeLists.txt` and
  `tests/CMakeLists.txt`.
- `common/networking/`, `common/queue.h` and `common/thread.h` are cátedra-provided. Do not
  modify or reformat them; the lint config excludes them.

## Runtime and config

- Server: `./build/taller_server <port>`, then type `q` to stop. `SIGINT` and `SIGTERM` also
  shut down and save. Run from the repo root or from `build/`.
- Config is read from `config/game.toml` relative to the working directory. CMake copies the
  source config into `build/config/` only at configure time; re-run CMake (or run from the
  repo root) after editing it. Tests locate it via `tests/test_config.h`.
- Relevant keys: `[game] max_players` and `day_speed`, `[game.day_duration]`, `[player]`
  health/energy/weapon_damage, `[audio]` volumes, `[persistence] save_dir` (default `saves`,
  one `<CODIGO>.toml` per game).
- Persistence saves at day end and on shutdown; a saved game is loaded on demand by
  `JOIN_GAME`. `GameConfig` is held by const reference and must outlive
  `Lobby` / `GameLoop` / `GameWorld`.

## Tooling

- Format with `clang-format` (`.clang-format`). Enable the hook once with `make install-hooks`;
  do **not** run `pre-commit install` (it overwrites `.githooks/pre-commit`).
- CI (`.github/workflows/code-quality.yml`) runs on every push/PR: `clang-format --dry-run
  --Werror`, `cppcheck`, `cpplint`, a server+tests build with `ctest`, and a separate client+
  editor build with Qt.
- Most code uses the global namespace. Protocol commands are `GameOperation` bytes dispatched
  by `CommandFactoryBase`; adding an operation needs an enum value, a factory registration,
  a command class and a test.

## Current scope (status as of the 2026-11-17 audit)

- The editor and its map format exist but are **not integrated with the game**: `GameMap` is
  still hardcoded, `mapId` is metadata only, and there is no world listing/selection UI.
- Editor cells and server positions use different units (`TileGrid.h` says 1 unit = 1 tile;
  `MapLayout.h` / `NewWorld` use 1000 units = 62 cells). Define the conversion before wiring
  the map into the server.
- Missing from the client: game view/rendering, input, camera, HUD, audio, a real settings
  screen and an in-game exit button.
- The authoritative, item-by-item audit lives outside the repo (`auditoria_agus.md` on the
  Desktop) and is the source of truth for pending work.
