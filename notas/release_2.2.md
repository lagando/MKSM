# ShaolinMonks RPG 2.2

## Online Ko-op

- **RPG mode works online.** Skills now stick (before, most of the tree could not be taken: the node number did not fit in the message), either player can turn RPG on (L3 or F2 on Hard), and the host's tree file and new fighters go to the guest by themselves.
- **One code only.** The host sends the invite, the guest pastes it (Ctrl+V), and that is it: no reply code to send back. The two PCs find each other through free public services, and what they exchange there is encrypted with a key that only the invite carries. If those services are down, the old reply code shows up on the screen.
- **No more "connecting" forever:** the waiting screen says what is happening and what to do, and `online.log` (next to `mksm.ini`) keeps the reason.
- **Windows firewall:** the game asks for permission itself, again and again until you accept (Enter, then Yes).
- **When one player leaves, the other keeps playing** right away. Before, the other game froze for up to 30 seconds.
- **Only the host presses buttons in the first screens** (memory card, title, menu) until the character select, so the two never swap characters.
- **2.2 does not play online with 2.1.1 or older:** both players need 2.2. The waiting screen says so when the versions differ.

## Weak PCs

- **No more slow motion:** when the PC cannot draw every picture in time, the game shows fewer pictures and keeps its normal speed. In the heaviest fight, on an Intel HD 630 limited to 2 cores: 42 → 60 game steps per second, showing about 50 pictures per second. Without Vulkan, also on 2 cores: 4 → 60, showing about 6 (30 to 39 in the menus).
- **New presets** in the Graphics menu: High, **Medium**, Minimum and **Weak PC (30 pictures/s)**, plus a "Pictures per second" line.
- **Lighter drawing:** the heaviest fight now holds 60 on a GTX 1050 on Windows (it was 54 to 58). Drawing without Vulkan is 3 to 4 times faster.
- **Intel graphics on Windows:** the squares and streaks over the picture are gone.

## Linux

- **About 19% faster for everyone who installs from the zip:** until 2.1.1 the Linux installer built the game's engine without full optimization (the Windows one always had it). Heaviest fight, without the 60 limit, on an i7-7700HQ with a GTX 1050: 62 → 74 game steps per second.
- **Raiden's arrival** in the first stage holds 60 (it dropped to 51–57 for a few seconds).
- **PCs without Vulkan:** the four drawing threads were sharing a single core. Heaviest fight: about 2 → 6 to 11 pictures per second (40 to 60 in the menus), with the game always at its normal speed.

## RPG

- **The active power is now only on L3,** and you pick it on the tree: X over a power you already have puts it on L3 (X again takes it off). A 2.1.1 save with a power on R3 moves it to L3 if L3 was empty.
- **The RPG tab fits the screen with an advanced tree.** It lists one skill per line, and from about 25 points on it grew past the top and bottom of the picture; now it puts several on each line. The tab names no longer overlap the "L1/R1" hint either.
- **Controller 2's held block on D-pad up is gone,** as requested.

## Fixes

- **Windows folders with accents** in their path (e.g. `C:\Users\João`): the game opens.
- **`Instalar.bat` tells you right away** when the folder has spaces or accents in its path (the compiler does not work there). Before, it failed halfway through.
- **`Jogar-online.bat` now comes with the Windows zip.**
- **Small text in the pause menu:** the letters are no longer cut (it happened on some video cards, on both systems).
- **Rare crash** right after loading a debug save state (F6), about 1 in 9 on Windows: fixed. The same fault could also happen while playing, on both systems.

## Updating

Unpack 2.2 in a **new folder** and run the installer there. To keep your saves, copy these from the old portable folder (`portatil/MKSM-linux` or `portatil/MKSM-windows`) to the new one: `jogo/mc0`, `mksm.ini`, and the `rpg_mc0_slot*.ini` and `lutadores_mc0_slot*.ini` files.
