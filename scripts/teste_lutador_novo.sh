#!/usr/bin/env bash
# Confere um lutador novo nos três caminhos que já esconderam defeitos (16/12; GUIA_PERSONAGEM_NOVO.md §9, ARQUITETURA.md §5,
# "Jogadores escondidos"). Cada rodada abre a janela do jogo (sessão gráfica desbloqueada), uma por vez, ~6 min ao todo:
#  1. abertura: jogo novo COM o vídeo de abertura (depois dele o jogador 1 carrega noutra área de memória; o Lagando travava
#     no LOADING, pc=0xE2E2E2E2). Passa se a sala carrega e o jogo segue.
#  2. parado: jogo novo sem abertura, parado ~12 s, depois o L3 e o L2 + quadrado. Passa se a altura fica no chão (lutador
#     que pula sozinho = guarda de outro lutador) e mostra as animações tocadas, com o dono de cada uma (o L3 e o L2 saem dos
#     doadores do registro do lutador).
#  3. coop: Ko-op com um parceiro (PARCEIRO=81, o Kintaro, por padrão; de fora do Versus carrega o Kung Lao escondido, jogador
#     3): R1 + quadrado tem de ser do próprio lutador (do corpo dele), e o L3 e o L2 + quadrado, dos doadores.
# Usa o executável do PS2Recomp (EXE= para outro), os mods da raiz (MODS= para outra pasta) e um mksm.ini vazio por rodada.
# uso: [RAIZ=raiz com PS2Recomp/, extraido_full/ e mods/] scripts/teste_lutador_novo.sh NÚMERO [SAIDA]
set -uo pipefail
AQUI=$(cd "$(dirname "$0")" && pwd)
RAIZ=$(cd "${RAIZ:-$AQUI/..}" && pwd)
EXE=${EXE:-$RAIZ/PS2Recomp/out/build/ps2xRuntime/ps2EntryRunner}
ELF=$RAIZ/extraido_full/SLUS_210.87
MODS=${MODS:-$RAIZ/mods}
PARCEIRO=${PARCEIRO:-81}
[[ $# -ge 1 ]] || { sed -n '2,13p' "$0" >&2; exit 2; }
N=$1
OUT=$(mkdir -p "${2:-${TMPDIR:-/tmp}/teste_lutador_$N}" && cd "${2:-${TMPDIR:-/tmp}/teste_lutador_$N}" && pwd)

roda() { # nome segundos VAR=valor...
    local D=$OUT/$1 s=$2
    shift 2
    rm -rf "$D" && mkdir -p "$D" && : > "$D/mksm.ini"
    (cd "$D" && env MKSM_INI="$D/mksm.ini" MKSM_MODS="$MODS" MKSM_DIAG_ANIM=1 MKSM_PAD_CLOCK=reads MKSM_AUTO_PAD=xs "$@" \
        timeout "$s" "$EXE" "$ELF" > log.txt 2>&1)
}
resumo() { # nome: carga, altura do jogador 1 e animações dele (com o dono, pelo save do fim)
    python3 -I - "$OUT/$1" <<'PY'
import os, struct, sys
d = sys.argv[1]
log = open(os.path.join(d, 'log.txt'), errors='ignore').read().splitlines()
trava = sum('e2e2e2e2' in l for l in log)
anims = [l.split() for l in log if l.startswith('[anim] ')]
dono = {}
sv = os.path.join(d, 'savestate.bin')
if os.path.exists(sv):
    b = open(sv, 'rb').read(); i = b.find(b'EE.RAM'); r = b[i + 16:i + 16 + 0x4000000]
    u = lambda a: struct.unpack_from('<I', r, a & 0x3FFFFFF)[0]
    cnt, tab = u(0x6B3000), u(0x6B3008)
    for a in {int(x[1], 16) for x in anims}:
        rec = u(tab + a * 4) if a < cnt else 0
        dono[a] = r[(rec + 0x11) & 0x3FFFFFF] if rec else None
seq = []
for x in anims:
    a = int(x[1], 16)
    if not seq or seq[-1][0] != a: seq.append([a, 0])
    seq[-1][1] += 1
ys = [float(x[2]) for x in anims]
chao = max(set(ys), key=ys.count) if ys else 0
no_ar = sum(y < chao - 50 for y in ys)
print(f'  carga: {"TRAVOU (pc=0xE2E2E2E2)" if trava else "ok" if anims else "não chegou à luta"}; '
      f'altura: chão {chao:.0f}, {no_ar} de {len(ys)} amostras acima de 50 (pulos/golpes)')
print('  animações do jogador 1 (vezes, dono):', ' '.join(f'{a:x}({n},{dono.get(a)})' for a, n in seq[-14:]))
PY
}

echo "Lutador $N, executável $EXE, mods $MODS, saída $OUT"
roda abertura 150 MKSM_TEST_LUTADOR="$N" MKSM_SKIP_INTRO=0 MKSM_AUTO_PAD_UNTIL=70
echo "1. com o vídeo de abertura:"; resumo abertura
roda parado 98 MKSM_TEST_LUTADOR="$N" MKSM_SKIP_INTRO=1 MKSM_AUTO_PAD_UNTIL=24.5 \
    MKSM_AUTO_HOLD="x@36-36.2,s@50-50.2,3@75-77,q@76-76.1" MKSM_GFX_SCRIPT="70h" MKSM_SAVESTATE=1 MKSM_SAVESTATE_AUTO="save@92"
echo "2. parado, L3 e L2 + quadrado (a guarda fica no chão; depois vêm o golpe do L3 e o do L2):"; resumo parado
H=$(python3 -c "
h = ['d@15-15.2', 'x@17-17.2', 'x@21-21.2', 'd@28-28.2', 'x@32-32.2']
for t in range(36, 61, 3):
    h += [f'x@{t}-{t}.2', f's@{t + 1}.5-{t + 1}.7', f's@{t + 2}.0-{t + 2}.2']
h += ['2@70-71.5', 'q@70.7-70.8', '3@92-94', 'q@93-93.1']
print(','.join(h))")
roda coop 140 MKSM_LUTADOR="$N,$PARCEIRO" MKSM_GFX_SCRIPT="104h" MKSM_SKIP_INTRO=1 MKSM_AUTO_PAD_UNTIL=14 MKSM_AUTO_HOLD="$H" MKSM_AUTO_HOLD_P2="x@23-23.2" \
    MKSM_SAVESTATE=1 MKSM_SAVESTATE_AUTO="save@125"
echo "3. Ko-op com o lutador $PARCEIRO (R1 + quadrado do corpo do lutador, L3 e L2 + quadrado dos doadores):"; resumo coop
