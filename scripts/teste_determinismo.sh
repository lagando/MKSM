#!/usr/bin/env bash
# Mede o determinismo (PLANO_ONLINE.md O1/O2): roda o jogo N vezes do boot, com o mesmo roteiro de botões pelo relógio de
# leituras do controle, e compara os hashes da memória (MKSM_DET_LOG) de cada rodada com os da primeira
# (scripts/determinismo.py). Cada rodada abre a janela do jogo (sessão gráfica desbloqueada), uma por vez.
# Padrões: MKSM_DETERMINISTICO=1 (o modo do online), MKSM_RELOGIO fixo, som ligado, jogo novo sem abertura com X e Start
# em ciclo até a leitura 1500 (50 leituras por "segundo" do roteiro) e depois andando com o direcional; VAR=valor no fim
# troca ou acrescenta (ex.: PS2X_AUDIO=0, MKSM_DETERMINISTICO=0, MKSM_SAVESTATE_AUTO=load@15).
# uso: [N=2] [SEG=150] [RAIZ=raiz com PS2Recomp/, extraido_full/ e mods/] scripts/teste_determinismo.sh SAIDA [VAR=valor...]
set -uo pipefail
AQUI=$(cd "$(dirname "$0")" && pwd)
RAIZ=$(cd "${RAIZ:-$AQUI/..}" && pwd)
EXE=${EXE:-$RAIZ/PS2Recomp/out/build/ps2xRuntime/ps2EntryRunner}
ELF=$RAIZ/extraido_full/SLUS_210.87
N=${N:-2}
SEG=${SEG:-150}
[[ $# -ge 1 ]] || { sed -n '2,8p' "$0" >&2; exit 2; }
OUT=$(mkdir -p "$1" && cd "$1" && pwd)
shift
echo "executável $EXE, $N rodadas de $SEG s, saída $OUT"
for i in $(seq 1 "$N"); do
    D=$OUT/r$i
    rm -rf "$D" && mkdir -p "$D" && : > "$D/mksm.ini"
    [[ -n "${SAVE:-}" ]] && cp "$SAVE" "$D/savestate.bin"
    (cd "$D" && env MKSM_INI="$D/mksm.ini" MKSM_MODS="$RAIZ/mods" MKSM_DETERMINISTICO=1 MKSM_RELOGIO=1700000000 \
        MKSM_SKIP_INTRO=1 MKSM_PAD_CLOCK=reads MKSM_AUTO_PAD=xs MKSM_AUTO_PAD_UNTIL=30 \
        MKSM_AUTO_HOLD="u@32-36,r@36-40,q@40-40.2,d@41-45,t@45-45.2,l@46-50,o@50-50.2,u@51-60" \
        MKSM_DET_LOG="$D/det.log" "$@" timeout "$SEG" "$EXE" "$ELF" > log.txt 2>&1)
    echo "rodada $i: $(wc -l < "$D/det.log") leituras"
done
st=0
for i in $(seq 2 "$N"); do
    echo "== r1 contra r$i"
    python3 -I "$AQUI/determinismo.py" "$OUT/r1/det.log" "$OUT/r$i/det.log" || st=1
done
exit $st
