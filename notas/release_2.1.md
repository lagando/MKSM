# ShaolinMonks RPG 2.1 (rascunho)

## Online Ko-op (beta)

- **Play Ko-op with a friend over the network.** Each PC runs the whole game and the two exchange only the buttons of each frame (lockstep): perfect picture and sound on both sides, and the same delay for both (2 frames, ~33 ms, on a normal connection; raised automatically on a slow one). Linux and Windows play together.
- **No router setup:** the host's window shows an **invite code** (already copied); the friend joins with it and sends back a **reply code**, which the host pastes with Ctrl+V. On the same network you can also join by address.
- **Start:** `jogar-online.sh` (Linux) or `Jogar-online.bat` (Windows). Both need this version and their own ISO. The guest plays with the host's memory card and settings, in a copy.
- **On screen:** host/guest, ping and delay; a DESYNC warning if the two games ever diverge, which fixes itself: the host sends the few memory pages that differ (a pause of about a tenth of a second).
- **Limits:** both games start together from the menu; with CGNAT on both sides the code connection may fail (use IPv6 or an open UDP port 47800).

## Fixes

- **Windows:** the game's random numbers now follow the same sequence as on Linux.

## Performance

- Unchanged offline on Linux and Windows (measured against 2.0 on the same route). The Windows build is trained (PGO) on the new code.
