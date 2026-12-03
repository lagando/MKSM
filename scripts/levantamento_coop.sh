#!/usr/bin/env bash
# Confere os enxertos de golpes no Ko-op sem jogar: para cada par (MKSM_LUTADOR=a,b), jogo novo em Ko-op até a sala
# (~2 min cada, um jogo por vez), dois saves (o jogo seguiu) e, para cada jogador: bloco, nós da lista em pé, laço e golpes do
# Kung Lao emprestados (0xD8000–0xDC000); e o bloco no gerente de golpes finais do Kung Lao (fatality emprestada).
# Sem pares, faz quatro que cobrem os casos: Kintaro + Sonya, Goro + Raiden, Jade + Liu Kang, Sonya + Kung Lao.
# uso: [RAIZ=raiz com PS2Recomp/ e extraido_full/] [MANTER=1] scripts/levantamento_coop.sh SAIDA [a,b...]
set -uo pipefail
AQUI=$(cd "$(dirname "$0")" && pwd)
RAIZ=$(cd "${RAIZ:-$AQUI/..}" && pwd)
EXE=$RAIZ/PS2Recomp/out/build/ps2xRuntime/ps2EntryRunner
ELF=$RAIZ/extraido_full/SLUS_210.87
[[ $# -ge 1 ]] || { sed -n '2,7p' "$0" >&2; exit 2; }
OUT=$(mkdir -p "$1" && cd "$1" && pwd); shift
PARES=("$@")
[[ ${#PARES[@]} -gt 0 ]] || PARES=(81,75 47,72 67,0 75,1)
# menu principal: baixo e X no Ko-op, o controle 2 entra com X, baixo na dificuldade; depois X/Start em ciclo até a sala
H=$(python3 -c "
h = ['d@15-15.2', 'x@17-17.2', 'x@21-21.2', 'd@28-28.2', 'x@32-32.2']
for t in range(36, 91, 3):
    h += [f'x@{t}-{t}.2', f's@{t + 1}.5-{t + 1}.7', f's@{t + 2}.0-{t + 2}.2']
print(','.join(h))")
for par in "${PARES[@]}"; do
    D=$OUT/$par
    mkdir -p "$D"
    : > "$D/mksm.ini"
    ( cd "$D" && MKSM_INI=$D/mksm.ini MKSM_LUTADOR=$par MKSM_AUTO_PAD=xs MKSM_AUTO_PAD_UNTIL=14 MKSM_PAD_CLOCK=reads MKSM_SKIP_INTRO=1 \
        MKSM_AUTO_HOLD="$H" MKSM_AUTO_HOLD_P2="x@23-23.2" MKSM_SAVESTATE=1 MKSM_SAVESTATE_AUTO="save@110,save@125" \
        timeout 135 "$EXE" "$ELF" > log.txt 2>&1 )
    printf '%-6s saves=%s ' "$par" "$(grep -ac 'Save state salvo' "$D/log.txt")"
    if [[ -f $D/savestate.bin ]]; then
        python3 -I - "$D/savestate.bin" <<'PY'
import struct, sys
d = open(sys.argv[1], 'rb').read(); i = d.find(b'EE.RAM'); r = d[i + 16:]
u = lambda a: struct.unpack_from('<I', r, a & 0x3FFFFFF)[0]
s = u(0x4D8B80); out = [f'modo {u(s + 0x88)}']
for j in (0, 1):
    o = 0x5E6B40 + j * 0x33C0
    blk = struct.unpack_from('<h', r, o + 0x1E0E)[0]
    n, seen, loop = u(0x5CCF88 + blk * 0x6C), [], False
    while n and len(seen) < 600:
        if n in seen:
            loop = True
            break
        seen.append(n); n = u(n + 0x24)
    kl = sum(1 for x in seen if 0xD8000 <= x < 0xDC000)
    out.append(f'j{j + 1} bloco {blk} {len(seen)} nós laço {"SIM" if loop else "não"} emprestados {kl}')
out.append(f'gerente do Kung Lao {u(0x5BB2B8 + 0x610)}')
print(' | '.join(out))
PY
    else
        echo "sem save state (travou ou não chegou à sala; log em $D/log.txt)"
    fi
    grep -a "\[rpg\]\|Segmentation" "$D/log.txt" | sort -u | head -3 | sed "s/^/   /" || true
    [[ -n ${MANTER:-} ]] || rm -f "$D/savestate.bin"  # MANTER=1 guarda o save do fim (para testar a partir dele)
done
