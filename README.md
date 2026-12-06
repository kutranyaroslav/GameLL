# GameLL

A top-down survival horror game set in the underground facilities of the Rankut
Corporation, written in C++17 on [SFML 2.6](https://www.sfml-dev.org/) with its
own entity-component engine, lighting, particles, post-processing and a built-in
level editor.

## Quick start

1. Install SFML 2.6.1 ([Windows](docs/building.md#windows), or
   `sudo apt install libsfml-dev` / `brew install sfml@2`).
2. Build the **release** preset. It loads and runs many times faster than a Debug
   build:

```bash
cd GameLL
```

```bash
cmake --preset release
```

```bash
cmake --build build-release --config RelWithDebInfo
```

3. Run `GameLL` from the build folder. Press **H** in a game for the controls, and **K**
   for a test kit (every weapon, ammunition and grenades) to try everything at once.

## Guides

| Guide | What is in it |
|---|---|
| [Building](docs/building.md) | Windows (Visual Studio, CLion), Linux, macOS, build presets, fast builds, troubleshooting |
| [Controls](docs/controls.md) | Default keys and gamepad buttons, the controls menu, `binding_config.cfg` |
| [Gameplay](docs/gameplay.md) | Weapons, grenades, image styles, settings and where they are saved |
| [Facility pack](docs/facility-pack.md) | The demo map, random maps, the Operative and enemies, the facility tiles, and the scripts that draw them |
| [Development](docs/development.md) | How the engine is organised, the data files, adding weapons and tilesets, tests, smoke runs, tools, CI |

## Default controls

| Action | Keyboard and mouse | Gamepad |
|---|---|---|
| Move | W A S D | Left stick |
| Aim | Hold right mouse, or T to toggle | RB |
| Fire (melee when not aiming) | Left mouse or F | X |
| Reload | R | Y |
| Throw a grenade | G or 4 | RS |
| Pistol / shotgun / SMG | 1 / 2 / 3 (or Q, mouse wheel) | LB |
| Crouch | Left Ctrl | B |
| Interact | E | A |
| Flashlight | L | Back |
| Controls overlay | H | |
| Test kit (all weapons, ammo, grenades) | K | |
| Fullscreen | Alt+Enter | |
| Pause / main menu | P / Esc | Start |

Change any of them in the main menu: **Настройки > Управление**. Pick the map in the
main menu's **Карта** row (including a new random facility every game).
