# ShaolinMonks RPG 1.8

## RPG mode

- **Passive skill tree instead of the six attributes:** 1 point per level and 1 more per story boss.
  - **Size and layout:** 744 nodes in four regions (Blood, Stone, Spirit, Fury). The branches split in two and link into a web, with an outer ring between regions. Every stretch has two paths with different stats, so each point offers a choice.
  - **Starting point:** each fighter starts in their own region.
  - **Respec:** once per save, plus once more when you open the final room.
  - **Tree screen:** opens with Select → R3 (or F1). The D-pad or left stick picks a node, and the right stick zooms out to the whole tree. The path you took lights up.
- **Active skills on L3 and R3:** 8 tree ends give a skill you trigger in a fight, for example Fúria Desperta, Pele de Ferro or Segundo Fôlego. Each lasts a few seconds and then recharges. The HUD shows both slots under the health bar.
- **Easier XP curve:** 400, 480, 560… per level, so the story reaches about level 40.
- **Enemies grow stronger** with each boss defeated and each coin. Bosses have extra health.
- **Regeneration no longer paints the missing health yellow** on the health bar.

## Language

- **English or Portuguese:** the first line of the Graphics menu (R3 or F1) switches the R3 menu, the RPG tree, the RPG HUD and the difficulty-screen panel between English and Portuguese. The default follows your system language. Other languages can be added with a text file: copy `idioma_modelo.txt` (next to `mksm.ini`) to `idioma_<code>.txt` and translate it. The game's own text stays in English.

## Fighters

- **Move list (Start menu) for every fighter:** fighters who are not monks now see their own list:
  - **Basic Moves, Platform and Skill.**
  - **Specials:** the ones they really have (R2 always).
  - **Fatalities:** Versus fighters show their own, plus Kung Lao's Multality and Brutality. The others show Kung Lao's, which they borrow. All of them are visible without buying them in the shop.

  The four monks are unchanged.
- **Thrown heads hit:** for fighters outside the Versus roster, a thrown head used to loop in the air and fall close by. It now flies straight at the enemy and hits, like with the monks.
- **All 67 fighters at 100%** in the README's fighter table.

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
