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

3. Run `GameLL` from the build folder. Press **F1** in a game for the controls.

## Guides

| Guide | What is in it |
|---|---|
| [Building](docs/building.md) | Windows (Visual Studio, CLion), Linux, macOS, build presets, fast builds, troubleshooting |
| [Controls](docs/controls.md) | Default keys and gamepad buttons, the controls menu, `binding_config.cfg` |
| [Gameplay](docs/gameplay.md) | Weapons, grenades, image styles, settings and where they are saved |
| [Development](docs/development.md) | How the engine is organised, the data files, adding weapons and tilesets, tests, smoke runs, tools, CI |

## Default controls

| Action | Keyboard and mouse | Gamepad |
|---|---|---|
| Move | W A S D | Left stick |
| Aim | Hold right mouse, or T to toggle | RB |
| Fire (melee when not aiming) | Left mouse or F | X |
| Reload | R | Y |
| Throw a grenade | G | RS |
| Switch weapon | Q, mouse wheel, 1 / 2 / 3 | LB |
| Crouch | Left Ctrl | B |
| Interact | E | A |
| Flashlight | L | Back |
| Controls overlay | F1 | |
| Pause / main menu | P / Esc | Start |

Change any of them in the main menu: **Настройки > Управление**.
