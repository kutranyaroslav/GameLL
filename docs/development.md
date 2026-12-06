# Development

## How the code is organised

Everything is in `GameLL/src`. CMake builds all of it except `main.cpp` into the
static library `GameLLCore`, which the game and the tests both link.

| Part | Files | What it does |
|---|---|---|
| Game loop | `Game`, `main.cpp` | Window, fixed sub-stepped update, render passes, smoke runs |
| States | `StateManager`, `State_*` | Intro, main menu, game, pause, examine, field terminal, level editor (`src/dev`) |
| Input | `EventManager`, `InputNames`, `Gamepad` | Bindings from `nav/binding_config.cfg`, player overrides, readable key names |
| Entities | `EntityManagerNew`, `C_*` | Entities are bitmasks of components loaded from `Assets/Entities/*.entity` |
| Systems | `SystemManager`, `S_*` | Renderer, Movement, Collision, Control, State, SheetAnimation, Sound, Lighting, Particles, Interaction, Health, Weapon, NPC |
| Messages | `Observer`, `EntityMessages` | Systems talk through a message bus (`Attack_Finished`, `Switch_State`, `Dead`, ...) |
| World | `World`, `Map`, `TileBatch` | Maps from `Assets/maps/*.map`, tilesets, tiles batched into one draw |
| Rendering | `Window`, `SpriteSheet`, `Anim_*`, `S_Lighting` | Scene render target, light map, bloom, the composite shader (`Assets/Shaders`) |
| Combat | `WeaponCatalog`, `Ballistics`, `CombatEffects`, `Throwables` | Weapon data, shot tracing through tiles, tracers and impacts, grenades |
| GUI | `GUI_*` | Interfaces from `Assets/GUI/Interfaces/*.interface` |
| Resources | `ResourceManager`, `TextureManager`, `FontManager`, `SoundManager` | Load by name from `nav/*.cfg`, reference counted |

Coordinates are world units; a tile is 32 units (`Sheet::Tile_Size`) and a map has
6 layers.

## Data files

| File | Holds |
|---|---|
| `nav/textures.cfg`, `fonts.cfg`, `audios.cfg`, `shaders.cfg` | `Name /path/to/file` for every resource |
| `nav/binding_config.cfg` | Default controls (see [Controls](controls.md#editing-binding_configcfg-by-hand)) |
| `nav/Items.cfg`, `Recepies.cfg` | Inventory items and crafting recipes |
| `nav/Weapons.cfg` | Weapon stats, one line per weapon |
| `nav/<Tileset>.cfg` | Tiles of a tileset: id, row, name, friction, deadly, solid, material |
| `Assets/Entities/*.entity` | Components of each entity (`Component <id> <values>`) |
| `Assets/SpriteSheets/*.sheet` | Frame size, scale, animations and the texture for each state |
| `Assets/maps/*.map` | Map size, entities and tiles (`TILE <tileset> <id> <row> <x> <y> <layer> <solid>`) |
| `Assets/SoundsFiles/*.sound` | Sound variants, volume, pitch and its random variance |

A map saves itself when it is unloaded (the editor relies on that). Tiles are
written sorted by layer, row and column, and an unchanged map is not rewritten.

## Weapons

1. Add the item to `nav/Items.cfg` with the `Weapon` category (and an `Ammo` item
   for its ammunition, if it needs one).
2. Add a line to `nav/Weapons.cfg` with the same id. Every field (damage, range,
   falloff, fire rate, `fire=single`/`auto`/`throw`, pellets, spread, magazine,
   reload, ammunition, tracer colour, recoil, flash, sounds, and for thrown weapons
   fuse, blast radius and throw range) is explained at the top of that file.
   Grenade-like weapons also need the `Throwable` item category.
3. Give it sounds in `Assets/SoundsFiles`, or reuse the existing ones.

The content tests check that every weapon names real items and sound files.

**Muzzle position.** Shots start where the gun is. Set it per entity on the
weapon component: `Component 14 <forward> <side> <height>`, in world units for an
entity aiming right (it turns with the aim). Without it the muzzle sits 16 units
in front.

## Tilesets

Built-in tilesets are listed once, in `BuiltInTilesets` in `src/World.cpp`: a
name, its `nav/<config>.cfg` and its texture name in `nav/textures.cfg`. A game
loads only the tilesets its map uses (plus the ones marked as gameplay defaults);
the level editor loads them all. Before a map loads, the images it needs are
decoded on all cores.

## Tests

From the `GameLL` folder:

```bash
cmake --preset tests
```

```bash
cmake --build build-tests -j
```

```bash
ctest --test-dir build-tests --output-on-failure
```

- `tests/Unit` (label `unit`): items, inventory, crafting, ballistics and light
  shadows, the weapon catalog, combat effects, binding parsing and rebinding,
  settings, screen feedback, gamepad input, tile batching.
- `tests/Integration` (label `integration`):
  - `WeaponFlowTests.cpp`: firearms end to end (rounds, fire rate, reloading from
    inventory ammunition, dry fire, automatic fire, switching, hits, grenades).
  - `EcsFlowTests.cpp` and `DeadStateTest.cpp`: the real systems and message bus
    without a window (state changes, healing, death, equipping).
  - `ContentTests.cpp`: every reference between data files points at something
    that exists. Files known to be missing from the repository are listed in
    `known_missing.txt`; remove a line when its file is added.
- Rendering tests need a display; on Linux without one, run them under
  `xvfb-run`.

### Smoke runs

`GameLL --smoke "<steps>"` plays a scripted session and closes, printing frame
time statistics. The scripts in `GameLL/tests/smoke` run in CI under Xvfb with
the sanitizers on; `GameLL/tests/smoke/README.md` lists every step. For example:

```bash
GameLL --smoke "game:120,press:Player_Moveright:60,hurt:30:20,shot:after.png:1"
```

A crash, a sanitizer error, or the game closing before the last step (exit code
3) fails the run. A script with a matching `.args` file gets those command-line
options (for example `--map DEMO`).

## Tools

- `python3 tools/sync_vcxproj.py`: lists every source in `GameLL.vcxproj` after
  adding or removing files (CMake needs nothing). A content test fails when the
  project falls behind.
- `python3 tools/generate_weapon_sounds.py`: rebuilds the synthesised weapon and
  impact sounds. Replace any `.wav` with a recording of the same name to upgrade it.
- The facility pack's art scripts are described in [Facility pack](facility-pack.md#changing-the-art).

## Continuous integration

- `.github/workflows/ci.yml`: Linux (GCC with AddressSanitizer and
  UndefinedBehaviorSanitizer, all tests, smoke runs under Xvfb) and Windows
  (MSVC with the static SFML 2.6.1 build).
- `.github/workflows/tests.yml`: Windows build of the unit and integration tests.

## Missing assets

Most sprite and tileset art, the zombie, note and spanner entities, and most
tileset configs are not in the repository yet. The game still runs without them:
a missing texture is drawn as a dim checkerboard placeholder and reported once in
the log.
