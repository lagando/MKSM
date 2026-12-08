# ShaolinMonks RPG 1.6

## Warrior Shrine

- **Harder statue fights:**
  - **Liu Kang's statue** brings three Shao Kahns.
  - **Kano's** brings three Banshees and three Green Tarkatas.
  - **Johnny Cage's** brings Johnny Cage and his stone double together.
  - **Goro's** brings one Shokan warrior who always hits twice as hard.
  - Raiden's (Johnny Cage, Jax and Sub-Zero) and Sonya's (three Jax, talk to it from on top of the stone) stay the same.
- **Statue fights after the secret Ermac fight:** before, once Ermac had been beaten (in that visit or any earlier one), the statues gave their line but no enemy appeared. Fixed.
- **Camera after a statue fight:** the fight camera stayed stuck close to the player after winning. It now goes back to the room's camera.
- Up to six enemies per statue.

## Save state

- **F5 saves and F6 loads in every build.** Before, it needed `MKSM_SAVESTATE=1` in `mksm.ini`, and a folder built from scratch did not have that line, so save state did nothing. `MKSM_SAVESTATE=0` turns it off. A save state only loads in the same build that made it.

## Performance

- **Windows:** gameplay at 59–60 frames/s on the test PC (i7-7700HQ + GTX 1050), up from ~51: the profile-guided build now really applies when compiled on Windows, GPU memory is reused instead of allocated every frame, and faster locks. The IOP processor's recompiler runs faster on Windows (it no longer saves 10 registers on every block, and compares code without a C runtime call): +1.3 frames/s in the first fight under Wine. Fights are still behind Linux (under Wine, ~46 against ~58 frames/s in the first fight, ~28 against ~42 against Sub-Zero); the plan is in `PLANO_WINDOWS.md`.
- The GS worker thread is now pinned to its own core like the other heavy threads (Linux: the GS ~1 ms lighter per frame; Windows under Wine: +1.7 frames/s in the first fight).
- `Jogar-medindo.bat` also writes `amostras_windows.txt` (where each thread spends its time); send it along with `medida.txt` if the game stutters.

## Project

- New project logo, made by Lagando, in the README and on the page **[lagando.com.br/shaolinmonks](https://lagando.com.br/shaolinmonks/)**.
- Plans for the next versions: a passive skill tree for the RPG mode with unique skills and enemies that get tougher with story progress and with each ability coin (`PLANO_ARVORE.md`), and built-in online Ko-op (`PLANO_ONLINE.md`). For now, online Ko-op works through Parsec or Steam Remote Play Together.

## Known issues

- Health regeneration in the RPG mode with 3 or more points shows the whole missing health in yellow on the bar (fix planned, `PLANO_ARVORE.md` T0).
- Enemy moves borrowed with `GOLPE_*` from a fighter loaded in the background play but don't hit.
- The fight against Sub-Zero drops to ~35–45 frames/s.

## Everything else

Everything from [1.5](https://github.com/lagando/MKSM/releases/tag/v1.5).
