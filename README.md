<p align="center"><img src="logo.png" alt="MKSM RPG" width="220"></p>
<p align="center"><a href="https://lagando.com.br/shaolinmonks/">lagando.com.br/shaolinmonks</a></p>

# ShaolinMonks RPG

### [💬 Official Discord](https://discord.gg/YsuSVxjhrq)
### RECOMP, EXTRAS AND RPG BY: LAGANDO [GITHUB](https://github.com/lagando)

**[⬇️ Download](#download)** · **[Status](#status)** · **[Stage testing](#stage-testing)** · **[Requirements](#requirements)** · **[Build and run](#build-and-run)** · **[Other fighters](#other-fighters)** · **[RPG mode](#rpg-mode-optional)** · **[Languages](#languages)** · **[Repository](#how-the-repository-is-organized)** · **[Contributing](#contributing)** · **[Credits](#credits)**

*Mortal Kombat: Shaolin Monks* (PS2) recompiled for PC, with an RPG mode and extra fighters.

<p align="center"><a href="https://www.youtube.com/shorts/ygmTTiSwM4E"><img src="https://img.youtube.com/vi/ygmTTiSwM4E/hqdefault.jpg" alt="🎬 What's new in the game" width="320"></a><br><a href="https://www.youtube.com/shorts/ygmTTiSwM4E"><b>🎬 What's new in the game</b></a></p>

### [⬇️ Download now (Windows and Linux)](#download)

**English** · [Português (Brasil)](README.pt-BR.md)

<a id="download"></a>

## ⬇️ Download

| System | Download | Size |
|---|---|---|
| **Windows 10/11** | [**ShaolinMonksRPG-Windows.zip**](https://github.com/lagando/MKSM/releases/latest/download/ShaolinMonksRPG-Windows.zip) | 362 MB (includes the build kit) |
| **Linux** | [**ShaolinMonksRPG-Linux.zip**](https://github.com/lagando/MKSM/releases/latest/download/ShaolinMonksRPG-Linux.zip) | 36 MB |

🌐 Project page (Portuguese): **[lagando.com.br/shaolinmonks](https://lagando.com.br/shaolinmonks/)**

**Unpack → put your game's ISO in `coloque_o_jogo_aqui` → double-click `Instalar.bat` (Windows) or `Instalar.sh` (Linux).** The first run builds for a few hours; after that just open the `Jogar.bat` or `Jogar.sh` that appears in the main folder. Details in [Build and run](#build-and-run); every version is on the [Releases page](https://github.com/lagando/MKSM/releases).

> The zip contains neither the game nor a prebuilt executable: it builds the game on your PC from your own ISO.

**ShaolinMonks RPG** is a **static recompilation** of *Mortal Kombat: Shaolin Monks* for **PlayStation 2** (USA, `SLUS-210.87`) to native PC code, built on [**PS2Recomp**](https://github.com/ran-j/PS2Recomp).

This is **not an emulator** and **not a remaster**. The game's MIPS code (its ELF) is translated to C++ and compiled as a native program. The hardware that is not the CPU (GS, VU, DMA, IOP, SPU2) is still emulated by the PS2Recomp runtime, with our own changes on top.

> **This repository contains no game data.** No ISO, ELF, generated code, recordings or assets, and it does not help you get them. You need your own copy of the game.

## ✨ What ShaolinMonks RPG adds

<p align="center"><img src="imagens/arvore.png" alt="The RPG mode passive skill tree" width="900"><br><sub>The RPG mode passive skill tree: the whole tree zoomed out, and up close with the path you took lit up.</sub></p>

| | Feature | What it does |
|:-:|---|---|
| 🌳 | **RPG mode with a passive skill tree** | XP gives levels and each level gives a point in a **744-node** tree across four regions (Blood, Stone, Spirit, Fury), inspired by Path of Exile. Branches split and link into a web, with **two paths to choose from on every stretch**; keystones at the ends change how you play. Enemies get stronger with each boss. [Details](#rpg-mode-optional) |
| ⚡ | **Active skill on L3** | 8 tree ends give fighting powers (Blood Frenzy, Iron Skin, Second Wind, War Cry…) that last a few seconds and recharge, with the timer on the HUD. You pick on the tree which one goes on L3. [List](#active-skills) |
| 🌐 | **English, Portuguese and Spanish** | Menus, the Start menu, tutorials, messages and the RPG screens switch language on the spot. More languages come from a text file, with no rebuild. [Details](#languages) |
| 🥋 | **73 fighters in the story and Ko-op** | Shao Kahn, Goro, Kano, Shang Tsung, Kintaro, Mileena, Jade, Jax, the Boss versions of the Versus fighters, story enemies and cut characters, picked with L2/R2 on the difficulty screen. [Details](#other-fighters) |
| 🗡️ | **Every fighter plays like the Versus ones** | R2 picks up heads, swords and other items and does the grab, L1 starts a fatality, specials sit on R1 + button, and each one has their own move list in the Start menu. |
| 🔫 | **New fighters** | 3D characters that aren't in the game (Kleber, a bullet with fists, LAGANDO, the author's own model, and others from models supplied by players: numbers 92 to 100), with the body, moves, specials and fatality of a game fighter (Liu Kang for most, Sub-Zero for Lulu, Shao Kahn for 18), plus extra moves on L2 and L3 borrowed from other fighters (LAGANDO: Kung Lao and Kintaro), without replacing anyone: Liu Kang stays the same and they can play together in Ko-op. Others are added the same way, without recompiling. [Details](#new-fighters-kleber) |
| 🗿 | **Secret statue fights** | In the Warrior Shrine, talking to a statue three times calls Shao Kahn, Jax, Johnny Cage and others to fight. |
| 🔓 | **Whole Versus roster unlocked** | Plus Sub-Zero and Scorpion right away in the story select. |
| 🎮 | **Ko-op with two controllers** | Each player remaps their own buttons, and a keyboard plus one controller is enough for two. |
| 🛜 | **Online Ko-op (beta)** | Over the internet, Linux with Windows, with just one invite code; RPG mode comes along. [Details](#online) |
| 🖥️ | **PC graphics** | Internal resolution up to 4x, 16:9, FXAA, fullscreen and presets from strong to weak PCs. When the PC cannot draw everything, the game shows fewer pictures instead of going into slow motion. |
| 💻 | **Linux and Windows** | Portable folders to take to another computer, and its own window with the dragon from the game's save icon. |

## Status

| Area | State |
|---|---|
| Recompile the ELF (13,651 C++ files) and build the runtime | ✅ Done |
| Boot, threads, disc reads (CRI ADXF / `GAMEDATA.WAD`) | ✅ Done |
| Save screens, main menu, character select | ✅ Done |
| First 3D stage (Goro's Lair) with HUD, pause and map | ✅ Done |
| Music and voices (ADX) | ✅ Working |
| GS on the GPU (Vulkan) | ✅ New batching renderer at 2x by default (per-pixel mipmaps); the old exact renderer stays behind `PS2X_GS_HW=0` |
| VU1 on its own thread, x86-64 JIT | ✅ Working |
| Full speed (60 fields/s) | 🟡 Right speed everywhere (no slow motion). On an i7-7700HQ with a GTX 1050, gameplay and fights run at 59–60 frames/s, on Linux and on Windows; Raiden's arrival too since 2.2 (measured on Linux). On a weak PC the game stays at 60 and shows fewer pictures: in the heaviest fight, 30 to 50 per second with Intel graphics and 2 cores, 6 to 13 without Vulkan (30 to 39 in the menus) ([`PLANO_WINDOWS_ONLINE.md`](PLANO_WINDOWS_ONLINE.md)) |
| CRI movies (FMV) | ✅ Intro and all 8 movies play; Start skips |
| Memory card (save and load) | ✅ Working (files in `extraido_full/mc0/`) |
| Gameplay sound | ✅ 48 kHz without warble; SPU2 reverb approximated (`PS2X_REVERB`) |
| Movie sound | ✅ Played straight from the `.SFD` files (no hiss) |
| Kung Lao as partner | ✅ Visible (used to be invisible) |
| Every other stage tested start to finish | ✅ All 28, to the Ending: the user beat the game with Johnny Cage at 100% on 2026-12-03 (see [Stage testing](#stage-testing)) |
| Windows build | 🟡 Builds on Windows itself with the zip's kit (`Instalar.bat`) or from Linux (`scripts/build_windows.sh`); played on real Windows (60 frames/s, heavy fights included); also opens without Vulkan (CPU drawing, ~3× faster since 2.2) |
| Floors, walls and light rays in Goro's Lair | ✅ As in the original (the VIF now runs ahead of VU1: the game sends each batch's colors right after starting it) |
| Liu Kang spinning while standing (an R5900 MMI instruction read the wrong register) | ✅ Fixed |
| Heavy cutscene moments (Raiden arriving) | ✅ Since 2.2 they hold 59–60 frames/s on Linux with the GTX 1050 (they used to drop for a few seconds) |
| RPG mode (levels, passive tree and active skills) | 🟡 Implemented, Single Player and Ko-op, with the level and an XP bar on the HUD in the game's style (see [RPG mode](#rpg-mode-optional)); balance still being tested |
| Fighters | ✅ All 8 unlocked in Versus, and Sub-Zero and Scorpion in the story character select (`MKSM_VERSUS_TODOS=0` restores the original unlocks); 73 fighters (Versus, bosses such as Shao Kahn, Goro and Shang Tsung, enemies and cut characters) can be picked for a new story or Ko-op game with **L2/R2** on the difficulty screen; all of them beat the story (see [Fighter testing](#fighter-testing), [`PLANO_PERSONAGENS.md`](PLANO_PERSONAGENS.md)) |
| Fullscreen | ✅ F11, or "Fullscreen" in the R3 Graphics tab (remembered in `mksm.ini`) |
| Window | ✅ Titled "Mortal Kombat Shaolin Monks RPG", with the dragon from the game's save icon |
| Ko-op with two controllers | ✅ Each player remaps their own buttons (R3 on their own controller) |
| Online Ko-op | 🟡 Beta, since 2.1: Linux with Windows, over the internet with just the invite code; tested on one PC, between Linux and Windows (Wine) and on a home network, not yet between two homes (see [Online Ko-op](#online)) |
| Higher internal resolution | ✅ New batching renderer at 2x by default, as fast as the old one; `PS2X_GS_HW=0` goes back to the old one, `PS2X_SCALE=1..4` picks the scale |
| Graphics menu for weaker PCs | ✅ R3 in menus/pause (or F1): High, Medium, Minimum and Weak PC (30 pictures/s) presets, internal resolution, pictures per second, 16:9, FXAA, upscale filter, field blend, renderer; saved to `mksm.ini` |
| Widescreen | ✅ 16:9 in the Graphics menu or `PS2X_WIDESCREEN=1` (3D gets the wider view; 2D/HUD stretches, as in PCSX2; movies stay 4:3) |
| Languages | ✅ English (default), Portuguese and Spanish in the Graphics menu: menus, Start menu, tutorials, messages and RPG screens (see [Languages](#languages)) |

Detailed state: [`ESTADO.md`](ESTADO.md). Performance plan with measurements: [`PLANO_DESEMPENHO.md`](PLANO_DESEMPENHO.md).

## Stage testing

How much of each stage has been played start to finish in the recompilation (as of 2026-12-03). Legend: ✅ 100% tested, 🟡 partially tested, ⬜ 0% not tested yet.

Full campaign order, with the main menu before it:

| # | Stage | Progress |
|---|---|---|
| — | Main menu — character select and save screens | ✅ 100% |
| 1 | Goro's Lair | ✅ 100% |
| 2 | Wu Shi Academy | ✅ 100% |
| 3 | The Portal — portal between the realms (central area) | ✅ 100% |
| 4 | Evil Monastery | ✅ 100% (known bug: some movies have completely broken sound) |
| 5 | Living Forest | ✅ 100% |
| 6 | Reptile's Lair | ✅ 100% |
| 7 | The Portal — back to the central portal | ✅ 100% |
| 8 | Soul Tombs | ✅ 100% |
| 9 | The Iron Maiden Room | ✅ 100% |
| 10 | The Spiked Ceiling Room | ✅ 100% |
| 11 | The Flaming Floor | ✅ 100% |
| 12 | The Spinning Fan Room | ✅ 100% |
| 13 | The Soul Collector Room | ✅ 100% |
| 14 | Wastelands | ✅ 100% |
| 15 | Sub-Zero's Boat | ✅ 100% |
| 16 | Goro's Arena — the fight with Goro | ✅ 100% |
| 17 | The Portal — back to the portal | ✅ 100% |
| 18 | The Dead Pool | ✅ 100% |
| 19 | Netherrealm | ✅ 100% |
| 20 | Scorpion's Lair | ✅ 100% |
| 21 | The Foundry | ✅ 100% |
| 22 | The Prison — where Kitana and Johnny Cage are held | ✅ 100% |
| 23 | Kano's Secret Room — the secret fight with Kano | ✅ 100% |
| 24 | Shao Kahn's Arena — final bosses' arena | ✅ 100% |
| 25 | Shang Tsung — first final boss | ✅ 100% |
| 26 | Kintaro — second final boss | ✅ 100% |
| 27 | Shao Kahn — final boss | ✅ 100% |
| 28 | Ending | ✅ 100% |

Extra and optional areas (visited while exploring; only the Warrior Shrine tested so far):

- The Warrior Shrine — ✅ 100%
- The Armory — ⬜ 0%
- The Pit — ⬜ 0%
- The Rooftops — ⬜ 0%
- The Tower — ⬜ 0%
- Ice Falls — ⬜ 0%
- Kombat Tomb — ⬜ 0%
- Wu Shi Shrine — ⬜ 0%

## Fighter testing

Which fighters can finish the story start to finish. All of them at 100% (12/10/2026), except the creatures Crow and Bat (50%) and the four cut fighters added on 12/12, not yet tested through the story. The new fighters (92–100, at the end of the table) load and fight, but nobody has played the whole story with them yet.

| Fighter | Group | Beats the story? |
|---|---|---|
| Liu Kang | Monk / story | ✅ 100% |
| Kung Lao | Monk / story | ✅ 100% |
| Sub-Zero | Monk / story | ✅ 100% |
| Scorpion | Monk / story | ✅ 100% |
| Johnny Cage | Versus | ✅ 100% confirmed (beat the game at 100% on 2026-12-03) |
| Kitana | Versus | ✅ 100% |
| Reptile | Versus | ✅ 100% |
| Baraka | Versus | ✅ 100% |
| Shao Kahn | Others | ✅ 100% |
| Goro | Others | ✅ 100% |
| Goro (other) | Others | ✅ 100% |
| Kano | Others | ✅ 100% |
| Shang Tsung | Others | ✅ 100% |
| Inferno Scorpion | Others | ✅ 100% |
| Ermac | Others | ✅ 100% |
| Kintaro | Others | ✅ 100% |
| Kintaro (other) | Others | ✅ 100% |
| Mileena | Others | ✅ 100% |
| Jade | Others | ✅ 100% |
| Jax | Others | ✅ 100% |
| Scorpion Boss | Others | ✅ 100% |
| Baraka Boss | Others | ✅ 100% |
| Reptile Boss | Others | ✅ 100% |
| Kitana Boss | Others | ✅ 100% |
| Sub-Zero Boss | Others | ✅ 100% |
| Johnny Cage Boss | Others | ✅ 100% |
| Shadow Priest | Others | ✅ 100% |
| Orochi Hellbeast | Others | ✅ 100% |
| Red Dragon Merc | Others | ✅ 100% |
| Mask Guard | Others | ✅ 100% |
| Black Dragon Merc | Others | ✅ 100% |
| Shokan | Others | ✅ 100% |
| Oni Warlord | Others | ✅ 100% |
| Demon Captain | Others | ✅ 100% |
| Demon General | Others | ✅ 100% |
| Demon Archer | Others | ✅ 100% |
| Demon Handler | Others | ✅ 100% |
| Tarkata | Others | ✅ 100% |
| Stone Johnny Cage | Others | ✅ 100% |
| Bloody Skeleton | Others | ✅ 100% |
| Putrid Corpse | Others | ✅ 100% |
| Undead Corpse | Others | ✅ 100% |
| Elemental Knight | Others | ✅ 100% |
| Brother of Shadow | Others | ✅ 100% |
| Green Tarkata | Others | ✅ 100% |
| Living Tree Arms | Others | ✅ 100% |
| Banshee | Others | ✅ 100% |
| Living Tree Mouth | Others | ✅ 100% |
| Oni | Others | ✅ 100% |
| Female Ninja | Others | ✅ 100% |
| Ninja Wraith | Others | ✅ 100% |
| Chan Chan | Others | ✅ 100% |
| Nagiri Swamp | Others | ✅ 100% |
| Fire Oni | Others | ✅ 100% |
| Horned Oni | Others | ✅ 100% |
| Noob Saibot | Others | ✅ 100% |
| Smoke | Others | ✅ 100% |
| Raiden | Others | ✅ 100% |
| Kabal | Others | ✅ 100% |
| Sonya | Others | ✅ 100% |
| Shang Tsung (other) | Others | ✅ 100% |
| Ermac (Versus) | Others | ✅ 100% |
| Burning Monk | Others | ✅ 100% |
| Order of Light Monk | Others | ✅ 100% |
| Armor Lion | Others | ✅ 100% |
| Man in a suit | Others | ✅ 100% |
| Shiva | Others | ✅ 100% |
| Crow | Creatures | 🟡 50% (works in Ko-op if the other player, on a 100% fighter, carries the story) |
| Bat | Creatures | 🟡 50% (works in Ko-op if the other player, on a 100% fighter, carries the story) |
| Turban Guard | Cut | 🟡 quick test: loads, walks and attacks; story not tested yet |
| Blue Nagiri | Cut | 🟡 quick test: loads, walks and attacks; story not tested yet |
| Silver Liu Kang | Cut | 🟡 quick test: loads, walks and attacks; story not tested yet |
| Tarkata Grunt | Cut | 🟡 quick test: loads, walks and attacks; story not tested yet |
| Kleber (92) | New | 🟡 Liu Kang's body and moves (fatality checked); whole story not played yet |
| Seu Siriguejo (93) | New | 🟡 Liu Kang's body and moves; whole story not played yet |
| Po (94) | New | 🟡 Liu Kang's body and moves; whole story not played yet |
| Caranguejo (95) | New | 🟡 Liu Kang's body and moves; whole story not played yet |
| Formiga (96) | New | 🟡 Liu Kang's body and moves; whole story not played yet |
| Galinha (97) | New | 🟡 Liu Kang's body and moves (no arms: punches don't show); whole story not played yet |
| Lulu (98) | New | 🟡 Sub-Zero's body, moves, freezes and fatality; whole story not played yet |
| 18 (99) | New | 🟡 Shao Kahn's body and moves (his helmet and shoulder pads show on top); whole story not played yet |
| LAGANDO (100) | New | 🟡 Liu Kang's body and moves, plus L2 + Square/Triangle/Circle (Kung Lao's R1 specials) and L3 (Kintaro's R1 + Circle); Ko-op checked with Shao Kahn and Kintaro; whole story not played yet |

## Requirements

- Your own copy of the game (PS2, USA, `SLUS-210.87`).
- **Windows 10 or 11 (64-bit):** nothing to install. The Windows zip carries the build kit (GCC, CMake and Ninja).
- **64-bit Linux:** the system compiler and development libraries (`g++`, `cmake`, `ninja`, `7z`, `glslc`, Vulkan, FFmpeg, X11). `Instalar.sh` installs whatever is missing on Arch, Ubuntu/Debian or Fedora, asking for your password once.
- **CPU:** 64-bit x86-64 with SSE4.1 and 4 or more cores (2 work too, at the game's normal speed, with fewer pictures per second in heavy scenes). No AVX/AVX2 needed.
- **GPU with Vulkan 1.1:** NVIDIA since the GTX 600, AMD since the HD 7000, Intel HD 620 and later (on Linux, the Intel HD 4000 has an incomplete Vulkan that draws wrong). Without Vulkan the game still opens and draws on the CPU, at its normal speed and with far fewer pictures per second.
- **To build:** 8 GB of RAM, ~20 GB of free disk and a few hours the first time (the generated code is 13 thousand files). To play, ~1.5 GB of RAM is enough.

> **There is no ready-made executable to download, and there won't be.** The executable contains the game's translated code, so shipping it would mean shipping the game. Everyone builds from their own copy with the script below.

## Build and run

**The simplest way:**

1. Download the zip for your system from the [**Releases** page](https://github.com/lagando/MKSM/releases/latest) (`ShaolinMonksRPG-Linux.zip` or `ShaolinMonksRPG-Windows.zip`: they carry everything needed to build offline) and unpack it. On Windows, use a folder with **no spaces or accents** in its path (e.g. `C:\ShaolinMonksRPG`): the compiler does not work otherwise, and the installer tells you. On Linux the plain repository also works (`git clone`; the installer then downloads what is missing); on Windows use the zip, which carries the build kit.
2. Put your game's ISO (PS2, USA, `SLUS-210.87`) in the `coloque_o_jogo_aqui` folder.
3. Double-click the installer:
   - **Linux:** `Instalar.sh`. It installs what is missing (asks for your password once), builds and assembles `portatil/MKSM-linux`.
   - **Windows:** `Instalar.bat`. It builds on Windows itself with the kit shipped in the Windows zip (GCC, CMake and Ninja, in the `ferramentas` folder), **without installing anything, without admin and without internet**, assembles `portatil\MKSM-windows` and, at the end, deletes the kit and the intermediate files.
4. Play: double-click `Jogar.sh` (Linux) or `Jogar.bat` (Windows), which the installer creates in the main folder (a shortcut to the `portatil` folder). Each zip ships only its own system's installer.

The first build takes a few hours. If it stops halfway, run the installer again: finished steps are skipped. The `portatil` folder contains your game: it is for you only.

**Manual steps** (what the installers do underneath):

One command extracts the ISO, fetches PS2Recomp at the pinned commit, applies our patches, recompiles the ELF and builds everything:

```bash
scripts/instalar.sh "path/to/your.iso"
```

Use `JOBS=1` if you run out of memory. If it stops halfway, run it again: finished steps are skipped.

Optional, on Linux: `scripts/pgo_runtime.sh` trains the runtime with your game (~15 min, opens the window by itself) and rebuilds it with the profile. The image stays identical, and VU1 and drawing get ~10% lighter.

Play:

```bash
scripts/jogar.sh
```

The window is titled "Mortal Kombat Shaolin Monks RPG" and uses the dragon from the game's save icon (`mc0/BASLUS-21087/game.icn`, created by the first save; without it, the default icon). It reads optional settings from `mksm.ini` in the project root (one `VARIABLE=value` per line; the list is at the top of [`scripts/jogar.sh`](scripts/jogar.sh)). Keys: **F11** fullscreen, **F10** screenshot (`capturas/`), **F9** records the current scene for bug reports (`gsrec/`, game data: don't share it publicly). **Graphics menu:** **R3** on the controller in menus, the Select pause and the map, or **F1** anytime (arrows, Enter, Page Up/Page Down and Esc always work in it, whatever device is chosen; presets, internal resolution, pictures per second, 16:9, fullscreen, FXAA, upscale filter, field blend, renderer; saved to `mksm.ini`). **F12** opens the debug panel.

**Weak PC:** in the Graphics menu, step the **preset** down: High, Medium, Minimum and **Weak PC (30 pictures/s)**. The last one draws half the pictures and keeps the game at its normal speed. In any preset, when the PC cannot draw everything, the game skips drawing instead of going into slow motion.

**Portable folders:** after building, `scripts/empacotar_linux.sh` makes `portatil/MKSM-linux` (runs on another Linux without installing anything) and `scripts/build_windows.sh` makes `portatil/MKSM-windows` (double-click `Jogar.bat`). They contain your game files: keep them for yourself.

**Laptops with two GPUs:** the window may open on the integrated GPU. Prefix the command with `prime-run` (or `__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia`).

**Controller:** a regular USB/Bluetooth gamepad works; on Windows, PS4, PS5 and Switch ones also work wirelessly with Steam open, and generic ones work on both systems (up to 2.2 the controller showed as connected and no button got through). Playing alone or online, the controller you press is the one that counts: to swap, just pick up another; the keyboard and F1 always work. The analog sticks have a 25% dead zone (`PS2X_DEADZONE` in `mksm.ini`). In the **Controles** tab (F1/R3), either player picks a **player** and that player's **device** (keyboard, controller 1 or controller 2: two people can play with a keyboard and one controller) and remaps buttons and keys, including the **analog stick** (on the keyboard, WASD walks; the arrows are the D-pad). **Keyboard, player 1:** WASD analog stick, arrows D-pad, **J** Square, **K** or **Space** X, **I** Triangle, **L** Circle, **Q** L1, **E** R1, **left/right Shift** L2/R2, **Enter** Start, **Tab** Select. **Player 2** (two on one keyboard): analog on the numeric keypad (8 5 4 6), D-pad on Home/End/Delete/Page Down, N M H U Y O B P for the buttons.

Useful environment variables (all listed in [`ARQUITETURA.md`](ARQUITETURA.md) §6):

| Variable | Effect |
|---|---|
| `MKSM_SKIP_INTRO=1` | Skips the intro videos |
| `PS2X_VOL_MASTER`, `PS2X_VOL_MUSIC`, `PS2X_VOL_SFX` | Volumes, 0–100 |
| `PS2X_REVERB=22` | Echo on sound effects (0 turns it off) |
| `PS2X_FXAA=1` | Edge smoothing (on by default on Windows; off by default on Linux, which gives more frames) |
| `PS2X_GS_HW=0` | Old renderer (PS2 resolution, bit-exact) instead of the new one |
| `PS2X_SCALE=1` | Internal resolution of the new renderer, 1–4 (default 2; 1 for weak GPUs) |
| `PS2X_DRAW_SKIP=2` | Up to 30 pictures per second, with the game at its normal speed (`1`, the default: up to 60, fewer when the PC cannot keep up) |
| `PS2X_WIDESCREEN=1` | 16:9 (wider 3D view; 2D/HUD stretches; movies stay 4:3) |
| `PS2X_RUMBLE=0` | No controller vibration |
| `PS2X_DEINTERLACE=1` | Blends both fields (on by default on Windows; off by default on Linux, which eases the CPU) |
| `PS2X_VSYNC=1` | Vertical sync: the image changes with the monitor (against stutter with the game at 60; also in the Graphics menu) |
| `PS2X_UNCAPPED=1` | No real-time cap (throughput testing; the game speeds up) |
| `PS2X_PERF=1` | Prints fps, GS and GPU load and where each frame's time goes, every 2 s |
| `PS2X_PIN=0` | Don't pin the four busy threads to separate physical cores (Linux and Windows) |
| `PS2X_GS_GPU=0` | With `PS2X_GS_HW=0`: the old renderer on the CPU only |
| `PS2X_GS_RASTER=0` | GPU compute tiles instead of the rasterizer |
| `PS2X_VU1_THREAD=0` | VU1 on the game thread |

## Other fighters

- **Unlocked:** all 8 Versus fighters (Liu Kang, Kung Lao, Sub-Zero, Scorpion, Baraka, Reptile, Kitana, Johnny Cage), and Sub-Zero and Scorpion in the story character select (the game normally unlocks them after finishing the story with each monk). `MKSM_VERSUS_TODOS=0` in `mksm.ini` restores the original unlocks.
- **Like the Versus fighters:** fighters outside the Versus roster pick up heads, swords and other items with R2 and do the grab (standing and running); L1 with a full fatality bar starts a fatality; specials that R2 or L1 used to hide moved to R1 + button where the fighter has a free slot (bosses without one keep R2 + button: their grab waits a moment); and Kintaro's block counts as a block (tutorials pass). The grab, the fatalities and the attacks of those without moves of their own borrow Kung Lao, loaded in the background when he is not in the game.
- **Story and Ko-op with another fighter:** on a **new game**, on the *Select Difficulty* screen, each player presses **L2/R2** on their own controller (**left/right Shift** on the keyboard for player 1) (held, it keeps scrolling) to pick one of 73 fighters, in the order of the table below; the new fighters (92–100) come after them. The choice is saved with the game and can't be changed afterwards, so bought moves never mix between characters. In the story, specials are **R1 + a button**.

| Group (in list order) | Fighters | Status |
|---|---|---|
| Monks and Versus | Liu Kang, Kung Lao, Sub-Zero, Scorpion, Kitana, Johnny Cage, Baraka, Reptile | Attacks, specials and fatalities (the only ones with fatality animations in the game data) |
| With specials | Shao Kahn, Goro (two), Kano, Shang Tsung, Inferno Scorpion, Ermac (the boss), Kintaro (two) | Their own attacks and specials; Goro stands with his arms spread when idle; Shang Tsung doesn't come back if he vanishes |
| Normal attacks only | Mileena, Jade, Jax, the story versions of the Versus fighters (Scorpion Boss, Baraka Boss, Reptile Boss, Kitana Boss, Sub-Zero Boss, Johnny Cage Boss), Shadow Priest, Orochi Hellbeast, the story enemies (Mercs, Mask Guard, Oni Warlord, Demons, Tarkata, Corpses, Elemental Knight, Living Trees...) and some cut characters (Shokan, Green Tarkata, Banshee) | They attack, no specials; Mileena and Jade move perfectly; the Corpses explode and vanish |
| Attacks, but buggy | Oni (glitches when attacking on the run), Female Ninja, Ninja Wraith, Chan Chan, Nagiri Swamp, Fire Oni, Horned Oni | They attack, with broken animation |
| Borrowed attacks | Noob Saibot, Smoke, Raiden, Kabal, Sonya, the other Shang Tsung, Ermac (Versus), Burning Monk, Order of Light Monk, Armor Lion, the man in a suit | No attacks of their own: Kung Lao's Square, Triangle and Circle with his combos, and his R1 + Square/Triangle/Circle specials (from 1.5; before, they only walked); in the air, Kung Lao's chain (jump + Square, Square...) comes out whole since 2.1.1. Sonya has Jax's moves on all three R1 + button and on L2 + Square, at 1.5× damage since 2.1.1, like the playable bosses (the game files have no moves of hers) |
| Own attacks, added by the runtime | Shiva | Her cut animations had no hit events: Square, Triangle, Circle and R1 + each use hers, and the runtime adds the events that make them hit. No combos or specials |
| Creatures | Crow, Bat | Fly and attack like the enemies; alone they can't finish the story: play them in Ko-op, with the other player on a 100% fighter |
| Cut, barely tested | Turban Guard (shows up yellowish, untextured), Blue Nagiri, Silver Liu Kang, Tarkata Grunt | Load, walk and attack in the tutorial room; the story has not been played with them yet |

- **Ko-op: we recommend one player uses one of the 4 classics** (Liu Kang, Kung Lao, Sub-Zero or Scorpion). Some parts of the story ask for a Brutality or Multality, which only those four are sure to do.
- **Multality and Brutality gates:** a fighter without a Multality or Brutality (Johnny Cage and others) gets past the "perform a Multality/Brutality" gates by entering the arrows; the game cancels the move but the gate opens.
- **Fatalities outside the Versus roster:** with Kung Lao out of the game, fighters outside the Versus roster borrow his fatalities (in Ko-op both of them, one at a time: L1 hands them to whoever presses it): after the Fatality coin (as in the game), fill the bar with combos, press L1 next to an enemy and enter the arrows. After the Multality coin, his two Multalities work too (↑→↓←△ and ←→→←△, full bar). Like in the original game, there are no fatalities in boss fights.
- **Warrior Shrine statues:** talk to a statue three times and it releases enemies (Liu Kang's: three Shao Kahns; Raiden's: Johnny Cage, Jax and Sub-Zero together; Sonya's, from on top of the stone next to it: three Jax; Goro's: a Shokan warrior who hits twice as hard, since Goro himself doesn't fit in the room's model memory; Kano's: three Banshees and three Green Tarkatas; Johnny Cage's: Johnny Cage and his stone double). The third time, the statue says a fight line that mentions Lagando; change it with `FRASE_LIU`, `FRASE_GORO`, `FRASE_KANO`, `FRASE_CAGE`, `FRASE_RAIDEN` or `FRASE_SONYA` in `mksm.ini` (`\n` breaks the line, `0` keeps the game's text). The statues keep responding after the secret Ermac fight.
- **Moves from any fighter:** put a line in `mksm.ini` such as `GOLPE_72_R1Q=0_R1Q` (R1 + Square of fighter 72, Raiden, becomes Liu Kang's R1 + Square, the fireball). Format `GOLPE_<who gets it>_<button>=<donor>_<button>`, with the numbers from the fighter list, buttons `Q` (Square), `T` (Triangle), `O` (Circle), optionally with `R1` or `R2` in front, or `L2` on the receiving side (`L2Q` = L2 + Square). Works for fighters outside the Versus roster. The donor can be anyone in the game; one that is not is loaded in the background as a hidden 4th player, **one per room** (a second one froze the room load). Moves borrowed this way from Versus fighters hit; enemy moves loaded in the background may not (Jax's hit, Jade's staff moves don't). Built in: R1 + Circle of the fighters without moves of their own (except Sonya and Shiva) is Liu Kang's fireball instead of Kung Lao's spin (`GOLPE_53_R1O=0` turns it off for Noob Saibot); Sonya has Jax's Circle on R1 + Square, his Triangle on R1 + Triangle and his Square on L2 + Square (`GOLPE_75_L2Q=0` turns that one off).
- **Fatality gates:** when no player has a fatality (no monk or Versus fighter in the game), the story's "perform a fatality" gates open by themselves. Playable bosses (Shao Kahn, both Goros and both Kintaros) deal 1.5× damage in the story.
- **Block (L2):** the fighter's own block. Shao Kahn blocks normally, and Kintaro's block counts as a block (the L2 tutorial passes); fighters whose move data has no block simply don't block.
- **Left out of the list:** characters that break the camera, can't stand or freeze the game (creatures, trees, giant bosses and some cut characters). They're listed in [`PLANO_PERSONAGENS.md`](PLANO_PERSONAGENS.md).

- **Not perfect yet:** Versus fighters were made for 1-on-1 fights. The move shop, story fatalities and cutscenes (which still show the monks) may not fit. Those without moves of their own borrow Kung Lao's attacks, air attacks, specials and fatalities ([`PLANO_AJUSTES.md`](PLANO_AJUSTES.md)); fixing Goro's idle animation would mean mixing two characters' data packs, which hasn't been figured out yet. Status, character IDs and the game's damage formula: [`PLANO_PERSONAGENS.md`](PLANO_PERSONAGENS.md).
- **Testing:** the Windows portable folder includes `TESTAR.txt`, a step-by-step checklist (RPG, fighters, Ko-op, Versus, saves and online).

## New fighters (Kleber)

<p align="center"><img src="imagens/kleber.png" alt="Kleber" width="400"><br><sub>Kleber (model preview, rendered in Blender).</sub></p>

- **Kleber** is the first truly new character: a 3D model made outside the game (a worn-metal bullet with fists and feet), converted to the PS2 format. Inside, he is a copy of **Liu Kang**: his moves, specials, air attacks, grab and fatalities, with a different model and texture. The original Liu Kang does not change, and both can play together in Ko-op (Liu Kang uses his alternate outfit, as always when the same fighter appears twice).
- **How to play him:** on the *Select Difficulty* screen, L2/R2 until **KLEBER** (after the game's fighters). His files live in `mods/lutadores/` (the portable folders include them) and nothing from the game is changed. A save made with Kleber comes back with him (the number is kept in `lutadores_mc0_slot<n>.ini`, next to `mksm.ini`: copy it with the save).
- **Others already converted (15/12):** Seu Siriguejo (93), Po (94), Caranguejo (95), Formiga (96) and Galinha (97), from 3D models supplied by players, with Liu Kang's moves, and **Lulu (98) with Sub-Zero's** moves, freezes and fatality, **18 (99)** on Shao Kahn's body and **LAGANDO (100)**, the project author's own 3D model, with Liu Kang's moves plus extra ones: L2 + Square/Triangle/Circle are Kung Lao's R1 specials and L3 is Kintaro's R1 + Circle, a jump with a stomp (any fighter can be the base: `"corpo"` in the character's settings; Sub-Zero's body fits about 1,000 triangles). Their prepared models (mesh and texture, nothing from the game) are in `personagens/prontos/`; the fighter files are built on each PC from that player's own copy of the game (the installer does it, or the shortcut below).
- **Add your own:** put a 3D model (`.glb`, `.gltf`, `.fbx`, `.obj`, `.blend`) in `personagens/novos/` and run `personagens/Adicionar personagens.bat` (Windows) or `personagens/adicionar-personagens.sh` (Linux): it shows up after the others, with the next number. Needs Python 3, and Blender for new models. Steps in [`personagens/LEIA.txt`](personagens/LEIA.txt).
- **What the converter handles:** models made of rigid pieces (one bone per piece, joints glued to the neighbour) or of a single skin in T-pose (bones and weights computed from the shape: torso, head, arms from where the body ends, legs below the hip); `.fbx`, `.glb`, `.blend` and, with the "Import Autodesk MAX" Blender extension, `.max`; the model's own textures or flat colours; shape tweaks (wider shell, bigger claws, added legs); models without arms.
- **Moves from other fighters (2.0):** `golpe_l3`, `golpe_l2q`, `golpe_l2t` and `golpe_l2o` in the character's `personagem.json` put a move of another fighter on L3 and on L2 + Square/Triangle/Circle (format `<fighter>_<button>`, e.g. `81_R1O` = Kintaro's R1 + Circle, `1_R1Q` = Kung Lao's R1 + Square). Kung Lao (1) is always loaded; only one other donor fits per room, and in Ko-op its move works only when that fighter is the partner. The game's L2 + X (dodge) stays.
- **Current limits:** on Liu Kang's body, about 5,000 triangles and a 512×512 texture (new fighters have their own 4 MB memory area since 2.0; LAGANDO uses that); everyone moves like Liu Kang (a crab or a chicken still stands and fights like him); in Ko-op with Liu Kang, the HUD shows "LIU KANG" for both; two new fighters on the same body, together in Ko-op, each show their own model but share one HUD name.
- **Testing a new one:** `scripts/teste_lutador_novo.sh <number>` checks, on its own, a new game with the opening video, standing still plus L3 and L2, and Ko-op, and shows who owns each animation played.
- **More characters:** each one is a text file plus two files in `mods/lutadores/`, no recompiling (`regiao=` in the file picks where they start the RPG tree: `sangue`, `pedra`, `espirito` or `furia`); `scripts/lutador_novo.py` builds everything from the prepared model. Step by step in [`GUIA_PERSONAGEM_NOVO.md`](GUIA_PERSONAGEM_NOVO.md) (Portuguese); plan in [`PLANO_LUTADORES_NOVOS.md`](PLANO_LUTADORES_NOVOS.md).

## RPG mode (optional)

An optional mode, chosen only when starting a new game, where experience gives **levels** and each level gives a **point for the passive tree**. The game's own economy does not change: enemies give the same XP and moves cost the same.

- **Turn it on:** Single Player or Ko-op → character → on *Select Difficulty*, put the cursor on **Hard** and press **L3** (**F2** on the keyboard). A gold "RPG" appears next to Hard. In Ko-op, either player can turn it on. RPG games are always Hard, with tougher enemies at the start (+30% damage and +30% health), so the early game is harder than Hard and gets easier as you grow.
- **Levels:** the level comes from all the XP earned (buying moves doesn't lower it). Level 1→2 costs 400 XP, then 480, 560, 640... (each step costs 80 more), up to level 100; the whole story gets you to around level 40. The level, a bar of the XP to the next one and the number (`120/550`) show above the "EXP" counter, in the game's HUD style; a green "+N" blinks when there are points to spend. In Ko-op each player has their own.
- **Dying:** when you die and continue, you lose the XP earned since the last checkpoint (the same the game takes from its "EXP"), but you **never lose a level**: the loss stops at the start of your current level. Replaying a stage and earning XP again from the same enemies still counts. Loading a save also brings the RPG back to what was saved. `RPG_PERDE_XP_AO_MORRER=0` turns the loss off.
- **Passive tree:** 1 point per level and 1 more per story boss defeated. There are 744 nodes: each branch splits in two, neighboring branches are linked by bridges, an outer ring joins the regions, and every stretch offers **two paths with different stats** (e.g. Strength or Leech in Blood). The tree has four regions: **Blood** (damage and life steal), **Stone** (defense and health), **Spirit** (regeneration and XP) and **Fury** (combos and specials). Each fighter starts in their own region, and you can only take a node linked to one you already have. Small nodes give modest bonuses, notables stronger ones, and the **keystones** at the ends change how you play at a cost (e.g. Blood Pact triples life steal and turns regeneration off; Stone Skin takes 40% off damage taken and 25% off damage dealt). Eight ends give **active skills** used in a fight with **L3** ([list below](#active-skills)): they last a few seconds and then recharge; the HUD shows the one on L3 under the health bar. Movement speed is never touched, so moves, combos and hit boxes stay the original.
- **Taking nodes:** Select pause → **R3** (or **F1**) → **Tree** tab (opens there when you have points). D-pad or left stick picks, X takes, right stick, L2/R2 or the mouse wheel zoom (out to the whole tree), dragging moves the map; the path you took stays lit. Small nodes are colored by the stat they give (legend in the corner). Picking a node out of reach shows the shortest path to it as a gold dashed line with its cost, and X takes the whole path. The **RPG** tab shows the effect summary and the current difficulty. **Respec** the whole tree: once per save, plus once more when you open the final room. In Ko-op each player has their own tree: player 2 opens the window with R3 on the second controller.
- **Growing difficulty:** enemies get stronger with each boss defeated and each coin (Fatality, Multality, Brutality); bosses get extra health.
- **Saves:** a save made in RPG mode stays RPG. The *Load Game* screen tags it "RPG · Level N". The RPG data lives next to `mksm.ini` in `rpg_mc0_slot<n>.ini` (one per save slot); the memory card save itself is untouched and still opens without the mode. Copy those files along with `mc0/` when you back up.
- **Tuning:** the tree is written to `arvore_rpg_padrao.txt` next to `mksm.ini`; copy it to `arvore_rpg.txt` and edit it to change nodes and numbers. The XP curve and enemy strength are `RPG_*` keys in `mksm.ini` (listed at the top of [`scripts/jogar.sh`](scripts/jogar.sh)). With the mode off, the game runs exactly as the original.
- Design, addresses and test status: [`PLANO_RPG.md`](PLANO_RPG.md) and [`PLANO_ARVORE.md`](PLANO_ARVORE.md).

<a id="active-skills"></a>

### ⚡ Active skills

Two per region, at the tree's ends. The first one you take goes straight to **L3**. To change it, press **X** on the tree over a power you already have: it goes to L3 (X again takes it off); the RPG tab also swaps it. Using one shows its name in big letters, and the HUD turns green (ready), yellow (active) or gray (recharging).

| Skill | Region | What it does | Lasts | Cooldown |
|---|---|---|:-:|:-:|
| 🩸 Blood Frenzy | Blood | +25% damage and heals 10% of damage dealt | 8 s | 40 s |
| 🗡️ Hungry Blade | Blood | weakened enemies (below 20% health) take double damage, and kills heal 5% | 10 s | 45 s |
| 🛡️ Iron Skin | Stone | 70% less damage taken | 6 s | 45 s |
| 💚 Second Wind | Stone | heals 30% of health instantly | instant | 60 s |
| 🧘 Meditation | Spirit | regenerates 3% of health per second | 8 s | 50 s |
| ✨ Show Off | Spirit | double XP | 15 s | 60 s |
| 🔥 Awakened Fury | Fury | 50% more damage | 8 s | 45 s |
| 📣 War Cry | Fury | +25% damage and 20% less damage taken, for both players in Ko-op | 10 s | 60 s |

<a id="online"></a>

## 🎮 Online Ko-op (beta, since 2.1)

Two PCs play Ko-op over the network as if on the same couch: each PC runs the whole game and they exchange only the buttons of each frame (lockstep), so each one's picture and sound are perfect and the delay is the same for both (2 frames, ~33 ms, on a normal connection). Linux with Windows works.

- **Both need:** this same version and their own copy of the game (the ISO). The host is player 1; the guest is player 2 and plays with the host's memory card and settings (in a copy: the guest's own card is untouched).
- **Host:** in the game, **F1 → Online tab → Host** (X twice: the game restarts and waits for your friend), or `jogar-online.sh hospedar` (Linux) / `Jogar-online.bat` → H (Windows). The window shows the **invite code** (already copied): send it to your friend (WhatsApp, Discord...) and wait with it open. Each room has a new code.
- **Join:** **F1 → Online → Join**, or `jogar-online.sh entrar` / `Jogar-online.bat` → E. The game restarts and asks for the invite code: paste it with **Ctrl+V**. That is all: since 2.2 there is no code to send back (it only shows if the services that introduce the two PCs are down).
- **Same network (or with UDP port 47800 open, or over IPv6):** you can join directly by the address shown in the host's window (`entrar 192.168.0.10`), without a code.
- **First screens:** from the memory card message to the character select, only the host presses the buttons, so the two never swap characters. After that, each has their own.
- **RPG mode:** works as in couch Ko-op. Either player turns it on (L3 or F2 on Hard), each has their own tree, and the host's new fighters and tree file go to the guest by themselves.
- **On screen:** host/guest, ping and delay at the bottom. The delay follows the ping and changes by itself in the middle of a match (2 frames up to ~40 ms of ping, 4 at ~90 ms, 7 at ~180 ms; tested with 10% of the packets lost and with the connection getting worse midway: it goes up in ~2 s and comes down slowly when the connection improves). If one of the PCs is weak, it shows fewer pictures and the game keeps its normal speed for both. If the two games ever diverge, "DESYNC" shows for a moment while the host sends the memory pages that differ (about a tenth of a second); report it with the log if it keeps coming back.
- **Firewall:** on Windows, the game itself asks for permission, again and again until you accept: press Enter and click **Yes** (without the administrator password, Backspace goes on anyway). On Linux, the invite code normally needs nothing. For a friend to join **by address** on a Linux with a firewall on (`ufw` is on by default in several distributions), open the port once: `sudo ufw allow 47800/udp` (or just the home network: `sudo ufw allow from 192.168.0.0/24 to any port 47800 proto udp`); `jogar-online.sh hospedar` reminds you.
- **When one leaves:** the other is told and keeps playing alone.
- **Different versions:** if the two open different versions of the game, both windows say so and the game does not connect.
- **Limits of this version:** both games start together, from the menu (you cannot join in the middle of a match); with CGNAT on both sides (some 4G and ISPs) the direct connection may fail: the window says so, and the free way out is for both to install [Tailscale](https://tailscale.com/download) and open a new room. If it does not connect, `online.log`, next to `mksm.ini`, tells why. Details and tests: [`PLANO_ONLINE.md`](PLANO_ONLINE.md).

<a id="languages"></a>

## 🌐 Languages

English (default), Portuguese and Spanish, picked on the **first line of the Graphics menu** ("Idioma / Language", R3 in menus and the pause, or F1). It switches right away, no restart.

| What changes | Examples |
|---|---|
| The game's text menus | pause, options, save and load, difficulty select |
| Start menu | fighter stats and move list, with the descriptions |
| Messages and tutorials | new abilities, stage goals, locked doors, unlocks, statue captions |
| RPG screens | R3 menu, tree, skills and HUD |

Places and maps, the MK callouts ("Finish Him!"), loading tips, enemy names and the credits change too. In Portuguese, the character dialogue and narration are translated too (by Lagando); in Spanish they stay in English. Move and fighter names stay in English, the audio and the movies, and the main menu items (which are images). The game font has the accents and Spanish ñ, ¿ and ¡, but not ã or õ: in Portuguese they show without the tilde.

**More languages, no rebuild:** everything comes from text files in the `idiomas/` folder next to `mksm.ini`, which the game creates by itself:

- `en_modelo.txt`, `pt_modelo.txt` and `es_modelo.txt`: the bundled translations, to use as a template.
- `jogo_original.txt`: every game text with its number, read from your own game (do not share it).
- **New language:** copy `en_modelo.txt` to `<code>.txt` (e.g. `fr.txt`), change `@nome` and translate the right side of each line; game texts go in the same file as `0x<number> = <text>`. It shows up in the menu on the next start.
- **Fix an existing language:** create `pt.txt` or `es.txt` with just the lines you want to change.
- **Dialogue and narration:** the game creates `falas_pt.json`, `falas_es.json` (and one per new language) with the 128 dialogue and narration lines that stay in English: the number, the original text and an empty `"traducao"`. Whoever holds the rights fills in `"traducao"` and restarts the game. The file is never overwritten; if the JSON has an error, the log names the line and nothing from it is applied.

## How the repository is organized

PS2Recomp is **not vendored**. `scripts/aplicar_patches.sh` clones it at the commit in [`patches/UPSTREAM_COMMIT`](patches/UPSTREAM_COMMIT) and applies [`patches/runtime_atual.diff`](patches/runtime_atual.diff) plus the new files listed in [`patches/arquivos.txt`](patches/arquivos.txt). The `PS2Recomp/` folder that results is ignored by git; you work there and run `scripts/atualizar_patches.sh` to bring your changes back into `patches/`.

| Path | What it is |
|---|---|
| `sm.toml` | PS2Recomp configuration for this game (function stubs, overrides, idle loops) |
| `patches/` | Our changes to the PS2Recomp runtime, IOP, recompiler and tests |
| `scripts/` | Build, patch and test helpers |
| [`ARQUITETURA.md`](ARQUITETURA.md) | Architecture: threads, locks, the path of a frame, timing, game traps, testing without booting the game. **Start here.** |
| [`ROTEIRO.md`](ROTEIRO.md) | Roadmap: today's status, the tests still to do and the priorities of every plan, in order |
| [`PLANO_DESEMPENHO.md`](PLANO_DESEMPENHO.md) | Performance and image: tasks, measurements and the test routines |
| [`PLANO_WINDOWS.md`](PLANO_WINDOWS.md) | Windows performance: measurements on real Windows and on Wine |
| [`PLANO_ONLINE.md`](PLANO_ONLINE.md) | Online Ko-op: lockstep, deterministic mode, internet without router setup, tests |
| [`PLANO_RPG.md`](PLANO_RPG.md) | The optional RPG mode: design, game addresses, test status |
| [`PLANO_ARVORE.md`](PLANO_ARVORE.md) | The RPG passive tree, the active skills and the difficulty |
| [`PLANO_PERSONAGENS.md`](PLANO_PERSONAGENS.md) | Extra fighters: unlocks, character IDs, damage formula, what works in the story |
| [`PLANO_AJUSTES.md`](PLANO_AJUSTES.md) | Fixes and extras requested in the 2026-12-03 tests (moves, finishers, Warrior Shrine statues) |
| [`PLANO_LUTADORES_NOVOS.md`](PLANO_LUTADORES_NOVOS.md) | New fighters on new numbers (92 and up), without replacing the game's |
| [`PLANO_KLEBER.md`](PLANO_KLEBER.md) | Kleber, the first new fighter: model and texture formats, converter |
| [`GUIA_PERSONAGEM_NOVO.md`](GUIA_PERSONAGEM_NOVO.md) | Recipe for putting a new 3D character in the game |
| [`PLANO_JOGADOR3.md`](PLANO_JOGADOR3.md) | A real third player, base for a 3rd/4th player (paused) |
| [`PLANO_CORRECOES.md`](PLANO_CORRECOES.md) | Fixes: debug save state, Wu Shi freeze, HUD, darkening and the slow Sub-Zero fight (done); stuck texture (waiting for a save) |
| [`PLANO.md`](PLANO.md) | History: the investigation log up to 13/11, with the evidence for each fix |
| [`MODDING.md`](MODDING.md) | Game addresses and formats (level select, stages, moves, animations, `GAMEDATA.WAD`, bloom...) |
| [`ESTADO.md`](ESTADO.md) | Technical state, the log (newest first) and how to publish a version |
| `notas/` | The text of each published version and investigation notes |

The technical documents are in Portuguese. Issues and pull requests in English or Portuguese are both welcome.

## Contributing

See [`CONTRIBUTING.md`](CONTRIBUTING.md). In short: never commit game data, keep the renderer bit-exact (there are replay tests for that), and keep the docs in sync with the code.

## License

[GPL-3.0](LICENSE), the same as PS2Recomp, from which `patches/` derives.

## Credits

- **[Lagando](https://github.com/lagando)**: static recompilation, runtime fixes, RPG mode, extra fighters, statue fights and everything else in this project. Site: [lagando.com.br/shaolinmonks](https://lagando.com.br/shaolinmonks/).
- [PS2Recomp](https://github.com/ran-j/PS2Recomp) by ran-j: the recompiler and runtime this project builds on.
- *Mortal Kombat: Shaolin Monks* © Midway / Warner Bros. Interactive Entertainment. This is a non-commercial fan project with no affiliation to the rights holders.
