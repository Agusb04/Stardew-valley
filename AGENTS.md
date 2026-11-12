#AGENTS.md

C++ 20 multiplayer farming / dungeon game(Stardew - like).Client - server over sockets;
game logic lives in `server / model`.Comments, config,
        and most docs are in Spanish.

                                ##Build &test

                                - Requires CMake >=
                        3.24 and
                a C++ 20 compiler.CMake fetches `tomlplusplus` and GoogleTest;
SDL2 / SDL2pp are fetched only when client / editor are enabled.- `make compile -
        debug` — configure +
        build Debug(reuses `build /`; currently configured with client / editor OFF).- `make run
        - tests` — build then run `./ build / taller_tests`.-
        Single test: `./ build /
                taller_tests-- gtest_filter = 'FarmTickTest.*'`.- All tests via CTest: `ctest-- test
      - dir build-- output
      - on
      - failure` (currently 186 discovered tests).-
        Avoid `make all` unless a clean build is required: it deletes `build /` and re -
        downloads dependencies.- Fresh configure: `cmake - S.- B build
      - DCMAKE_BUILD_TYPE = Debug - DTALLER_EDITOR = OFF - DTALLER_CLIENT =
                                                             OFF`. `editor
                                                             / main.cpp` includes a missing `common
                                                             / foo.h`,
                               so the default `TALLER_EDITOR = ON` fails;
client / editor are stubs and enabling them also triggers a slow SDL fetch.-
        Warnings are errors by default(`TALLER_MAKE_WARNINGS_AS_ERRORS = ON`)
                .

        ##Layout and CMake gotchas

        - `common /` → static lib `taller_common`,
        linked by server and tests.Contains config, command factories, constants, items, protocol,
        DTOs / snapshots.- `server /` → executable `taller_server`;
`server / model /` is game logic, `server / network /` is sockets / threads, `server / lobby /` manages games
                                                                                                      .- `client /` and `editor /` are empty stubs
                                                                                                                                         .-
                                                                                     Source lists are explicit in
                                                                                             each `CMakeLists
                                                                                                     .txt`;
new files are not picked up automatically. Add new `.cpp`/headers to `common/CMakeLists.txt` or `server/CMakeLists.txt`. Add new test files to `tests/CMakeLists.txt`.
- `tests/CMakeLists.txt` compiles server `.cpp` files directly (server is not a library). A new server source used by tests must be added to **both** `server/CMakeLists.txt` and `tests/CMakeLists.txt`.
- `common/networking/`, `common/queue.h`, and `common/thread.h` are cátedra-provided. Do not modify or reformat them;
lint configs exclude them.

        ##Runtime and config

        - Server: `./ build / taller_server<port>`,
        then type `q` to stop.Run from the repo root or
                from `build /`.- Config is read from `config /
                                         game.toml` relative to the working directory.CMake copies
                                                 the source config to `build /
                                         config /` only at configure time;
re -
        run CMake(or run from the repo root) after editing it.Tests locate it via `tests
                / test_config.h`.- `GameConfig` is held by const reference and must
                                           outlive `Lobby`/`GameLoop`/`GameWorld`.

                                                                      ##Tooling

        - Format with `clang - format` (`.clang - format`).Activate the hook once with `make install
        - hooks`;
do
    **not **run `pre - commit install` (it overwrites `.githooks / pre - commit`).- CI(`.github / workflows / code - quality.yml`) enforces on every push / PR: `clang - format-- dry - run-- Werror`, `cppcheck`,
            and `cpplint-- filter = -legal / copyright,
                           -whitespace / line_length`.-
                                   Most code uses the global namespace.Protocol commands
                                           are `GameOperation` bytes dispatched
                                                   by `CommandFactoryBase`;
a new operation needs an enum value, factory registration, command class,
        and a test.- `AGENTS.md` is listed in `.gitignore`;
it is a local instruction file and will not show as untracked.
