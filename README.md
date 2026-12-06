# GameLL

A top-down survival horror game set in the underground facilities of the Rankut
Corporation, written in C++17 on [SFML 2.6](https://www.sfml-dev.org/) with its
own entity-component engine, lighting, particles, post-processing and a built-in
level editor.

## Building

The game data (`nav/`, `Assets/`) lives in `GameLL/`. The executable finds it by
walking up from wherever it was built, so any build folder works; set
`GAMELL_ROOT` to the `GameLL` folder to point it elsewhere.

### Windows (Visual Studio or CLion)

1. Download [SFML 2.6.1](https://www.sfml-dev.org/download/sfml/2.6.1/) for Visual C++ 17 (64-bit)
   and extract it to `C:\SFML-2.6.1`, or pass `-DSFML_ROOT=<path>`.
2. Open the `GameLL` folder in CLion, or configure from a terminal:

```bash
cmake -S GameLL -B build -A x64
```

```bash
cmake --build build --config Debug
```

### Linux and macOS

Install SFML 2.6 (`sudo apt install libsfml-dev`, or `brew install sfml@2`), then:

```bash
cmake -S GameLL -B build -DCMAKE_BUILD_TYPE=Debug
```

```bash
cmake --build build -j
```

Add `-DGAMELL_SANITIZE=ON` to build with AddressSanitizer and UndefinedBehaviorSanitizer.

## Controls

| Action | Keyboard and mouse | Controller |
|---|---|---|
| Move | W A S D | Left stick (analog: tilt a little to walk slowly) |
| Fire, or melee when not aiming | Left mouse or F (hold for automatic weapons) | X |
| Aim | Hold right mouse, or T to toggle | RB (toggle) |
| Reload | R | Y |
| Throw a grenade | G (toward the reticle while aiming, ahead otherwise) | RS (click the right stick) |
| Switch weapon | Q, mouse wheel, or 1 / 2 / 3 | LB |
| Crouch (toggle) | Left Ctrl | B |
| Interact, pick up, open | E | A |
| Flashlight (on by default) | L | Back |
| Controls overlay | F1 | |
| Pause | P | Start |
| Main menu | Esc | B on the pause screen |
| Fullscreen | F5 | |

Menus work with the arrow keys and Enter, the mouse, or the controller's stick, A and B.

### Changing the controls

Every control is one line in `GameLL/nav/binding_config.cfg`: a binding name, then
`<event>:<input>`. Edit the input and restart the game; the F1 overlay shows the
keys actually bound.

```
Game_Reload KeyDown:R          # press R
Game_AimHold MouseDown:Right   # press the right mouse button
Game_AimRelease MouseUp:Right  # ...and release it
Pad_Reload PadDown:Y           # controller Y
```

- Events: `KeyDown`, `KeyUp`, `MouseDown`, `MouseUp`, `PadDown`, `PadUp`, `Wheel`,
  and `Key` / `Mouse` for "every frame while held". SFML's event numbers (for
  example `5:17`) still work.
- Keys: `A`-`Z`, `Num0`-`Num9`, `F1`-`F15`, `Space`, `Enter`, `Escape`, `Tab`,
  `Backspace`, `LCtrl`, `RCtrl`, `LShift`, `RShift`, `LAlt`, `RAlt`, `Up`, `Down`,
  `Left`, `Right`, `Numpad0`-`Numpad9` and more (`GameLL/src/InputNames.cpp`).
- Mouse buttons: `Left`, `Right`, `Middle`, `X1`, `X2`.
- Controller buttons (Xbox layout as SFML reports it): `A`, `B`, `X`, `Y`, `LB`,
  `RB`, `Back`, `Start`, `LS`, `RS`.

A line the game cannot read is reported in the log and skipped; the game still starts.

## Weapons

Aim first, then fire: shots need the aiming stance (hold right mouse or press T),
and attacking without aiming is a melee strike. While aiming, the reticle's gap
shows the real spread at that distance: it widens while you move and tightens when
you stand still. Shots stop at walls and closed doors, and the HUD in the bottom
right shows rounds in the magazine / ammunition left, with a bar for the magazine
or the reload.

| Weapon | How it works | Ammunition |
|---|---|---|
| **Пистолет** (pistol) | Semi-automatic: one shot per click, as fast as you click (about 3.5 a second). Accurate; 12 rounds. | Unlimited reserve |
| **Дробовик** (shotgun) | Seven pellets in a 16° cone. Devastating up close, weak past mid range. Slow pump action; 6 shells, 2.4 s reload. | Shotgun shells |
| **ПП** (SMG) | Fully automatic: hold fire. About 12 rounds a second; spread grows a lot while moving, so stop to shoot. 30 rounds. | 9mm rounds |
| **Граната** (frag grenade) | Thrown with G, not equipped: lands on the reticle (up to 260 units away), hops and stops, and explodes 2.2 s after the throw (its red light blinks faster as the fuse runs out). The blast reaches 110 units, strongest at the centre; walls give cover, and it hurts you too. | Each throw uses one grenade from the inventory (they stack to 6) |

- An empty magazine reloads by itself when you have ammunition; R reloads early
  (keeping the rounds you have). Without ammunition the gun clicks dry.
- Picking up a weapon equips it. Each weapon keeps its own magazine.
- Damage falls off with distance after part of the range (see `falloff_start`).
- The HUD shows how many grenades you carry above the weapon.

### Adding or tuning a weapon

1. Add the item to `GameLL/nav/Items.cfg` with the `Weapon` category (and an `Ammo`
   item for its ammunition, if it needs one).
2. Add a line to `GameLL/nav/Weapons.cfg` with the same id (`fire=throw` and the
   `Throwable` item category for grenade-like weapons). Every field (damage,
   range, falloff, fire rate, `fire=single` or `fire=auto`, pellets, spread, magazine,
   reload time, ammunition, tracer colour, recoil, flash, sounds) is explained at
   the top of that file.
3. Give it sounds in `GameLL/Assets/SoundsFiles` (or reuse the existing ones).

The content tests check that every weapon names real items and sound files.

### Muzzle position

Shots start where the gun is. Set it per entity in its `.entity` file on the weapon
component: `Component 14 <forward> <side> <height>`, in world units for an entity
aiming right (it turns with the aim). Without it the muzzle sits 16 units in front.

## Settings

Fullscreen, volume and frame synchronisation are changed in the main menu's
settings page and saved to `settings.cfg`:

- Windows: `%APPDATA%\GameLL\settings.cfg`
- Linux: `~/.config/GameLL/settings.cfg` (or `$XDG_CONFIG_HOME/GameLL`)
- macOS: `~/Library/Application Support/GameLL/settings.cfg`

The same file also accepts `frame_limit <fps>` (used while vertical sync is off),
`screen_shake 0` to turn off camera shake, `image_style 0`/`1`/`2` for the image
style (also in the settings menu) and `shadows 0` to stop walls blocking light. If the game stops on an error, the
details are appended to `crash.log` in the same folder.

## Tests

```bash
ctest --test-dir build --output-on-failure
```

- `tests/Unit` covers items, inventory, crafting, ballistics and light shadows,
  the weapon catalog, combat effects, binding parsing, settings, screen feedback,
  gamepad input and tile batching.
- `tests/Integration/WeaponFlowTests.cpp` covers firearms end to end: rounds, fire
  rate, reloading from inventory ammunition, dry fire, automatic fire, switching
  and hits.
- `tests/Integration/EcsFlowTests.cpp` drives the real systems and message bus
  without a window (state changes, healing, death, equipping).
- `tests/Integration/ContentTests.cpp` checks that every reference between data
  files points at something that exists. Files that are known to be missing
  from the repository are listed in `tests/Integration/known_missing.txt`.
- Rendering tests need a display; on Linux without one, run them under
  `xvfb-run`.

### Smoke runs

`GameLL --smoke "<steps>"` plays a scripted session and exits, printing frame
time statistics. Steps switch states (`game:300`), fire bindings
(`press:Player_Moveright:60`), hurt the player (`hurt:30:20`), aim at a world
position (`aim:400:700:10`), give items (`give:Shotgun:1:1`), print the player's
position, state and velocity (`where:1`) or save screenshots (`shot:menu.png:1`).
The scripts in `GameLL/tests/smoke` run in CI under Xvfb with the sanitizers on;
a script with a matching `.args` file gets those options too (`demo_map.args`
holds `--map DEMO`).

## Look

Three image styles, switched in Settings > Изображение (or `image_style` in
settings.cfg):

- **Ретро** (default, `2`): the world is rendered at about 270 pixel rows and
  scaled up with sharp pixels, in a cold, nearly monochrome palette where strong
  reds keep their colour, with ordered dithering, scanlines and a slight CRT bulge.
- **Реализм** (`1`): full resolution, desaturated and cool like the main menu's
  camera footage.
- **Классика** (`0`): the art's own colours.

In every style walls block light and cast shadows, the player carries a
flashlight that follows the aim, characters have soft contact shadows, and
gunfire and explosions light up their surroundings.

## Demo map

`GameLL --map DEMO` starts on `Assets/maps/DEMO.map`, a small facility wing built
only from art that is in the repository: a security office, a corridor, a ward
and a storeroom lit by red emergency lamps, with enemies and med kits.
Any map in `Assets/maps` can be started this way (`--map MAP1` is the default).

The characters are low-poly and flat-shaded: every body part is a small lit box,
reduced to crisp pixels with an ink outline, in the spirit of late-90s console 3D
seen from above.

- **Operative**, the player: a pale-haired android in a long olive greatcoat with
  a red armband and a sidearm. 14 animations (idle, run, strafe, aim, walk while
  aiming, shoot, crouch, crouch-shoot, melee, reload, hurt, death), 8 directions.
- **Corrupted**: an android of the same make, its uniform faded, red growth over
  half the face, the chest and one arm, which ends in a claw. Twitching idle,
  dragging shamble, claw lunge, taunt, hurt, death and getting up.
- **Husk**: a big masked guard unit with two red lenses, pauldrons and a ruptured
  chest; slow and stomping, with a two-handed overhead smash.
- **FacilityTiles**: 32 tiles: concrete, steel and tiled floors, decals (blood,
  papers, cables, arrows), pale two-tone walls with a red stripe (lamps, vents,
  sector plates, pipes, screens) and solid props (lockers, crates, barrels,
  terminals, desks, stretchers, shelves).

All of it is drawn by scripts (see Tools), so it can be changed by editing the
script and re-running it. The map is the player's by type, not by name: any
entity with `Component 12 0` (Type: Player) is the player, so `Operative` and
the original `PLAYER` can live side by side.

## Missing assets

Most sprite and tileset art, the zombie, note and spanner entities, and the
tileset configs are not in the repository yet (see `known_missing.txt`). The game
still runs without them: any missing texture is drawn as a dim checkerboard
placeholder and reported once in the log.

## Tools

- `python3 tools/sync_vcxproj.py` lists every source in `GameLL.vcxproj` after
  adding or removing files (CMake needs nothing).
- `python3 tools/generate_weapon_sounds.py` rebuilds the synthesised weapon and
  impact sounds; replace any `.wav` with a recording of the same name to upgrade it.
- `python3 tools/generate_characters.py` draws the Operative, Corrupted and Husk
  sprite sheets (a posed low-poly puppet per character, seen from 8 directions) and writes their `.sheet` files and `textures.cfg` entries.
- `python3 tools/generate_facility_tiles.py` draws the FacilityTiles tileset and
  its `nav/FacilityTiles.cfg`.
- `python3 tools/generate_demo_map.py` builds `DEMO.map` from the ASCII plan at the
  top of the script, and the lamp entities it uses.

A sprite sheet whose texture stores a clip's direction rows rotated can say so
with `RowShift <clip> <rows>`. Sheets that set none keep the old rule (the
`Targeting_Run` rows rotated by two), which the original player art relies on.

## Continuous integration

`.github/workflows/ci.yml` builds and tests every push and pull request on Linux
(GCC with sanitizers, unit tests and smoke runs under Xvfb) and on Windows
(MSVC with the static SFML 2.6.1 build).
