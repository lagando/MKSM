#!/usr/bin/env bash
# Confere os enxertos de golpes dos lutadores fora do Versus sem jogar: para cada lutador, jogo novo com
# MKSM_LUTADOR=n até a primeira sala (~1 min cada, um jogo por vez), save state lá e uma linha do
# `ler_savestate.py SAVE enxertos` (laço, item, agarrão, agarrão correndo, listas e golpes próprios de R2/L1/R1). Grava
# outro save 4 s depois e confere que nada mudou (os enxertos rodam a cada quadro: um que duplicasse nós cresceria).
# Rode depois de mexer nos enxertos (mksm_rpg.cpp). Sem lutadores, faz os 59 de fora do Versus (~75 min).
# uso: [RAIZ=raiz com PS2Recomp/ e extraido_full/] scripts/levantamento_enxertos.sh SAIDA [n...]
set -uo pipefail
AQUI=$(cd "$(dirname "$0")" && pwd)
RAIZ=$(cd "${RAIZ:-$AQUI/..}" && pwd)
EXE=$RAIZ/PS2Recomp/out/build/ps2xRuntime/ps2EntryRunner
ELF=$RAIZ/extraido_full/SLUS_210.87
[[ $# -ge 1 ]] || { sed -n '2,6p' "$0" >&2; exit 2; }
OUT=$(mkdir -p "$1" && cd "$1" && pwd); shift
LUTADORES=("$@")
# kFighters (ps2_runtime.cpp) menos os 8 do Versus
[[ ${#LUTADORES[@]} -gt 0 ]] || LUTADORES=(64 47 57 54 62 55 68 81 58 66 67 74 52 56 59 65 69 71 27 30 16 26 9 31 36 10 11 12 13 14
    86 8 18 29 19 17 28 43 2 42 15 7 20 24 34 33 37 53 70 72 73 75 63 85 76 77 5 6 23)
for n in "${LUTADORES[@]}"; do
    D=$OUT/$n
    mkdir -p "$D"
    : > "$D/mksm.ini"
    ( cd "$D" && MKSM_INI=$D/mksm.ini MKSM_LUTADOR=$n MKSM_PAD_CLOCK=reads MKSM_SKIP_INTRO=1 MKSM_AUTO_PAD=xs \
        MKSM_AUTO_PAD_UNTIL=24.5 MKSM_AUTO_HOLD="x@36-36.2,s@50-50.2" MKSM_SAVESTATE=1 \
        MKSM_SAVESTATE_AUTO="save@62,save@66" timeout 72 "$EXE" "$ELF" > log.txt 2>&1 ) &
    jogo=$!
    rm -f "$D/savestate.bin" "$D/savestate_62.bin"
    # o primeiro save aparece inteiro (o jogo grava num temporário e renomeia): guarda antes de o segundo chegar
    while kill -0 $jogo 2>/dev/null && [[ ! -f $D/savestate.bin ]]; do sleep 0.2; done
    [[ -f $D/savestate.bin ]] && cp "$D/savestate.bin" "$D/savestate_62.bin"
    wait $jogo
    if [[ -f $D/savestate.bin ]]; then
        printf '%2s ' "$n"; python3 -I "$AQUI/ler_savestate.py" "$D/savestate.bin" enxertos | tee "$D/enxertos.txt"
        if [[ -f $D/savestate_62.bin ]] && ! cmp -s <(python3 -I "$AQUI/ler_savestate.py" "$D/savestate_62.bin" enxertos) "$D/enxertos.txt"; then
            echo "   MUDOU entre os saves de 62 e 66 s (enxerto repetido a cada quadro?):"
            python3 -I "$AQUI/ler_savestate.py" "$D/savestate_62.bin" enxertos | sed 's/^/   62 s: /'
        fi
    else
        echo "$n: sem save state (travou ou não chegou à sala; log em $D/log.txt)"
    fi
    grep -a "\[rpg\]" "$D/log.txt" | sort -u | sed "s/^/   /" || true
done
