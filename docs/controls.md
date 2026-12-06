# Controls

## Default controls

| Action | Keyboard and mouse | Gamepad |
|---|---|---|
| Move | W A S D | Left stick (tilt a little to walk slowly) |
| Aim | Hold right mouse, or T to toggle | RB (toggle) |
| Fire, or melee when not aiming | Left mouse or F (hold for automatic weapons) | X |
| Reload | R | Y |
| Throw a grenade | G or 4 (toward the reticle while aiming, ahead otherwise) | RS (click the right stick) |
| Pistol / shotgun / SMG | 1 / 2 / 3 (the number keys above the letters) | |
| Next weapon | Q or mouse wheel | LB |
| Crouch (toggle) | Left Ctrl | B |
| Interact, pick up, open | E | A |
| Flashlight (on by default) | L | Back |
| Controls overlay | H | |
| Test kit: every weapon, ammunition and grenades | K | |
| Pause | P | Start |
| Main menu | Esc | B on the pause screen |
| Fullscreen | Alt+Enter | |

Menus work with the arrow keys and Enter, the mouse, or the gamepad's stick, A
and B. In a game, **H** shows the keys that are bound right now. No action uses the
function keys or the numpad.

When an action cannot happen, a line in the middle of the screen says why: no
grenades (and which key gives the test kit), or a weapon you do not carry yet.

## Changing controls in the game

Main menu > **Настройки** (Settings) > **Управление** (Controls). Press Esc during
a game to get to the main menu.

1. Pick a cell with the arrow keys, the stick or the mouse. The left column is the
   keyboard and mouse, the right column the gamepad (←/→ switches columns).
2. Press **Enter** or click the cell. It asks for the new input.
3. Press the new key or mouse button (left column), or gamepad button (right
   column). **Esc** cancels and keeps the old one.

- An input used by two actions is shown in red.
- **Сбросить по умолчанию** (Reset to defaults) puts every control back.
- Changes apply at once and are saved to `bindings.cfg` next to `settings.cfg`
  (see [Gameplay > Settings](gameplay.md#settings)). Delete that file to go back
  to the defaults. The game's own `nav/binding_config.cfg` is never changed.
- Moving with the gamepad always uses the left stick.

## Editing `binding_config.cfg` by hand

`GameLL/nav/binding_config.cfg` holds the default controls, one binding per line:
a binding name, then one or more `<event>:<input>`.

```
Game_Reload KeyDown:R          # press R
Game_AimHold MouseDown:Right   # press the right mouse button
Game_AimRelease MouseUp:Right  # ...and release it
Pad_Reload PadDown:Y           # gamepad Y
```

- **Events:** `KeyDown`, `KeyUp`, `MouseDown`, `MouseUp`, `PadDown`, `PadUp`,
  `Wheel`, and `Key` / `Mouse` for "every frame while held". SFML's event numbers
  (for example `5:17`) still work, and `bindings.cfg` uses them.
- **Keys:** `A`-`Z`, `Num0`-`Num9`, `F1`-`F15`, `Space`, `Enter`, `Escape`, `Tab`,
  `Backspace`, `LCtrl`, `RCtrl`, `LShift`, `RShift`, `LAlt`, `RAlt`, `Up`, `Down`,
  `Left`, `Right`, `Numpad0`-`Numpad9` and more (`GameLL/src/InputNames.cpp`).
- **Mouse buttons:** `Left`, `Right`, `Middle`, `X1`, `X2`.
- **Gamepad buttons** (Xbox layout as SFML reports it): `A`, `B`, `X`, `Y`, `LB`,
  `RB`, `Back`, `Start`, `LS`, `RS`.

A line the game cannot read is reported in the log and skipped; the game still
starts. Actions that come in pairs have two bindings, one for the press and one
for the release (`Player_Moveup` / `Player_StopMoveup`, `Game_Fire` /
`Game_FireStop`): change both together. The controls menu does that for you.
