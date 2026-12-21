# GameLL

2D top-down game engine, C++17 on SFML 2.6.1 (static linking), Windows only.

`docs/PROJECT_BRIEF.md` says what we are building and where it stands; `docs/WORKING_AGREEMENT.md` says how we work and what a finished change looks like. Repeatable recipes live in `.agents/skills/`. Anything bigger than a small fix starts with a
spec in `specs/` — see `docs/SPEC_DRIVEN_DEVELOPMENT.md`.

## Build and test

- **Visual Studio 2022:** `GameLL.sln`, x64 Debug/Release only. SFML is expected at `C:\SFML-2.6.1`.
- **CLion / CMake:** `GameLL/CMakeLists.txt`. Targets: `GameLLCore` (all engine code), `GameLL` (the game),
  `GameLLUnitTests`. SFML path comes from the `SFML_ROOT` cache variable.
- **Tests:** GoogleTest, sources in `GameLL/tests/Unit/`. Build `GameLLUnitTests` and run it, or `ctest`.

Build and run the unit tests before reporting a change as done. If you cannot build, say so plainly
instead of describing the change as verified.

## The working-directory rule — read before touching any file path

`Utils::GetWorkingDirectory()` takes the executable's path, strips three path components, and appends
`GameLL\`. The executable must therefore sit exactly one directory below `GameLL/` (`GameLL/x64/Debug/`,
`GameLL/cmake-build-debug/`). Every asset path (`Assets/`, `nav/`, `src/Materials/`) resolves from there.

When something fails to load, check the working directory before changing any path string. Most
"missing asset" bugs in this project are the exe sitting at the wrong depth, not a wrong path.

## Architecture

- **ECS.** Entities are ids. `C_*` are components, `S_*` are systems. `EntityManagerNew` owns entities
  and the component factory; `SystemManager` owns systems. Systems communicate through the message bus
  (`Observer.h` / `MessageHandler`) and a per-entity event queue, not by calling each other.
- **States.** `StateManager` holds a stack of `State_*` (Intro, MainMenu, Game, Paused, and
  `dev/State_Developement`, the in-game map editor). States are created once and reused — `onCreate()`
  runs once, `Activate()` runs on every switch.
- **World/Map.** `Map` owns tiles and tilesets, `World` owns maps. Tiles live on elevation layers 0..5.
- **Rendering.** `S_Renderer` draws per elevation layer, `S_Lighting` builds a light map, `PostProcessor`
  applies bloom, `Window` owns the render textures.

## Adding a component or a system

Both are registered in several places. Miss one and the thing compiles but never runs.

**Component:** add to the `Component` enum and bump `N_COMPONENT_TYPES` in `ECS_Types.h`; add `C_X.h/.cpp`
deriving from `C_Base`; add `AddComponentType<C_X>(Component::X)` in the `EntityManagerNew` constructor;
add the component's line to the `.entity` files that should carry it.

**System:** add to the `System` enum in `ECS_Types.h`; add `S_X.h/.cpp` deriving from `S_Base`; set its
requirement `Bitmask` in its constructor; add `m_systems[System::X] = new S_X(this)` in the
`SystemManager` constructor; subscribe to the messages it needs.

## Data files are part of the code

`.entity`, `.char`, `.sheet`, `.map`, `.material`, `.sound`, `.style`, `.interface` and `nav/*.cfg` are
parsed by hand with `>>`, positionally, with almost no validation. A wrong field count or a missing value
fails silently or reads garbage rather than erroring.

A code change that expects new data needs the data file in the same commit, and vice versa. When a
`.material` names a sound, or a `.cfg` names a count, check that the file it points at actually exists.

## Traps that have already cost time here

- A pointer member that is never initialized but is guarded by `if (!m_x)` — the guard reads garbage and
  silently skips the assignment. This was the cause of a crash in `SystemManager::m_context`.
- `unsigned` parameters compared against `< 0`: always false, so the guard is dead (`Map::GetTile`).
- A loop counter that is decremented but not used in the loop body, so the search never moves
  (`S_Movement::GetTileFriction`, and the footstep material lookup in `S_Sound`).
- `std::filesystem::directory_iterator` on a directory that does not exist throws, and nothing catches it
  (`S_Sound.cpp`, `S_Interaction.cpp`, `World.cpp`). `dev/EntityQuickPicker.cpp` shows the right pattern:
  the `std::error_code` overload.
- MSVC leniency: missing `<algorithm>` or `<vector>` includes compile in Visual Studio and fail on any
  other toolchain. Do not add an include only where your compiler complains — add it where the symbol is used.
- System update order comes from iterating a `std::unordered_map`, so it is hash order, not the order in
  the `SystemManager` constructor. Do not rely on one system running before another.
- **Performance is about full-screen passes, not object count.** The bloom chain renders several
  full-screen render targets every frame; on a software or VM OpenGL that alone cost ~25 fps here. Count
  the full-screen passes a change adds before adding one, and prefer rendering bloom at reduced resolution.

## Conventions

Parameters are `i_`-prefixed, members `m_`-prefixed, components `C_`, systems `S_`, headers use
`#pragma once`. Indentation is mixed across the codebase — match the file you are editing rather than
reformatting it. Keep diffs minimal: do not reformat, rename or "tidy" code the task did not ask about.

Comments explain why, not what, and stay short.

## Code Review Rules

- Flag a pointer or scalar member that is read before anything assigns it, especially when a `if (!m_x)`
  guard decides whether the assignment happens.
- Flag comparisons of an `unsigned` value against `< 0`, and loops whose counter is not used in the body.
- Flag a code change that depends on a data file (`.material`, `.sound`, `nav/*.cfg`, `.entity`) without
  the matching change to that file, or that names an asset which does not exist in the repository.
- Flag a new full-screen render pass or render target, and say what it costs per frame.
- Flag a new `C_*` or `S_*` that is not registered everywhere the "Adding a component or a system"
  section lists.
