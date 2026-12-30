# ShaolinMonks RPG 2.2.1

## Controllers

- **Windows: PS4, PS5 and Switch controllers now work wirelessly with Steam open.** Steam switches a wireless controller to another way of talking, which the game could not read: the controller showed as connected, but no button got through, not even on the button mapping screen. The game now reads these controllers directly.
- **Windows: generic USB controllers now work.** Many cheap ones showed as connected but no button got through. If a button comes out in the wrong place, fix it in F1, *Controls* tab: each controller model keeps its own layout, and your other controllers do not change.
- **Linux: two PS4/PS5 controllers work in Ko-op.** Linux lists each one as three devices (buttons, motion sensor, touchpad), and some laptops' touchpads and gaming mice count too. The game only looked at the first four, so the second controller could be left out.
- **Linux: controllers the game does not know now work too.** They showed as connected but no button got through, as on Windows.
- **Swap controllers just by picking up another one.** When one person is playing (story, menus, online), the last controller you pressed is yours, also in the middle of a fight. In local Ko-op and Versus each player keeps their own until it disconnects.
- **In local Ko-op, whoever confirms the menu is player 1.** Before, if the second controller confirmed it, the characters came out swapped.
- **Windows, with DS4Windows open:** the game uses the Xbox controller it creates, so one controller does not become both players.
- **2.2.1 and 2.2 play online together:** what the two PCs exchange did not change. All of the above works the same online, for the host and for the guest.

## Sound

- **The static on the right side of the music is gone** ([#2](https://github.com/lagando/MKSM/issues/2)). It started at random while playing and stayed until the game was restarted, with either renderer. The game itself sometimes lost count of the right channel; now both channels always move together.
- Online, the fix works when both players have 2.2.1. With a 2.2 player the game still connects and stays in sync, without it.

## Keyboard

- **F1, the arrow keys, Enter, Page Up/Page Down and Esc always work in the settings window,** whatever device or key mapping is chosen, so you can always get back and fix a controller. Quick taps no longer get lost while the game is loading or on slow PCs.

## Updating

Unpack 2.2.1 in a **new folder** and run the installer there. To keep your saves, copy these from the old portable folder (`portatil/MKSM-linux` or `portatil/MKSM-windows`) to the new one: `jogo/mc0`, `mksm.ini`, and the `rpg_mc0_slot*.ini` and `lutadores_mc0_slot*.ini` files.
