# GameLL — project brief

What this is, where it stands, and who does what. Read this before planning work.
Anything marked TODO is for the maintainers to fill in — do not invent an answer
to it, ask instead.

## What we are building

A 2D top-down game and the engine under it, written from scratch in C++17 on
SFML 2.6.1, Windows only. The engine is the point as much as the game: an
entity-component-system, a state stack, a tile map with elevation layers, and an
in-game map editor (`dev/State_Developement`) used to build the levels.

TODO (maintainers): the game itself — genre, setting, the experience a player
should have, and what counts as a first playable milestone.

## Where it stands

Working today: ECS with components and systems for position, movement, collision,
sprite animation, state, sound, lighting, particles, interaction, inventory and
items, weapons, health, and NPCs. Tile maps with tilesets, materials, and a map
editor. A GoogleTest suite under `GameLL/tests/Unit`.

Known weak spots, in rough order of how much they cost:

- Memory ownership is raw `new`/`delete` throughout; no smart pointers.
- Several latent crashes of the same shape: a member read before anything
  assigns it, guarded by a check that reads the uninitialised value.
- Frame cost lives in full-screen render passes. The bloom chain alone cost
  ~25 fps on a VM until it was cut back.
- No CI: nothing builds or runs the tests except a person.

TODO (maintainers): which of these to fix, and in what order.

## Who does what

- **Yaroslav (@kutranyaroslav)** — author and maintainer, owns `main`, reviews
  and merges.
- **Bohdan (@bpidlisnyy)** — contributor, works in a fork and opens pull requests.

## Where things live

```
GameLL.sln                  Visual Studio 2022 solution (x64 only)
GameLL/CMakeLists.txt       CMake build, used by CLion
GameLL/src/                 engine: C_* components, S_* systems, State_*, Map/World, GUI_*
GameLL/src/dev/             the in-game map editor and error log
GameLL/src/Materials/       material definitions and .material files
GameLL/tests/Unit/          GoogleTest suite
GameLL/Assets/              maps, sprites, sounds, entity and GUI definitions
GameLL/nav/                 tileset, texture, font, audio and key-binding configs
AGENTS.md                   instructions every AI agent reads before working
.agents/skills/             repeatable task recipes for agents
```
