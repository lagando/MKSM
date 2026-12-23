# ShaolinMonks RPG 2.1

## Online Ko-op (beta)

- **Play Ko-op with a friend over the network.** Each PC runs the whole game and the two exchange only the buttons of each frame (lockstep): perfect picture and sound on both sides, and the same delay for both (2 frames, ~33 ms, on a normal connection; raised automatically on a slow one). Linux and Windows play together.
- **No router setup:** the host's window shows an **invite code** (already copied); the friend joins with it and sends back a **reply code**, which the host pastes with Ctrl+V. On the same network you can also join by address.
- **Start:** in the game, **F1 → Online tab → Host or Join** (the game restarts in online mode; to join, paste the invite code with Ctrl+V), or `jogar-online.sh` (Linux) / `Jogar-online.bat` (Windows). Both need this version and their own ISO. The guest plays with the host's memory card and settings, in a copy.
- **Slow connections:** the delay follows the ping (2 frames up to ~40 ms, 4 at ~90 ms, 7 at ~180 ms), tested with up to 10% of the packets lost, and changes by itself during the match: when the connection gets worse it goes up in about 2 seconds, and it comes down slowly when it improves. When one PC is slower, the faster one stretches its frames by a few milliseconds and no longer races to catch up after waiting (with a much slower guest in a test, the longest gap between frames dropped from 92 to 59 ms).
- **A slower PC no longer slows both games down.** Offline, a PC that cannot hold 60 frames/s skips frames and the game keeps its speed; online it used to put both games in slow motion. Now the slower PC asks, together with its buttons, for the frames it needs to skip, and both games skip the same ones (tested with two games sharing one PC, about 26 frames/s each: the game kept its normal speed instead of running at under half).
- **Smoother online mode:** the memory check no longer takes 1.5 ms in one go every second, the sound voices cost a little less on the game thread, and the PGO training of both builds now includes an online session.
- **On screen:** host/guest, ping and delay; a DESYNC warning if the two games ever diverge, which fixes itself: the host sends the few memory pages that differ (a pause of about a tenth of a second).
- **Different versions say so:** if the two PCs opened different versions, both waiting screens now tell you to use the same version (before, the guest just kept "connecting").
- **Limits:** both games start together from the menu; with CGNAT on both sides the code connection may fail (use IPv6 or an open UDP port 47800).

## Fighters

- **Sonya fights with Jax's moves** on R1 + Square, R1 + Triangle and R1 + Circle, and his Square also on L2 + Square, as requested (they hit: measured against the Onis). The game files have no moves of her own: only a standing and a kneeling pose.
- **Borrowed moves from story fighters hit harder:** Jax's moves in Sonya's hands deal 1.5× damage in the story, like the playable bosses (they were made to hit the player; measured on an Oni: Jax's Triangle 10 → 15, his Square 20 → 30 on each Oni).
- **Air chains for fighters with Kung Lao's moves:** jump + Square, Square... now chains in the air like Kung Lao (before they gave only the first hit; measured with Sonya, and the same fix covers every fighter using Kung Lao's moves). The game read the timing of borrowed moves from the wrong fighter's table.
- **Any move on L2 + a button:** `GOLPE_<fighter>_L2Q` (also `L2T`, `L2O`) in `mksm.ini` puts another fighter's move on L2 + Square (Triangle, Circle) for fighters outside the Versus roster.
- **New fighters can pick where they start the RPG tree:** `regiao=` in their registry file (`sangue`, `pedra`, `espirito` or `furia`).

## Fixes

- **Esc no longer closes the game.** It closes the R3/F1 window, as the help said; the game closes with the window's close button.
- **Windows:** the game's random numbers now follow the same sequence as on Linux.

## Performance

- Unchanged offline on Linux and Windows (measured against 2.0 on the same route). The Windows build is trained (PGO) on the new code.
