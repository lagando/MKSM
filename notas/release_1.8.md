# ShaolinMonks RPG 1.8

## RPG mode

- **Passive skill tree instead of the six attributes:** 1 point per level and 1 more per story boss.
  - **Size and layout:** 744 nodes in four regions (Blood, Stone, Spirit, Fury). The branches split in two and link into a web, with an outer ring between regions. Every stretch has two paths with different stats, so each point offers a choice.
  - **Starting point:** each fighter starts in their own region.
  - **Respec:** once per save, plus once more when you open the final room.
  - **Tree screen:** opens with Select → R3 (or F1). The D-pad or left stick picks a node, and the right stick zooms out to the whole tree. The path you took lights up. Small nodes are colored by the stat they give, and picking a node out of reach shows the shortest path and its cost: X takes the whole path at once.
- **Active skills on L3 and R3:** 8 tree ends give a skill you trigger in a fight, for example Awakened Fury, Iron Skin or Second Wind. Each lasts a few seconds and then recharges. The HUD shows both slots under the health bar.
- **Easier XP curve:** 400, 480, 560… per level, so the story reaches about level 40.
- **Enemies grow stronger** with each boss defeated and each coin. Bosses have extra health.
- **Regeneration no longer paints the missing health yellow** on the health bar.

## Language

- **English, Portuguese or Spanish:** the first line of the Graphics menu (R3 or F1) switches the game's menus, Start menu (stats and move list), tutorials, objectives, messages, items and statue texts, and the RPG screens (menu, tree, HUD), between English, Portuguese and Spanish, right away. English is the default. Places, MK callouts, tips, enemy names and credits are translated too. Character dialogue, story narration and move names stay in English, and Portuguese shows ã/õ without the tilde (the game font lacks them; Spanish ñ, ¿ and ¡ work).
- **Portuguese dialogue:** all 128 character dialogue and narration lines are translated into Portuguese (by Lagando).
- **Dialogue and narration for translators:** the game writes `idiomas/falas_<code>.json` with the 128 dialogue and narration lines that stay in English (number, original text, empty `"traducao"`). Fill in `"traducao"` and restart: the game uses it. The file is never overwritten.
- **Translations are text files:** the `idiomas/` folder next to `mksm.ini` has one file per language. To add one, copy `en_modelo.txt` to `<code>.txt` and translate it; game texts go in the same file by number (listed in `jogo_original.txt`). It shows up in the menu with no rebuild.

## Fighters

- **Move list (Start menu) for every fighter:** fighters who are not monks now see their own list:
  - **Basic Moves, Platform and Skill.**
  - **Specials:** the ones they really have (R2 always).
  - **Fatalities:** Versus fighters show their own, plus Kung Lao's Multality and Brutality. The others show Kung Lao's, which they borrow. All of them are visible without buying them in the shop.

  The four monks are unchanged.
- **Thrown heads hit:** for fighters outside the Versus roster, a thrown head used to loop in the air and fall close by. It now flies straight at the enemy and hits, like with the monks.
- **All 67 original fighters at 100%** in the README's fighter table.
- **Two creatures added, Crow and Bat (50%):** pick them with L2/R2 on the difficulty screen. They work in Ko-op when the other player, on a 100% fighter, carries the story.
- **Four cut fighters added (quick test only):** Turban Guard, Blue Nagiri, Silver Liu Kang and Tarkata Grunt load, walk and attack; the story has not been played with them yet.
- **Shiva has her own attacks:** Square, Triangle and Circle, and R1 + each with three other animations, use her own animations instead of Kung Lao's, which left her standing with open arms. Her animations were cut without the per-frame events that tell the game which limb hits; the runtime now adds those events, so her attacks hit. Her standing pose uses another of her animations instead of standing stiff. The animations can be swapped in `mksm.ini` (`SHIVA_Q`, `SHIVA_T`, `SHIVA_O`, `SHIVA_R1Q`, `SHIVA_R1T`, `SHIVA_R1O`, `SHIVA_PARADA`). No attacks in the air. She has no combos or specials yet.
- **Real names above the health bar:** cut fighters that showed "NULL" now show their name, in English, Portuguese and Spanish.

## Performance

- **Sub-Zero fight (the heaviest one):** the VU1 recompiler now runs vertex loops, divisions and branches itself instead of calling the interpreter.
  - **Linux:** from ~47 to ~59 frames/s on the test PC.
  - **Windows:** measured only under Wine on the same PC, from ~39 to ~48 frames/s.

  The rest stays at 60.

## Known issues

- Enemy moves borrowed with `GOLPE_*` from a fighter loaded in the background play but don't hit.
- The Sub-Zero fight can still run below 60 on Windows. It has not been measured yet on real Windows with this version's VU1 changes.

## Everything else

Everything from [1.7](https://github.com/lagando/MKSM/releases/tag/v1.7).
