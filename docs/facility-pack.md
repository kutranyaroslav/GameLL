# Facility pack: demo map, random maps, characters, tiles

Original art drawn by scripts, so the game can be played without any art that is
missing from the repository. It comes with the facility pack PR.

## Playing it

- Main menu > **Карта** > **DEMO**, then **Новая игра**. Or `GameLL --map DEMO`.
- Main menu > **Карта** > **Случайная**: a new random facility every game. Or
  `GameLL --map RANDOM --seed 1234`: the same seed gives the same map.
- Press **K** for the test kit, or pick up the weapons, ammunition and grenades
  lying around (E).

## The demo map

`Assets/maps/DEMO.map`: a security office, a corridor, a ward and a storeroom lit
by red emergency lamps, with Corrupted, Husks, med kits, weapons, ammunition and
grenades. It is drawn as text at the top of `tools/generate_demo_map.py`, one
character per tile (the legend is in the script); edit the text and run:

```bash
python3 tools/generate_demo_map.py
```

## Random maps

`src/MapGenerator.cpp` builds a facility from the same tiles each time a game
starts on **RANDOM**:

1. The map is split in two again and again (binary space partitioning) until the
   pieces are small; each piece gets a room.
2. Rooms are joined by L-shaped corridors three tiles wide, wide enough for the
   player's three-tile-tall collision box.
3. Each room is a ward, office, storeroom or locker room, which decides its floor
   and its props (stretchers, desks, terminals, crates, barrels, lockers, shelves).
   Props stand along the top and bottom walls, never in front of an opening.
4. Decals (blood, papers, debris, cables) are scattered on the floors.
5. The player starts in the first room with a grenade. Every other room gets a
   lamp, one or two Corrupted and some loot; the room farthest from the start
   holds a Husk.

The result is written to `Assets/maps/RANDOM.map` (ignored by git), an ordinary map
that the level editor can open. A test generates maps from several seeds and
checks that every tile and entity exists and that everything can be reached from
the start.

## Characters

Low-poly and flat-shaded: every body part is a small lit box, reduced to crisp
pixels with an ink outline, in eight directions.

- **Operative**, the player: a pale-haired android in a long olive greatcoat with a
  red armband and a sidearm. Idle, run, strafe, aim, walk while aiming, shoot,
  crouch, crouch-shoot, melee, reload, hurt and death.
- **Corrupted**: an android of the same make, its uniform faded, red growth over
  half the face, the chest and one arm, which ends in a claw. Twitching idle,
  dragging shamble, claw lunge, taunt, hurt, death and getting up.
- **Husk**: a big masked guard unit with two red lenses, pauldrons and a ruptured
  chest; slow and stomping, with a two-handed overhead smash.

The map finds the player by its Type component (`Component 12 0`), not by the name
`PLAYER`, so the Operative and the original player can live side by side.

## Tiles

**FacilityTiles** (`Assets/Tilemaps/Facility/FacilityTiles.png`, `nav/FacilityTiles.cfg`):
32 tiles of concrete, steel and tiled floors, decals, pale two-tone walls with a red
stripe (lamps, vents, sector plates, pipes, screens) and solid props.

## Changing the art

| Script | Writes |
|---|---|
| `tools/generate_characters.py` | The character sprite sheets, their `.sheet` files and `textures.cfg` entries |
| `tools/generate_facility_tiles.py` | The tileset image and `nav/FacilityTiles.cfg` |
| `tools/generate_demo_map.py` | `DEMO.map` and the lamp entities |

All of them are deterministic: edit and run again. A sprite sheet whose texture
stores a clip's direction rows rotated can say so with `RowShift <clip> <rows>`;
sheets that set none keep the old rule (the `Targeting_Run` rows rotated by two),
which the original player art relies on.
