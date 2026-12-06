# ShaolinMonks RPG 1.5 (draft)

## Story

- **The whole story has been beaten in the recompilation:** all 28 stages, to the Ending, with Johnny Cage at 100% (player test, 2026-12-03). The Warrior Shrine works too.

## Warrior Shrine

- **Statue fights:** talk to a statue three times and it releases enemies. Liu Kang's statue brings Shao Kahn; Raiden's brings Johnny Cage, Jax and Sub-Zero together; Sonya's (talk to it from on top of the stone next to it) brings three Jax; Goro's brings three Shokan warriors (Goro himself doesn't fit in the room's model memory); Kano's and Johnny Cage's bring their enemy versions. The enemies appear around you. The third time, the statue says a fight line that mentions Lagando, which you can change in `mksm.ini` (`FRASE_LIU`, `FRASE_GORO`, `FRASE_KANO`, `FRASE_CAGE`, `FRASE_RAIDEN`, `FRASE_SONYA`; `\n` breaks the line, `0` keeps the game's text). After the fight, the room's own models come back. The statues keep responding after the secret Ermac fight too. Right after the Ermac fight, in the same visit, the statue boss doesn't show up yet: leave and come back.

## Fighters

- **Every fighter outside the Versus roster** now gets what eight of them got in 1.4: **R2** picks up heads, swords and other items and grabs, and the thrown head aims at the nearest enemy. Before, only Mileena, Jade, boss Ermac, both Goros, both Kintaros and Shao Kahn had it.
- **Fatalities for fighters outside the Versus roster:** when Kung Lao is not in the game, they borrow his fatalities (in Ko-op both of them, one at a time: L1 hands them to whoever presses it). As in the game, it unlocks with the Fatality coin; with the bar full, **L1** next to an enemy opens FINISH HIM, Kung Lao's arrows show up and his fatality plays on your fighter (tested with the four-armed Kintaro on an Oni). With Kung Lao playing, nobody else gets them; like in the original game, there are no fatalities in boss fights. The L1 move behind it was never being added in 1.4 (a wrong check). His two **Multalities** come along (after the Multality coin, with the full bar: ↑→↓←△ and ←→→←△; tested on Jade, where they kill the enemies around).
- **The fighters that only walked** (Noob Saibot, Smoke, Raiden, Kabal, Sonya, the other Shang Tsung, Ermac from Versus, the two monks and the cut characters) now **fight with Kung Lao's moves**: Square, Triangle and Circle with his combos, and his specials on R1 + Square, Triangle and Circle (they level up with the shop, like the monks'). They get R2 too: item pickup and the grab.
- **Moves from any fighter:** a line in `mksm.ini` such as `GOLPE_72_R1Q=0_R1Q` gives one fighter another fighter's move (here Raiden's R1 + Square becomes Liu Kang's fireball); a donor that is not in the game is loaded in the background as a hidden 4th player, one per room. Moves borrowed from Versus fighters hit; enemy moves borrowed this way don't hit yet. Built in: R1 + Circle of the fighters without moves of their own is Liu Kang's fireball (instead of Kung Lao's spin, which looked off on some bodies). To turn a built-in swap off, set it to `0` (`GOLPE_75_R1T=0`); an empty value only works on Linux, because `Jogar.bat` drops empty variables.
- **L1 stays free** outside a fatality: Baraka Boss, Kitana Boss and Sub-Zero Boss had a move on L1 alone; it moved to R1 + Circle (Kitana Boss), R2 + Square (Baraka Boss) or R2 + Circle (Sub-Zero Boss).
- **Boss Ermac and Johnny Cage Boss** pick up items and grab: they have item lists of their own, and the pickup was being skipped (boss Ermac never had it in 1.4).
- **The grab works on the big fighters** (both Goros, both Kintaros and Shao Kahn; Shao Kahn also gets past the throw gate).
- **Four-armed Kintaro can grab:** Kung Lao's grab attempt never connected on his body. He now reaches with his own grab move and then does the Versus throw (Kung Lao's paired throw).
- **Running grab** for every fighter outside the Versus roster: run for about half a second and press **R2** for Kung Lao's running grab, with its own animation and enemy reaction. Before, R2 while running did the standing grab.
- **Specials that R2 used to hide move to R1 + button**, in the slots each fighter leaves free: both Goros get their R2 + Square grab on R1 + Square too; Reptile Boss gets his R2 move on R1 + Square and his R1 move on R1 + Triangle; Johnny Cage Boss gets them on R1 + Triangle and R1 + Circle; Kitana Boss gets her R1 move on R1 + Triangle. R1 alone stays free.
- **R2 + button moves still work** on the bosses that have no free R1 slot (both Goros, Kano, Shang Tsung, Inferno Scorpion, Kintaro, Scorpion Boss, Sub-Zero Boss, and Baraka Boss for his old L1 move): on them the grab waits a moment. Tap R2 and it grabs when you let go; hold R2 and it grabs after 0.2 s; hold R2 and press a button right away for the special.
- **Boss Ermac's R1 + Square** (his old R2 move) never came out: plain Square won. Fixed.

