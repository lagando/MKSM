# ShaolinMonks RPG 1.8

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

- Health regeneration in the RPG mode with 3 or more points shows the whole missing health in yellow on the bar (fix planned, `PLANO_ARVORE.md` T0).
- Enemy moves borrowed with `GOLPE_*` from a fighter loaded in the background play but don't hit.
- The Sub-Zero fight can still run below 60 on Windows. It has not been measured yet on real Windows with this version's VU1 changes.

## Everything else

Everything from [1.7](https://github.com/lagando/MKSM/releases/tag/v1.7).
