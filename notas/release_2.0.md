# ShaolinMonks RPG 2.0

## Extra moves for the new fighters

- **L3 and L2 + Square / Triangle / Circle** can each fire a move borrowed from another fighter. The game's own L2 + X (dodge) stays as it is.
- **LAGANDO:** L2 + Square, Triangle and Circle are Kung Lao's R1 + Square, Triangle and Circle specials (the hat throw and the spin among them), and **L3 is Kintaro's R1 + Circle** (he jumps and comes down with a stomp). Everything else is still Liu Kang's.
- **RPG mode:** the RPG tab picks whether L3 fires the fighter's special move or an ability. R3 stays the game's camera.
- **Ko-op:** Kintaro's L3 works fully only with Kintaro as the partner. With Kung Lao as the partner it only jumps, and with other partners it does nothing (loading Kintaro together with the hidden Kung Lao froze the room). The L2 moves always work.
- **LAGANDO remade:** 5,000 triangles, a 512×512 texture and a torso that follows the spine, so the shirt no longer looks stiff in the guard.
- **Make your own:** `golpe_l3`, `golpe_l2q`, `golpe_l2t` and `golpe_l2o` in the fighter's `personagem.json` (format `<fighter>_<button>`, e.g. `81_R1O` = Kintaro's R1 + Circle, `1_R1Q` = Kung Lao's R1 + Square). Kung Lao is the free donor: he is always loaded. Only one other fighter fits per room.

## Fixes

- **New fighters no longer freeze on LOADING.** LAGANDO froze now and then, and every time the opening video had played before the new game.
- **LAGANDO no longer keeps jumping by himself.** He was taking his move donor's (Kintaro's) stance, which is much taller.
- **Liu Kang in Ko-op with a partner from outside Versus** (Kintaro, Jade, Shao Kahn…) was playing with Kung Lao's moves, depending on the room. He now has his own. LAGANDO had the same problem.
- **Bosses as player 2 in Ko-op** animated with Kung Lao's skeleton: Kintaro stood in a T-pose with his extra arms straight, and Shao Kahn's animations were mixed up. Fixed.
- **Picking Liu Kang after playing LAGANDO** in a new game, without the fighter panel, loaded LAGANDO again. Fixed.
- **Borrowed moves play their follow-up:** Kintaro's stomp after the jump used to be missing.

## Performance

- **The VU1** (the PS2 unit that draws the 3D) is faster. In the Sub-Zero fight it went from 14.1 to 11.9 ms per frame on Linux, and from about 47 to 49 frames per second under Wine. The Windows build is trained (PGO) on the new code.

## Known limits

- **Kintaro jumps with generic human animations:** his extra arms stay straight during the jump. This comes from the game's data.
- **Kung Lao's spin** (LAGANDO's L2 + Circle) keeps going until you press another button, as it does for Kung Lao.
- **Hat, then L3:** right after the hat throw (L2 + Square), an L3 spends about 3 s in Kung Lao's stance before Kintaro's move.

## For modders

- **`scripts/teste_lutador_novo.sh <number>`** checks a new fighter in the three situations that hid bugs this time: a new game with the opening video, standing still plus L3 and L2, and Ko-op (`PARCEIRO=` picks the partner). It shows whether the room loaded, whether the fighter stays on the ground, and who owns each animation played.
- **`MKSM_DIAG_ANIM=1`** prints both players' animation and height every 10 frames of a fight.

## Install

- The 9 new fighters (92–100) now come **ready in the zip** (`mods/lutadores/`): no Python or Blender needed. Python and Blender are only for adding your own model (`personagens/novos/`).

## Everything else

Everything from [1.9](https://github.com/lagando/MKSM/releases/tag/v1.9).
