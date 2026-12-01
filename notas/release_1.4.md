# ShaolinMonks RPG 1.4

## Story

- **Tested up to Scorpion's Lair:** the first 20 stages, start to finish; The Foundry at 20%.
- **HUD and characters vanishing in heavy rooms:** VU1's draw list was being cut short. Fixed: the HUD, the glow and the characters are back (this also fixes the character turning invisible in the Evil Monastery and the Wu Shi HUD showing only text).

## Fighters

- **Bosses and other fighters now play like the Versus ones** (Mileena, Jade, boss Ermac, both Goros, both Kintaros and Shao Kahn):
  - **R2** picks up heads, swords and other items from the floor, and does the grab;
  - when throwing a head, the fighter turns to the nearest enemy;
  - **L1** finishes a dizzy boss;
  - the moves that used R2 and L1 moved to R1+button (L1 and L2 stay free; on the four-armed Kintaro, his old R2 move is on R1+R2);
  - Kintaro's block now counts as a block (the L2 tutorial passes).
- The grab and the L1 finisher come from Kung Lao, loaded in the background when he is not in the game.
- **Playable bosses** deal 1.5× damage in the story and no longer lock the fatality.
- **Running attacks** for fighters outside the Versus roster: while running, buttons do the normal attack.
- **Fighters that beat the story:** the 4 monks at 100%; Johnny Cage, Kitana, Reptile and Baraka at 90%; the rest work in Ko-op when the other player is one of those 8 (they clear the gates).

## Under the hood

- The runtime uses 64 MB of RAM (twice the PS2's) to hold the extra fighter; old debug save states still load.
- `MKSM_LUTADOR=81` (or `81,1`) in `mksm.ini` forces player 1's (and 2's) fighter in every room, for testing.

## Known issues

- The borrowed grab doesn't connect when Kung Lao isn't one of the players and the other player isn't a Versus fighter (for example, Ko-op with two Kintaros).
- A head thrown by fighters outside the Versus roster lands close (with the monks it flies across the room).
- Shao Kahn still gets stuck at the throw gate.
- Some movies and cutscenes play with the wrong sound or no sound.
- The fight against Sub-Zero drops to ~35–45 frames/s.

## Everything else

Everything from [1.3.2](https://github.com/lagando/MKSM/releases/tag/v1.3.2).

**Download:** `ShaolinMonksRPG-Windows.zip` (Windows 10/11, includes the build kit) or `ShaolinMonksRPG-Linux.zip`. Unpack, put your own game ISO in `coloque_o_jogo_aqui` and double-click `Instalar.bat` (Windows) or `Instalar.sh` (Linux). The zips contain no game data.
