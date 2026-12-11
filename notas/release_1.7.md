# ShaolinMonks RPG 1.7

## Easier install

- **Each zip carries only what you need:** the Windows zip has only `Instalar.bat`, the Linux zip only `Instalar.sh`, plus the README and the license. The development notes and plans stay on GitHub.
- **`Jogar` shortcut in the main folder:** after installing, double-click `Jogar.bat` (Windows) or `Jogar.sh` (Linux) right where you unpacked. No need to go into the `portatil` folder anymore.
- **Windows installer:** it could report the install as failed when Windows (antivirus or indexer) held a file during the final cleanup. Fixed: the game was already built, and now the cleanup just retries. Tested from scratch on Windows: it builds and the game runs.

## Fighters

- **Move list (Start menu) for every fighter:** fighters who are not monks now see their own list: Basic Moves, Platform and Skill, the specials they really have (R2 always), and their Fatalities. Versus fighters show their own Fatalities plus Kung Lao's Multality and Brutality; the others show Kung Lao's, which they borrow. All of them are visible without buying them in the shop. The four monks are unchanged.
- **Thrown heads hit:** for fighters outside the Versus roster, a thrown head used to loop in the air and fall close by. It now flies straight at the enemy and hits, like with the monks.
- **All 67 fighters at 100%** in the README's fighter table.

## Performance

- **Windows:** gameplay at 59–60 frames/s on the test PC (i7-7700HQ + GTX 1050), up from ~51. Fights on the same PC: ~58 frames/s in the first fight and ~38 against Sub-Zero (~55 and ~32 before the last changes). The profile-guided build now really applies when compiled on Windows; GPU memory, draw lists and frame images are reused instead of allocated every frame; faster locks; the IOP recompiler no longer saves 10 registers on every block.
- **Windows:** threads are no longer pinned to cores by default. On a real Windows PC it halved the frame rate in the first fight (`PS2X_PIN=1` turns it back on).
- **Sub-Zero fight (the heaviest one):** the VU1 recompiler now runs vertex loops, divisions and branches itself instead of calling the interpreter. On Linux it went from ~42 to ~59 frames/s on the test PC. On Windows it was measured only under Wine on the same PC, from ~39 to ~48. The rest stays at 60.

## Save state

- **F5 saves and F6 loads in every build.** Before, it needed `MKSM_SAVESTATE=1` in `mksm.ini`, and a folder built from scratch did not have that line, so save state did nothing. `MKSM_SAVESTATE=0` turns it off. A save state only loads in the same build that made it.

## Tips

- **Recording with OBS:** use the NVENC encoder (Settings → Output) instead of x264, which competes with the game for the processor. Use Game Capture or Window Capture, and turn off the preview while recording.

## Known issues

- Health regeneration in the RPG mode with 3 or more points shows the whole missing health in yellow on the bar (fix planned, `PLANO_ARVORE.md` T0).
- Enemy moves borrowed with `GOLPE_*` from a fighter loaded in the background play but don't hit.
- The Sub-Zero fight can still run below 60 on Windows (not yet measured on real Windows with this version's VU1 changes).

## Everything else

Everything from [1.6](https://github.com/lagando/MKSM/releases/tag/v1.6).
