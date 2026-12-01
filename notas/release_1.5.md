# ShaolinMonks RPG 1.5 (draft)

## Fighters

- **Every fighter outside the Versus roster** now gets what eight of them got in 1.4: **R2** picks up heads, swords and other items and grabs, the thrown head aims at the nearest enemy, and **L1** finishes a dizzy boss. Before, only Mileena, Jade, boss Ermac, both Goros, both Kintaros and Shao Kahn had it.
- **L1 finisher** for fighters outside the Versus roster: the move was never being added (a wrong check), so L1 did nothing on a dizzy boss. It is added now.
- The fighters that only walked (Noob Saibot, Smoke, Raiden, Kabal, Sonya and others) get R2 too: item pickup and the grab.
- **Boss Ermac and Johnny Cage Boss** pick up items and grab: they have item lists of their own, and the pickup was being skipped (boss Ermac never had it in 1.4).
- **Four-armed Kintaro can grab:** Kung Lao's grab attempt never connected on his body. He now reaches with his own grab move and then does the Versus throw (Kung Lao's paired throw).
- **Running grab** for fighters outside the Versus roster (Mileena, Jade, boss Ermac, both Goros, both Kintaros and Shao Kahn): run for about a second and press **R2** for Kung Lao's running grab, with its own animation and enemy reaction. Before, R2 while running did the standing grab.

## Stability

- Ko-op with the same fighter outside the Versus roster on both sides (two Kintaros, for example): both players share one move list, and each one re-adding its own pickup move looped the list. Fixed.
- A safety check keeps the grafted move lists from looping (one such loop froze the game while loading a new game with Jade); if it ever happens, the loop is cut and a warning is logged.

## Under the hood

- `scripts/ler_savestate.py` reads players, enemies, move lists, animations and memory areas from a debug save state.

## Known issues

- Bosses with **R2 + button** moves (both Goros, Kano, Shang Tsung, Inferno Scorpion, Kintaro, Scorpion Boss, Sub-Zero Boss): R2 now grabs, so those moves only come out for enemies. Their **R1 + button** moves work as before.
- A head thrown by fighters outside the Versus roster lands close (with the monks it flies across the room).
- Some movies and cutscenes play with the wrong sound or no sound.
- The fight against Sub-Zero drops to ~35–45 frames/s.

## Everything else

Everything from [1.4](https://github.com/lagando/MKSM/releases/tag/v1.4).
