# ShaolinMonks RPG 1.5 (draft)

## Fighters

- **Every fighter outside the Versus roster** now gets what eight of them got in 1.4: **R2** picks up heads, swords and other items and grabs, the thrown head aims at the nearest enemy, and **L1** finishes a dizzy boss. Before, only Mileena, Jade, boss Ermac, both Goros, both Kintaros and Shao Kahn had it.
- **L1 finisher** for fighters outside the Versus roster: the move was never being added (a wrong check), so L1 did nothing on a dizzy boss. It is added now.
- **The fighters that only walked** (Noob Saibot, Smoke, Raiden, Kabal, Sonya, the other Shang Tsung, Ermac from Versus, the two monks and the cut characters) now **fight with Kung Lao's basic attacks**: Square, Triangle and Circle with his combos. They get R2 too: item pickup and the grab.
- **L1 stays free** outside a fatality: Baraka Boss, Kitana Boss and Sub-Zero Boss had a move on L1 alone; it moved to R1 + Circle (Kitana Boss), a free R1 slot (Baraka Boss) or R2 + Circle (Sub-Zero Boss).
- **Boss Ermac and Johnny Cage Boss** pick up items and grab: they have item lists of their own, and the pickup was being skipped (boss Ermac never had it in 1.4).
- **Four-armed Kintaro can grab:** Kung Lao's grab attempt never connected on his body. He now reaches with his own grab move and then does the Versus throw (Kung Lao's paired throw).
- **Running grab** for every fighter outside the Versus roster: run for about half a second and press **R2** for Kung Lao's running grab, with its own animation and enemy reaction. Before, R2 while running did the standing grab.
- **Specials that R2 used to hide move to R1 + button**, in the slots each fighter leaves free: both Goros get their R2 + Square grab on R1 + Square too; Reptile Boss gets his R2 move on R1 + Square and his R1 move on R1 + Triangle; Johnny Cage Boss gets them on R1 + Triangle and R1 + Circle; Kitana Boss gets her R1 move on R1 + Triangle. R1 alone stays free.
- **R2 + button moves still work** on the bosses that have no free R1 slot (both Goros, Kano, Shang Tsung, Inferno Scorpion, Kintaro, Scorpion Boss, Sub-Zero Boss): on them the grab waits a moment. Tap R2 and it grabs when you let go; hold R2 and it grabs after 0.2 s; hold R2 and press a button right away for the special.
- **Boss Ermac's R1 + Square** (his old R2 move) never came out: plain Square won. Fixed.

## Stability

- Ko-op with the same fighter outside the Versus roster on both sides (two Kintaros, for example): both players share one move list, and each one re-adding its own pickup move looped the list. Fixed.
- A safety check keeps the grafted move lists from looping (one such loop froze the game while loading a new game with Jade); if it ever happens, the loop is cut and a warning is logged.

## Under the hood

- `scripts/ler_savestate.py` reads players, enemies, move lists, animations and memory areas from a debug save state.

## Known issues

- **Fatalities for everyone else:** when Kung Lao is not in the game, a fighter outside the Versus roster borrows his fatalities. With the fatality bar full, L1 opens FINISH HIM and his arrows work (tested with the four-armed Kintaro). Only one such player at a time; with Kung Lao playing, nobody else gets them.
- On the big fighters (both Goros, Kintaro, Shao Kahn), Kung Lao's grab attempt may miss their body, as it did on the four-armed Kintaro; not tested yet.
- A head thrown by fighters outside the Versus roster lands close (with the monks it flies across the room).
- Some movies and cutscenes play with the wrong sound or no sound.
- The fight against Sub-Zero drops to ~35–45 frames/s.

## Everything else

Everything from [1.4](https://github.com/lagando/MKSM/releases/tag/v1.4).
