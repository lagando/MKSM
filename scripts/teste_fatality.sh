#!/usr/bin/env bash
# Testa a fatality (ou a Multality e a Brutality) a partir de um save state, sem jogar. Copia o save e grava nele o nível dos
# golpes finais (save+0x4BE0: 1 fatality, 2 + Multality, 3 + Brutality), os bits das moedas (save+0x4BE4: 1, 129, 2177) e a
# barra (save+0x4BB8, e +0x60 para o jogador 2). Roda o jogo com o L1 e as setas em MKSM_AUTO_HOLD, em várias tentativas: depois
# de uma fatality a barra zera e o L1 seguinte não abre outra. No fim mostra a barra, a EXP e a vida dos inimigos.
# Saves com Onis são instáveis: na maioria das rodadas um Oni agarra o jogador logo depois de carregar; repita.
# Um save perto de um Oni com qualquer lutador: jogo novo com MKSM_SALA=0x61 MKSM_LUTADOR=n (ARQUITETURA.md §6).
# uso: [RAIZ=raiz com PS2Recomp/ e extraido_full/] scripts/teste_fatality.sh SAIDA SAVE SETAS [nivel=1] [barra=400] [segundos=45] [tentativas=4]
#   SETAS: letras u d l r e o botão final (q t o). Ex.: rrrrq (→→→→□, a 1ª fatality do Kung Lao), urdlt (Multality), lluuo (Brutality)
set -uo pipefail
AQUI=$(cd "$(dirname "$0")" && pwd)
RAIZ=$(cd "${RAIZ:-$AQUI/..}" && pwd)
[[ $# -ge 3 ]] || { sed -n '2,10p' "$0" >&2; exit 2; }
OUT=$(mkdir -p "$1" && cd "$1" && pwd); SAVE=$2; SETAS=$3; NIVEL=${4:-1}; BARRA=${5:-400}; T=${6:-45}; N=${7:-4}
BITS=$([[ $NIVEL -ge 3 ]] && echo 2177 || { [[ $NIVEL -ge 2 ]] && echo 129 || echo 1; })
python3 -I - "$SAVE" "$OUT/savestate.bin" "$NIVEL" "$BITS" "$BARRA" <<'PY'
import struct, sys
d = bytearray(open(sys.argv[1], 'rb').read()); i = d.find(b'EE.RAM')
if i < 0: sys.exit('sem EE.RAM: não é um save state do MKSM')
b = i + 16; save = struct.unpack_from('<I', d, b + 0x4D8B80)[0]
struct.pack_into('<I', d, b + save + 0x4BE0, int(sys.argv[3])); struct.pack_into('<I', d, b + save + 0x4BE4, int(sys.argv[4]))
for j in (0, 1):
    struct.pack_into('<f', d, b + save + 0x4BB8 + 0x60 * j, float(sys.argv[5]))
open(sys.argv[2], 'wb').write(d)
PY
# L1 aos 15,3 s (o save carrega aos 15) e a cada 5 s; as setas 1,9 s depois do L1 (a pose do FINISH HIM leva ~40 quadros), a cada 0,25 s
H=$(python3 -I -c "
import sys
s, n = sys.argv[1], int(sys.argv[2]); h = []
for k in range(n):
    L = 15.3 + 5 * k; h.append(f'1@{L:.2f}-{L + 0.1:.2f}'); t = L + 1.9
    for c in s: h.append(f'{c}@{t:.2f}-{t + 0.1:.2f}'); t += 0.25
print(','.join(h))" "$SETAS" "$N")
: > "$OUT/mksm.ini"
timeout 5 kscreen-doctor --dpms on >/dev/null 2>&1 || true # com a tela apagada a janela do jogo não abre
( cd "$OUT" && MKSM_INI=$OUT/mksm.ini MKSM_SAVESTATE=1 MKSM_SAVESTATE_IGNORE_EXE=1 MKSM_SKIP_INTRO=1 \
    MKSM_SAVESTATE_AUTO="load@15,save@$((T - 3))" MKSM_AUTO_HOLD="$H" \
    timeout "$T" "$RAIZ/PS2Recomp/out/build/ps2xRuntime/ps2EntryRunner" "$RAIZ/extraido_full/SLUS_210.87" > log.txt 2>&1 )
python3 -I - "$OUT/savestate.bin" <<'PY'
import struct, sys
d = open(sys.argv[1], 'rb').read(); i = d.find(b'EE.RAM'); r = d[i + 16:]
u = lambda a: struct.unpack_from('<I', r, a & 0x3FFFFFF)[0]
f = lambda a: struct.unpack_from('<f', r, a & 0x3FFFFFF)[0]
h = lambda a: struct.unpack_from('<h', r, a & 0x3FFFFFF)[0]
save = u(0x4D8B80); inimigos = []
for k in range(3, 16):
    o = 0x5E3780 + k * 0x33C0; st = u(o + 0x210)
    if h(o + 0x1E0E) > 1 and 0x80000 <= st < 0x4000000:
        inimigos.append(f'{h(o + 0x1E0E)}:{u(st + 0x398)}/{u(st + 0x3A0)}')
print(f'barra j1 {f(save + 0x4BB8):.0f} j2 {f(save + 0x4BB8 + 0x60):.0f} | EXP j1 {u(save + 0x4BA4)} | '
      f'gerente do Kung Lao {u(0x5BB2B8 + 0x610)} | inimigos {" ".join(inimigos) or "-"}')
PY
