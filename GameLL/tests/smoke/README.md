# Smoke scripts

Each file is one `--smoke` script for the game executable: comma-separated steps,
each held for a number of frames.

- `<state>:<frames>` switches to `menu`, `game`, `paused`, `developement` or `examine`.
- `press:<binding>:<frames>` fires a binding from `nav/binding_config.cfg` once.
- `hurt:<damage>:<frames>` damages the player, as an enemy hit would.
- `shot:<file.png>:<frames>` saves a screenshot of the next frame.
- `aim:<x>:<y>:<frames>` moves the mouse over a world position.
- `give:<item>:<amount>:<frames>` adds Items.cfg items to the inventory.

The run prints frame time statistics when it finishes.

The game closes after the last step; a crash or sanitizer error fails the run.

```bash
GameLL --smoke "$(cat tests/smoke/gameplay.txt)"
```

On a machine without a display or sound card (CI):

```bash
xvfb-run -a env ALSOFT_DRIVERS=null ./build/GameLL --smoke "$(cat GameLL/tests/smoke/gameplay.txt)"
```
