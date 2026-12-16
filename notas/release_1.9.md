# ShaolinMonks RPG 1.9

## New fighters

- **Six new fighters, numbers 92 to 97**, picked with L2/R2 on the difficulty screen (after the game's fighters): **Kleber** (a bullet with fists), **Seu Siriguejo**, **Po**, **Caranguejo** (crab), **Formiga** (ant) and **Galinha** (chicken). They are 3D models that aren't in the game, each with Liu Kang's body, moves, specials, air attacks, grab and fatality. Nobody is replaced: Liu Kang stays the same and plays together with them in Ko-op.
- **Three more:** **Lulu (98)** with Sub-Zero's moves and freezes, **18 (99)** on Shao Kahn's body (his helmet and shoulder pads still show on top of her) and **LAGANDO (100)**, the author's own model, with Liu Kang's moves.
- **Better conversion:** smoother elbows and shoulders, legs that move when running, no see-through holes along texture seams, sharper faces and textures (more pixels for the face, 256 colors picked better).
- **Saves remember them:** a save made with a new fighter comes back with them (`lutadores_mc<n>_slot<k>.ini`, next to `mksm.ini`: copy it with the save).
- **Add your own:** the new `personagens` folder has a short `LEIA.txt`. Drop a 3D model (`.glb`, `.gltf`, `.fbx`, `.obj` or `.blend`) in `personagens/novos`, run `Adicionar personagens.bat` (Windows) or `adicionar-personagens.sh` (Linux), and it shows up after the others with the next number. Needs Python 3, and Blender for new models. Best results with a one-piece model standing in a T-pose; models without arms (a chicken's wings) and shape tweaks go in a small `.json` next to the model.
- **How they are installed:** the fighters' files are built on your PC from your own copy of the game (Liu Kang's model and textures). The installer does it at the end when Python is there; otherwise run the `personagens` shortcut once.
- **Limits:** up to 14 new fighters for now; everyone moves like Liu Kang (the crab and the chicken stand and fight like him); the chicken has no arms, so punches don't show; in Ko-op with Liu Kang, the HUD shows "LIU KANG" for both.

## Controls

- **Your controller is player 1:** "Controller 1" is now the first controller actually connected, not the system's slot 0 (a lone controller in slot 1 used to become player 2).
- **Pick a device per player:** in the Controls tab (Select → R3 or F1), each player chooses keyboard, controller 1 or controller 2. Keyboard plus one controller can play two players. Player 1 always starts on Automatic (keyboard + controller 1); player 2's choice is saved.
- **Both players in one tab:** the Controls tab edits the mapping of player 1 and player 2.
- **The R3 window always answers the keyboard:** arrows move, Enter confirms, Page Up / Page Down (or Tab) switch tabs and Esc closes, whatever device is chosen. Picking a controller that is not plugged in no longer locks you out of the settings.
- **New keyboard layout:** player 1 moves with WASD (analog), the arrows are the D-pad, **J** Square, **K** or **Space** X, **I** Triangle, **L** Circle, **Q**/**E** L1/R1, the Shifts L2/R2. Player 2, for two on one keyboard: analog on the numeric keypad (8 5 4 6), D-pad on Home/End/Delete/Page Down, buttons N M H U Y O B P. Keys you already remapped in the Controls tab stay as you set them.

## Graphics menu

- **Fullscreen in the R3 menu:** the Graphics tab (Select → R3, or F1) has a **Fullscreen** row to turn it on and off, like F11. The choice is saved in `mksm.ini` and the game opens that way next time.

## Fixes

- **Fighter panel after Load Game:** the panel to pick a fighter on the difficulty screen showed up again after loading a save and going back to the title.
- **Two of the same new fighter:** the second one uses the alternate outfit, like the game's own fighters.

## Everything else

Everything from [1.8](https://github.com/lagando/MKSM/releases/tag/v1.8).
