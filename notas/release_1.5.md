# ShaolinMonks RPG 1.5 (draft)

## Fighters

- **Four-armed Kintaro can grab:** Kung Lao's grab attempt never connected on his body. He now reaches with his own grab move and then does the Versus throw (Kung Lao's paired throw).
- **Running grab** for fighters outside the Versus roster (Mileena, Jade, boss Ermac, both Goros, both Kintaros and Shao Kahn): run for about a second and press **R2** for Kung Lao's running grab, with its own animation and enemy reaction. Before, R2 while running did the standing grab.

## Stability

- A safety check keeps the grafted move lists from looping (one such loop froze the game while loading a new game with Jade); if it ever happens, the loop is cut and a warning is logged.

## Under the hood

- `scripts/ler_savestate.py` reads players, enemies, move lists, animations and memory areas from a debug save state.

## Known issues

- A head thrown by fighters outside the Versus roster lands close (with the monks it flies across the room).
- Some movies and cutscenes play with the wrong sound or no sound.
- The fight against Sub-Zero drops to ~35–45 frames/s.

## Everything else

Everything from [1.4](https://github.com/lagando/MKSM/releases/tag/v1.4).
