# GameLL — project brief

What this is, where it stands, and who does what. Read this before planning work.
Anything marked TODO is for the maintainers to fill in — do not invent an answer
to it, ask instead.

## What we are building

A 2D top-down game and the engine under it, written from scratch in C++17 on
SFML 2.6.1, Windows only. The engine is the point as much as the game: an
entity-component-system, a state stack, a tile map with elevation layers, and an
in-game map editor (`dev/State_Developement`) used to build the levels.

The game is a top-down survival horror. What the repository already commits to:

- **Zombies as the enemy** (`Assets/Sounds/NPC/Zombies/`), handled by `S_NPC` with
  health and weapon systems behind them.
- **A ship or station setting** — the tileset is `ShipsBottom`, `ShipsTop`,
  `ShipsRight`, `ShipsLeft`, with walls, floors and columns.
- **Save rooms.** `InteractionType::SavePoint` exists and the save room has its own
  music (`SaveroomBg`), against a main menu theme that is literally named for
  suspense and tension.
- **Scarcity.** `WeaponDefault` carries 20 rounds, aid kits stack to 3, and
  `AidKit` / `AidKitBoost` are separate tiers.
- **Key items and notes drive progress.** A `Spanner` and a `Screwdriver` are key
  items; doors track whether they were opened with a key; notes carry text ids
  such as `maintenance_text`. That is a maintenance-puzzle spine, not a shooter's.
- **The verbs are horror verbs.** `EntityState` has aiming (`Targeting`,
  `Targeting_Run`), strafing, crouching, reloading, melee and gun attacks — not
  free-running twin-stick movement.
- **Interaction is the main loop beside combat:** doors, levers, terminals,
  elevators, examine, pick up, read.

This section is read out of the code and the assets, not from anyone's notes.
Correct anything that is wrong — it is what every agent will take as the goal.

Open questions for the maintainers:

1. What is the story, and where does the player start and finish in the first
   chapter?
2. What is the first playable milestone — which rooms, which enemies, which
   items, and what does the player have to do to finish it?
3. Is this aimed at a release, a portfolio piece, or an engine-learning project?
   It changes what "good enough" means for everything else.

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

Proposed order, for the maintainers to confirm or rearrange:

1. **Continuous integration.** Nothing but a person currently builds this or runs
   the tests, so a broken `main` is only found by whoever pulls next. A workflow
   that builds and runs `GameLLUnitTests` on every push makes every other item
   here safer to attempt. It needs SFML on the runner, so it is a day's work
   rather than an afternoon's.
2. **Sweep the uninitialised-member pattern.** It has produced at least one real
   crash and the same shape recurs. A pass over every constructor, initialising
   every member, is mechanical, low-risk, and closes a whole class of bug.
3. **Ownership, one subsystem at a time.** Raw `new`/`delete` throughout is the
   deepest problem, but a global rewrite would be unreviewable. Take one owner at
   a time — tiles, then systems, then GUI elements — behind the tests.
4. **A frame budget rule rather than a one-off fix.** The bloom chain has been cut
   back, but nothing stops the next full-screen pass. Decide a budget, and make
   adding a pass a decision rather than a detail.

What is deliberately not on this list: reformatting the codebase, renaming for
consistency, and replacing the hand-written parsers. Each is defensible and none
of them makes the game better this month.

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