- **Air attacks:** fighters outside the Versus roster that had none get Kung Lao's jump + Square, Triangle and Circle (and his air specials on R1 + button).
- **Four-armed Kintaro and boss Ermac drop a held weapon** with R2 again (their own R2 was being blocked everywhere, not just standing).
- **Raiden** can start a new game: the story Raiden no longer stays standing on the map when you play as Raiden.
- **Ko-op with Kung Lao playing:** a partner from outside the Versus roster borrows the first finisher manager (Liu Kang's, free in that case) with Kung Lao's fatalities, Multalities and Brutality, so both players can finish enemies.
- **Multality and Brutality for Baraka, Reptile, Kitana and Johnny Cage:** they borrow Kung Lao's (↑→↓←△, ←→→←△ and ←←↑↑○), as long as Kung Lao is loaded.
- **The story's fatality room** now waits for a real fatality when a fighter outside the Versus roster can do one (Goros and Shao Kahn still get the gate opened).
- **The fatality bar fills for fighters outside the Versus roster:** their own attacks are enemy animations, worth 0 bar, so the bar never filled; now each of their combo hits adds 10 (like Liu Kang's punch).

## Online

- Ko-op over the internet works today through Parsec or Steam Remote Play Together: the host runs the game and the friend plays as player 2 with a gamepad (the keyboard is player 1 only). A built-in online mode is planned (`PLANO_ONLINE.md`).

## Stability

- Ko-op with the same fighter outside the Versus roster on both sides (two Kintaros, for example): both players share one move list, and each one re-adding its own pickup move looped the list. Fixed.
- A safety check keeps the grafted move lists from looping (one such loop froze the game while loading a new game with Jade); if it ever happens, the loop is cut and a warning is logged.

## Under the hood

- `scripts/ler_savestate.py` reads players, enemies, move lists, animations and memory areas from a debug save state.

## Known issues

- **Borrowed Multality on the four-armed Kintaro:** the animation plays but nobody dies (Kung Lao's moves don't connect on his body, as with the grab). Kung Lao's Brutality starts (red screen) but was not seen to the end.
- **Borrowed fatalities:** some of Kung Lao's fatalities show a stretched pink polygon on the four-armed Kintaro (his hat, which that body doesn't have).
- **Enemy moves borrowed with `GOLPE_*`** (Jax, Jade, Onis...) from a fighter loaded in the background play but don't hit; moves from Versus fighters do.
- A head thrown by fighters outside the Versus roster lands close (with the monks it flies across the room).
- Some movies and cutscenes play with the wrong sound or no sound.
- Warrior Shrine: right after the secret Ermac fight, in the same visit, a statue fight doesn't start (leave and come back).
- The fight against Sub-Zero drops to ~35–45 frames/s.

## Everything else

Everything from [1.4](https://github.com/lagando/MKSM/releases/tag/v1.4).
