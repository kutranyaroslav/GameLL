# Gameplay

## Trying every feature

- **K** gives a test kit: the pistol, shotgun and SMG, 24 shells, 90 rounds of 9mm
  and 6 grenades. Then 1 / 2 / 3 switch weapons and G or 4 throws a grenade.
- Weapons, ammunition and grenades also lie on the floor as pickups (a small icon
  with a faint glow): walk up to one and press E (gamepad A).
- The main menu's **Карта** row picks the map the next new game starts on: every
  map in `Assets/maps`, and **Случайная** (random), a new facility each game
  (needs the facility pack). From the command line: `GameLL --map DEMO`,
  `GameLL --map RANDOM --seed 1234` (the same seed gives the same map).

## Weapons

Aim first, then fire: shots need the aiming stance (hold right mouse or press T),
and attacking without aiming is a melee strike. While aiming, the gap in the
reticle shows the real spread at that distance: it widens while you move and
tightens when you stand still. Shots stop at walls and closed doors. The HUD in
the bottom right shows rounds in the magazine / ammunition left, with a bar for
the magazine or the reload.

| Weapon | How it works | Ammunition |
|---|---|---|
| **Пистолет** (pistol) | Semi-automatic: one shot per click, as fast as you click (about 3.5 a second). Accurate; 12 rounds. | Unlimited reserve |
| **Дробовик** (shotgun) | Seven pellets in a 16° cone. Devastating up close, weak past mid range. Slow pump action; 6 shells, 2.4 s reload. | Shotgun shells |
| **ПП** (SMG) | Fully automatic: hold fire. About 12 rounds a second; the spread grows a lot while moving, so stop to shoot. 30 rounds. | 9mm rounds |
| **Граната** (frag grenade) | Thrown with G or 4, not equipped: lands on the reticle (up to 260 units away), bounces and stops, and explodes 2.2 s after the throw (its red light blinks faster as the fuse runs out). The blast reaches 110 units and is strongest at the centre; walls give cover, and it hurts you too. | One grenade from the inventory per throw (they stack to 6) |

- An empty magazine reloads by itself when you have ammunition. R reloads early,
  keeping the rounds you have. Without ammunition the gun clicks dry.
- Picking up a weapon equips it. Each weapon keeps its own magazine.
- Damage falls off with distance after part of the range.
- The HUD shows how many grenades you carry, above the weapon.

How to add or tune a weapon: [Development > Weapons](development.md#weapons).

## Image styles

Settings > **Изображение** (or `image_style` in `settings.cfg`):

- **Ретро** (default, `2`): the world is drawn at about 270 pixel rows and scaled
  up with sharp pixels, in a cold, nearly monochrome palette where strong reds
  keep their colour, with ordered dithering, scanlines and a slight CRT bulge.
- **Реализм** (`1`): full resolution, desaturated and cool like the main menu's
  camera footage.
- **Классика** (`0`): the art's own colours.

In every style walls block light and cast shadows, the player carries a
flashlight that follows the aim, characters have soft contact shadows, and
gunfire and explosions light up their surroundings.

## Settings

Fullscreen, volume, frame synchronisation, image style and controls are changed
in the main menu's settings page and saved in a folder of your own:

| System | Folder |
|---|---|
| Windows | `%APPDATA%\GameLL\` |
| Linux | `~/.config/GameLL/` (or `$XDG_CONFIG_HOME/GameLL/`) |
| macOS | `~/Library/Application Support/GameLL/` |

- `settings.cfg`: one `key value` per line. Besides what the menu sets
  (`fullscreen`, `volume`, `vsync`, `image_style`), it accepts
  `frame_limit <fps>` (used while vertical sync is off), `screen_shake 0` to turn
  off camera shake, and `shadows 0` to stop walls blocking light.
- `bindings.cfg`: the controls you changed in the controls menu.
- `crash.log`: if the game stops on an error, the details are added here.

Delete a file to go back to its defaults.
