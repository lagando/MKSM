#!/usr/bin/env bash
# Ko-op online no mesmo PC (PLANO_ONLINE.md O3): abre dois jogos, um hospeda (MKSM_ONLINE=hospedar) e o outro entra
# (entrar:127.0.0.1), cada um na sua pasta (cartão e mksm.ini próprios), por SEG segundos. O anfitrião aperta X e Start em
# ciclo (jogo novo) e depois anda; o convidado aperta outros botões (só valem no Ko-op). No fim compara os hashes da memória
# dos dois a cada leitura do controle (MKSM_DET_LOG, scripts/determinismo.py): no lockstep têm de ser iguais em todas, e
# o log de cada um diz quantos hashes conferiu pela rede e se houve dessincronia.
# Duas janelas ao mesmo tempo: sessão gráfica desbloqueada. ATRASO=<quadros> (padrão 2).
# COOP=1: jogo novo em Ko-op (Liu Kang + Kung Lao, MKSM_LUTADOR=0,1), o convidado entra como jogador 2 (X aos 23 s do
# roteiro) e depois os dois andam e batem até o fim, cada um com a sua sequência (tempos em leituras: 50 por "segundo").
# WINE=<pasta com o MKSM.exe ou ps2EntryRunner.exe do Windows e as DLLs do FFmpeg>: o convidado roda o .exe pelo Wine
# (Linux contra Windows, PLANO_ONLINE.md O2/O3).
# CODIGO=1: o convidado entra pelo código de convite (tirado do log do anfitrião); os dois se acham pelo ponto de encontro (O7,
# serviços MQTT públicos) e, se eles não responderem, o anfitrião lê o código de resposta de um arquivo
# (MKSM_ONLINE_RESPOSTA_ARQ), como se alguém tivesse colado (O4; usa STUN público para o endereço da internet).
# CODIGO=2: igual, mas o convidado abre com MKSM_ONLINE=entrar (sem código, como pela aba Online do F1) e "cola" o convite
# na tela de espera (MKSM_ONLINE_CODIGO_ARQ, com espaço e quebra de linha em volta, como quem copia do WhatsApp).
# CPUS_ANF=<lista> / CPUS_CONV=<lista>: prende cada jogo nessas CPUs (taskset), para um ficar mais lento que o outro (ritmo, O5).
# WINE_ANF=1 (com WINE=): o anfitrião também roda o .exe pelo Wine (treino do PGO do Windows, scripts/pgo_windows.sh).
# ENV_ANF="VAR=valor ..." / ENV_CONV="...": variáveis só de um dos lados (ex.: a pasta do perfil do PGO de cada um).
# uso: [SEG=180] [PORTA=47800] [COOP=1] [WINE=...] [RAIZ=...] scripts/teste_online.sh SAIDA [VAR=valor...]   (VAR=valor vale para os dois)
set -uo pipefail
AQUI=$(cd "$(dirname "$0")" && pwd)
RAIZ=$(cd "${RAIZ:-$AQUI/..}" && pwd)
EXE=${EXE:-$RAIZ/PS2Recomp/out/build/ps2xRuntime/ps2EntryRunner}
ELF=$RAIZ/extraido_full/SLUS_210.87
SEG=${SEG:-180}
PORTA=${PORTA:-47800}
ATRASO=${ATRASO:-2}
[[ $# -ge 1 ]] || { sed -n '2,14p' "$0" >&2; exit 2; }
OUT=$(mkdir -p "$1" && cd "$1" && pwd)
shift
rm -rf "$OUT/anfitriao" "$OUT/convidado"
mkdir -p "$OUT/anfitriao" "$OUT/convidado"
: > "$OUT/anfitriao/mksm.ini"
: > "$OUT/convidado/mksm.ini"
# O anfitrião joga com uma cópia do cartão da raiz (o de verdade não muda); o convidado recebe o cartão dele pela rede.
[[ -d "$RAIZ/extraido_full/mc0" ]] && cp -r "$RAIZ/extraido_full/mc0" "$OUT/anfitriao/mc0"
# MKSM_ONLINE_TESTE: não mexe na área de transferência de quem está no PC nem espera a tela do firewall.
comum=(MKSM_ONLINE_TESTE=1 MKSM_MODS="$RAIZ/mods" MKSM_SKIP_INTRO=1 MKSM_PAD_CLOCK=reads MKSM_ONLINE_ATRASO="$ATRASO")
# Sequência de golpes e passos de um jogador, de DE a ATE segundos do roteiro (semente própria: os dois apertam coisas diferentes)
golpes() { python3 -I -c "
import random, sys
r = random.Random(int(sys.argv[1])); t = float(sys.argv[2]); fim = float(sys.argv[3]); h = []
while t < fim:
    b = r.choice('RLUD') if r.random() < 0.5 else r.choice('qtox2') # só o analógico: o direcional abre o mapa
    d = r.uniform(0.6, 2.5) if b in 'RLUD' else 0.15
    if b == '2': h += [f'2@{t:.2f}-{t + 0.8:.2f}', f'q@{t + 0.4:.2f}-{t + 0.5:.2f}']; d = 0.9
    else: h.append(f'{b}@{t:.2f}-{t + d:.2f}')
    t += d + r.uniform(0.1, 0.6)
print(','.join(h))" "$@"; }
fim=$((SEG * 50 / 60)) # o roteiro conta leituras (50 por "segundo", ~60 por segundo de verdade)
if [[ ${COOP:-0} == 1 ]]; then
    comum+=(MKSM_LUTADOR=0,1)
    menu="d@15-15.2,x@17-17.2,x@21-21.2,d@28-28.2,x@32-32.2"
    for t in $(seq 36 3 60); do menu+=",x@$t-$t.2,s@$((t + 1)).5-$((t + 1)).7,s@$((t + 2)).0-$((t + 2)).2"; done
    hostPad=(MKSM_AUTO_PAD=xs MKSM_AUTO_PAD_UNTIL=14 MKSM_AUTO_HOLD="$menu,$(golpes 1 70 "$fim")")
    guestPad=(MKSM_AUTO_HOLD="x@23-23.2,$(golpes 2 70 "$fim")")
else
    hostPad=(MKSM_AUTO_PAD=xs MKSM_AUTO_PAD_UNTIL=30 MKSM_AUTO_HOLD="$(golpes 1 32 "$fim")")
    guestPad=(MKSM_AUTO_HOLD="$(golpes 2 20 "$fim")")
fi
guestExe=("$EXE")
if [[ -n "${WINE:-}" ]]; then
    exe=$(ls "$WINE"/MKSM.exe "$WINE"/ps2EntryRunner.exe 2>/dev/null | head -1)
    [[ -n "$exe" ]] || { echo "WINE=$WINE não tem MKSM.exe nem ps2EntryRunner.exe" >&2; exit 2; }
    guestExe=(wine "$exe")
    export WINEDEBUG=-all
fi
hostExe=("$EXE")
[[ ${WINE_ANF:-0} == 1 && -n "${WINE:-}" ]] && hostExe=("${guestExe[@]}")
read -ra envAnf <<< "${ENV_ANF:-}"
read -ra envConv <<< "${ENV_CONV:-}"
(cd "$OUT/anfitriao" && env "${comum[@]}" "${hostPad[@]}" MKSM_INI="$OUT/anfitriao/mksm.ini" MKSM_ONLINE="hospedar:$PORTA" MKSM_CARTAO="$OUT/anfitriao/mc0" MKSM_ONLINE_RESPOSTA_ARQ="$OUT/resposta.txt" \
    MKSM_DET_LOG="$OUT/anfitriao/det.log" "$@" "${envAnf[@]}" ${CPUS_ANF:+taskset -c "$CPUS_ANF"} timeout "$SEG" "${hostExe[@]}" "$ELF" > log.txt 2>&1) &
host=$!
entrada="127.0.0.1:$PORTA"
if [[ ${CODIGO:-0} != 0 ]]; then # espera o código de convite no log do anfitrião
    for _ in $(seq 1 100); do
        entrada=$(grep -ao "código de convite: [0-9A-Z-]*" "$OUT/anfitriao/log.txt" 2>/dev/null | head -1 | cut -d' ' -f4)
        [[ -n "$entrada" ]] && break
        sleep 0.2
    done
    echo "código de convite: $entrada"
    [[ ${CODIGO:-0} == 2 ]] && printf '  %s \r\n' "$entrada" > "$OUT/convite.txt"
fi
sleep 2
(cd "$OUT/convidado" && env "${comum[@]}" "${guestPad[@]}" MKSM_INI="$OUT/convidado/mksm.ini" MKSM_ONLINE="entrar$([[ ${CODIGO:-0} == 2 ]] || echo ":$entrada")" \
    MKSM_ONLINE_CODIGO_ARQ="$OUT/convite.txt" MKSM_DET_LOG="$OUT/convidado/det.log" "$@" "${envConv[@]}" ${CPUS_CONV:+taskset -c "$CPUS_CONV"} timeout "$SEG" "${guestExe[@]}" "$ELF" > log.txt 2>&1) &
guest=$!
if [[ ${CODIGO:-0} != 0 ]]; then # o código de resposta do convidado vai para o arquivo que o anfitrião lê
    for _ in $(seq 1 100); do
        resposta=$(grep -ao "código de resposta: [0-9A-Z-]*" "$OUT/convidado/log.txt" 2>/dev/null | head -1 | cut -d' ' -f4)
        [[ -n "$resposta" ]] && break
        sleep 0.2
    done
    echo "código de resposta: $resposta"
    echo "$resposta" > "$OUT/resposta.txt"
fi
wait "$host" "$guest"
for q in anfitriao convidado; do
    echo "== $q: $(wc -l < "$OUT/$q/det.log") leituras"
    grep "\[online\]" "$OUT/$q/log.txt" | tail -4
done
echo "== memória do anfitrião contra a do convidado, leitura a leitura"
python3 -I "$AQUI/determinismo.py" "$OUT/anfitriao/det.log" "$OUT/convidado/det.log"
