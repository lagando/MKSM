# ShaolinMonks RPG 2.1 (rascunho)

## Online Ko-op (beta)

- **Play Ko-op with a friend over the network.** Each PC runs the whole game and the two exchange only the buttons of each frame (lockstep): perfect picture and sound on both sides, and the same delay for both (2 frames, ~33 ms, on a normal connection; raised automatically on a slow one). Linux and Windows play together.
- **No router setup:** the host's window shows an **invite code** (already copied); the friend joins with it and sends back a **reply code**, which the host pastes with Ctrl+V. On the same network you can also join by address.
- **Start:** in the game, **F1 → Online tab → Host or Join** (the game restarts in online mode; to join, paste the invite code with Ctrl+V), or `jogar-online.sh` (Linux) / `Jogar-online.bat` (Windows). Both need this version and their own ISO. The guest plays with the host's memory card and settings, in a copy.
- **Slow connections:** the delay follows the ping (2 frames up to ~40 ms, 4 at ~90 ms, 7 at ~180 ms), tested with up to 10% of the packets lost. When one PC is slower, the faster one stretches its frames by a few milliseconds and no longer races to catch up after waiting (with a much slower guest in a test, the longest gap between frames dropped from 92 to 59 ms).
- **On screen:** host/guest, ping and delay; a DESYNC warning if the two games ever diverge, which fixes itself: the host sends the few memory pages that differ (a pause of about a tenth of a second).
- **Limits:** both games start together from the menu; with CGNAT on both sides the code connection may fail (use IPv6 or an open UDP port 47800).

## Fixes

- **Esc no longer closes the game.** It closes the R3/F1 window, as the help said; the game closes with the window's close button.
- **Windows:** the game's random numbers now follow the same sequence as on Linux.

## Performance

- Unchanged offline on Linux and Windows (measured against 2.0 on the same route). The Windows build is trained (PGO) on the new code.
