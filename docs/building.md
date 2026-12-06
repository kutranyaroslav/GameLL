# Building GameLL

The game data (`nav/`, `Assets/`) lives in the `GameLL/` folder. The executable
finds it by walking up from wherever it was built, so any build folder works. Set
the `GAMELL_ROOT` environment variable to the `GameLL` folder to point it
elsewhere.

## Release or Debug?

**Build Release to play, Debug only to step through code.** On Windows a Debug
build links SFML's debug libraries, which decode images many times slower, so
loading a map with the full art takes much longer. Release also runs the game
itself several times faster.

`GameLL/CMakePresets.json` has three presets:

| Preset | Build type | Tests | Folder |
|---|---|---|---|
| `release` | RelWithDebInfo (optimised, still debuggable) | off | `GameLL/build-release` |
| `debug` | Debug | on | `GameLL/build-debug` |
| `tests` | RelWithDebInfo | on | `GameLL/build-tests` |

CLion and Visual Studio list these presets themselves; pick **release** to play.

## Windows

1. Download [SFML 2.6.1](https://www.sfml-dev.org/download/sfml/2.6.1/) for
   Visual C++ 17 (2022), 64-bit, and extract it to `C:\SFML-2.6.1`. Another
   folder works with `-DSFML_ROOT=<folder>`.
2. Choose one of the options below.

### CLion

Open the `GameLL` folder. In **Settings > Build, Execution, Deployment > CMake**,
enable the `release` preset (and `debug` if you want one), then pick it in the
toolbar and run `GameLL`.

### Visual Studio 2022

Either open the `GameLL` folder (Visual Studio reads the CMake presets), or open
`GameLL.sln` (the classic project, kept in step with the sources by
`tools/sync_vcxproj.py`). In both cases switch the configuration to **Release**
to play.

### Command line

```bash
cd GameLL
```

```bash
cmake --preset release
```

```bash
cmake --build build-release --config RelWithDebInfo
```

## Linux and macOS

Install SFML 2.6 (`sudo apt install libsfml-dev`, or `brew install sfml@2`), then:

```bash
cd GameLL
```

```bash
cmake --preset release
```

```bash
cmake --build build-release -j
```

Add `-DGAMELL_SANITIZE=ON` to a debug configuration to build with
AddressSanitizer and UndefinedBehaviorSanitizer.

## Faster builds

- Use the `release` preset for playing: it skips the tests, so googletest is
  neither downloaded nor built. `-DGAMELL_BUILD_TESTS=OFF` does the same for any
  configuration.
- Visual Studio compiles the files of a project in parallel (`/MP` in CMake,
  `MultiProcessorCompilation` in `GameLL.vcxproj`).
- On Linux and macOS, build with `-j` (all cores).
- Build only the target you need: `cmake --build <folder> --target GameLL`.

## Troubleshooting

| Problem | Fix |
|---|---|
| Loading takes very long | You are probably running a Debug build. Build the `release` preset. The log line `Loaded MAP1 in N ms` shows the map's loading time. |
| `Cannot open include file: 'SFML/...'` | SFML is not in `C:\SFML-2.6.1`; pass `-DSFML_ROOT=<folder>`. |
| Missing textures show as a purple checkerboard | That art is not in the repository yet (see `GameLL/tests/Integration/known_missing.txt`); the game still runs. |
| No sound under Linux in a container | Set `ALSOFT_DRIVERS=null` to silence OpenAL's errors. |
| The game stops with an error message | The details are in `crash.log` next to `settings.cfg` (see [Gameplay](gameplay.md#settings)). |
