#!/usr/bin/env bash
# Monta portatil/MKSM-linux: executável, bibliotecas (glibc inclusa, via o ld-linux da pasta) e os arquivos
# do jogo, numa pasta que roda em outro Linux x86-64 sem instalar nada.
# uso: scripts/empacotar_linux.sh [raiz com PS2Recomp/ e extraido_full/]   (padrão: a raiz deste repositório)
# O build precisa ser sem -march=native (cmake -DPS2X_NATIVE_ARCH=OFF), senão só roda em CPUs iguais a esta.
set -euo pipefail
AQUI=$(cd "$(dirname "$0")/.." && pwd)
RAIZ=$(cd "${1:-$AQUI}" && pwd)
BIN=$RAIZ/PS2Recomp/out/build/ps2xRuntime/ps2EntryRunner
OUT=$RAIZ/portatil/MKSM-linux
grep -q '^PS2X_NATIVE_ARCH:BOOL=OFF' "$RAIZ/PS2Recomp/out/build/CMakeCache.txt" ||
  { echo "O build usa -march=native: reconfigure com -DPS2X_NATIVE_ARCH=OFF e compile de novo." >&2; exit 1; }

mkdir -p "$OUT/bin" "$OUT/lib" "$OUT/jogo"
cp "$BIN" "$OUT/bin/"
# Num sistema com pacotes x86-64-v3 (CachyOS), os objetos de inicialização da glibc marcam o executável como
# "precisa de x86-64-v3", embora o código só use até v2; o carregador recusa em CPU sem AVX2 ("CPU ISA level is
# lower than required"). A marca sai; as instruções não mudam.
objcopy --remove-section=.note.gnu.property "$OUT/bin/ps2EntryRunner"
# Arch lista o ld-linux com "=>", Debian/Ubuntu sem.
ldd "$BIN" | awk '$2 == "=>" && $3 ~ /^\// {print $3} $1 ~ /ld-linux/ && $2 != "=>" {print $1}' |
  while read -r so; do cp -L "$so" "$OUT/lib/"; done
# Os arquivos do jogo viram links físicos para extraido_full (o jogo só os lê; copiar a pasta para um pendrive copia o
# conteúdo), como na pasta do Windows. rsync refaz arquivo de tamanho diferente (cópia cortada); os memory cards só entram
# na primeira vez.
# Só os arquivos do jogo: as sobras de testes no extraido_full (mksm.ini, perfis do RPG, save states, logs) não entram;
# a pasta portátil guarda os dela ao lado do mksm.ini principal.
rsync -a --exclude=mc0 --exclude=mc1 --exclude='*.ini' --exclude='savestate*' --exclude='*.log' --link-dest="$RAIZ/extraido_full/" "$RAIZ/extraido_full/" "$OUT/jogo/"
cp -rn "$RAIZ/extraido_full/mc0" "$RAIZ/extraido_full/mc1" "$OUT/jogo/" 2>/dev/null || true
# pasta de mod (lutadores novos, GUIA_PERSONAGEM_NOVO.md): a da raiz, se houver; os arquivos da pasta portátil que não
# estão na raiz ficam
[[ -d "$RAIZ/mods" ]] && rsync -a "$RAIZ/mods/" "$OUT/mods/"
"$AQUI/scripts/copiar_personagens.sh" "$OUT" # personagens/: adicionar lutadores com um clique (personagens/LEIA.txt)

cat > "$OUT/jogar.sh" <<'EOF'
#!/usr/bin/env bash
# Roda o jogo com as bibliotecas desta pasta. Configuração em mksm.ini (ao lado deste arquivo).
set -euo pipefail
d="$(cd "$(dirname "$0")" && pwd)"
if [[ -f "$d/mksm.ini" ]]; then
    while IFS='=' read -r chave valor; do
        chave=${chave%$'\r'} valor=${valor%$'\r'}
        [[ -z "$chave" || "$chave" == \#* ]] && continue
        export "$chave=$valor"
    done < "$d/mksm.ini"
fi
export PS2X_GS_RECORD_DIR="${PS2X_GS_RECORD_DIR:-$d/gsrec}" PS2X_CAPTURE_DIR="${PS2X_CAPTURE_DIR:-$d/capturas}"
export MKSM_INI="$d/mksm.ini" # o menu Gráfico grava aqui
export MKSM_MODS="${MKSM_MODS:-$d/mods}" # lutadores novos e trocas de arquivo do jogo (mods/lutadores, mods/wad)
mkdir -p "$PS2X_GS_RECORD_DIR" "$PS2X_CAPTURE_DIR"
cd "$d/jogo" # o runtime cria mc0/ na pasta atual antes de saber onde está o ELF
# Bibliotecas: primeiro as do sistema (combinam com o processador da pessoa; as da pasta vêm do PC que montou a
# pasta e podem exigir instruções que este processador não tem, como AVX2). Da pasta, só as que faltarem no sistema.
# MKSM_LIBS=pacote força as da pasta (glibc inclusa), como antes.
sysld=/lib64/ld-linux-x86-64.so.2
if [[ "${MKSM_LIBS:-}" != pacote && -x "$sysld" ]]; then
    extra="${XDG_CACHE_HOME:-$HOME/.cache}/mksm-libs"
    mkdir -p "$extra" && find "$extra" -maxdepth 1 -type l -delete
    for _ in 1 2 3 4 5 6; do # uma biblioteca da pasta pode puxar outra que também falte
        lista=$("$sysld" --library-path "$extra" --list "$d/bin/ps2EntryRunner" 2>&1 || true)
        if grep -q "version .GLIBC_" <<<"$lista"; then extra=""; break; fi # glibc do sistema velha demais
        faltam=$(awk '/not found/ {print $1}' <<<"$lista")
        [[ -z "$faltam" ]] && break
        for so in $faltam; do
            [[ -e "$d/lib/$so" ]] && ln -sf "$d/lib/$so" "$extra/$so"
        done
    done
    if [[ -n "$extra" ]]; then
        usadas=$(find "$extra" -maxdepth 1 -type l -printf '%f ')
        [[ -n "$usadas" ]] && echo "Bibliotecas da pasta (faltam no sistema): $usadas" >&2
        exec "$sysld" --library-path "$extra" "$d/bin/ps2EntryRunner" "$d/jogo/SLUS_210.87" "$@"
    fi
fi
exec "$d/lib/ld-linux-x86-64.so.2" --library-path "$d/lib" "$d/bin/ps2EntryRunner" "$d/jogo/SLUS_210.87" "$@"
EOF
chmod +x "$OUT/jogar.sh"
# Ko-op online (PLANO_ONLINE.md): pergunta hospedar ou entrar (e o endereço) e roda o jogar.sh com MKSM_ONLINE.
cat > "$OUT/jogar-online.sh" <<'EOF'
#!/usr/bin/env bash
# Ko-op online: os dois PCs com esta mesma versão e o próprio jogo. O anfitrião é o jogador 1; o convidado, o 2, e joga com o
# cartão de memória do anfitrião (numa cópia: o dele não muda). Pela internet, sem mexer no roteador: o anfitrião manda o
# código de convite que aparece na janela (já copiado); o convidado entra com ele e manda de volta o código de resposta, que
# o anfitrião cola na janela (Ctrl+V). Na mesma rede, dá para entrar pelo endereço (porta UDP 47800).
#   ./jogar-online.sh hospedar                        espera o amigo
#   ./jogar-online.sh entrar [<código ou endereço>]   conecta no amigo que hospeda (sem o código, o jogo pede na janela)
# Sem argumentos, pergunta hospedar ou entrar (no terminal, ou numa janela do kdialog/zenity). Dentro do jogo: F1, aba Online.
d="$(cd "$(dirname "$0")" && pwd)"
modo=${1:-} endereco=${2:-}
pergunta() {
    if [[ -t 0 ]]; then read -rp "$1 " r; echo "$r"
    elif command -v kdialog >/dev/null; then kdialog --inputbox "$1"
    elif command -v zenity >/dev/null; then zenity --entry --text="$1"
    fi
}
[[ -n "$modo" ]] || modo=$(pergunta "Ko-op online: hospedar (h) ou entrar (e)?")
case "$modo" in
    h* | H*) export MKSM_ONLINE=hospedar
        # Firewall ligado barra quem entra pelo endereço (pelos códigos, o anfitrião manda os pacotes primeiro e passa).
        if systemctl is-active --quiet ufw 2>/dev/null; then
            echo "Firewall (ufw) ligado: para o amigo entrar pelo endereço, libere a porta uma vez: sudo ufw allow 47800/udp"
        elif systemctl is-active --quiet firewalld 2>/dev/null; then
            echo "Firewall (firewalld) ligado: libere a porta uma vez: sudo firewall-cmd --permanent --add-port=47800/udp && sudo firewall-cmd --reload"
        fi ;;
    e* | E*) export MKSM_ONLINE="entrar${endereco:+:$endereco}" ;; # sem o código: o jogo pede na janela (Ctrl+V)
    *) echo "uso: $0 [hospedar | entrar <código ou endereço>]" >&2; exit 2 ;;
esac
exec "$d/jogar.sh"
EOF
chmod +x "$OUT/jogar-online.sh"
# Igual ao jogar.sh, com a medição ligada (N22, A1): a cada 2 s, quadros do jogo, imagens novas e o pior intervalo.
cat > "$OUT/jogar-medindo.sh" <<'EOF'
#!/usr/bin/env bash
# Igual ao jogar.sh, mas grava a medida de desempenho em medida.txt (nesta pasta). Jogue onde engasga e feche o jogo.
d="$(cd "$(dirname "$0")" && pwd)"
echo "Medindo. Jogue onde engasga e feche o jogo; a medida fica em $d/medida.txt"
PS2X_PERF=1 "$d/jogar.sh" "$@" > "$d/medida.txt" 2>&1
EOF
chmod +x "$OUT/jogar-medindo.sh"

if [[ ! -f "$OUT/mksm.ini" ]]; then  # o jogo regrava as chaves gráficas e mantém o resto
  { echo "# Configuração do jogo: tire o # da frente de uma linha VAR=valor para usar."
    sed -n '3,/^set -euo/{/^#/p}' "$AQUI/scripts/jogar.sh"; } > "$OUT/mksm.ini"
fi
grep -q 'RPG_' "$OUT/mksm.ini" || # pasta de antes do modo RPG: só acrescenta as chaves dele
  sed -n '/^# Modo RPG/,/^# Cada slot RPG/p' "$AQUI/scripts/jogar.sh" >> "$OUT/mksm.ini"
grep -q 'GOLPE_' "$OUT/mksm.ini" || # pasta de antes das trocas de golpes: só acrescenta o exemplo
  sed -n '/^# Golpe de outro lutador/,/^#   GOLPE_75/p' "$AQUI/scripts/jogar.sh" >> "$OUT/mksm.ini"
grep -q 'FRASE_' "$OUT/mksm.ini" || # pasta de antes das frases das estátuas: só acrescenta o exemplo
  sed -n '/^# Frase da 3ª conversa/,/^#   FRASE_RAIDEN/p' "$AQUI/scripts/jogar.sh" >> "$OUT/mksm.ini"

cat > "$OUT/LEIA-ME.txt" <<'EOF'
ShaolinMonks RPG: Mortal Kombat: Shaolin Monks recompilado para PC, versão Linux portátil

COMO JOGAR
  Abra um terminal nesta pasta e rode ./jogar.sh (ou dê dois cliques nele, se o gerenciador de arquivos
  oferecer "executar"). Não precisa instalar nada: as bibliotecas estão na pasta lib/.

PRECISA
  Linux x86-64 com driver de vídeo com Vulkan (Mesa ou NVIDIA). Sem Vulkan, ponha PS2X_GS_HW=0 no mksm.ini
  (renderizador antigo, só na resolução do PS2).

CONTROLES
  Controle (gamepad): funciona direto; um segundo controle joga como jogador 2.
  Teclado (só jogador 1):
    Setas ou WASD = direcional        Enter = Start       Tab = Select
    X ou Espaço = X                   C ou Esc = Círculo
    Z = Quadrado                      V = Triângulo
    Q/E = L1/R1, Shift esquerdo/direito = L2/R2
  Para trocar os botões: F1 (ou R3 nos menus), L1/R1 até a aba Controles.
  Jogador 2 (controle genérico com botões trocados): aperte o R3 do controle 2 nos menus ou na pausa,
  a janela abre nos botões dele. Controle 2, direcional para cima: liga/desliga a defesa contínua
  (como segurar L2), para jogar o Ko-op com um controle só.
  F1 = menu Gráfico    F11 = tela cheia    F10 = salva a tela em capturas/

CONFIGURAÇÃO
  mksm.ini tem todas as opções comentadas (volume, tela 16:9, resolução interna, pular os filmes...).
  O menu Gráfico (F1, ou R3 nos menus) grava as escolhas ali.
  Idioma / Language: primeira linha do menu Gráfico (inglês, português ou espanhol; troca os menus e avisos do jogo e as
  telas do RPG). Outro idioma: na pasta idiomas/, copie o en_modelo.txt para <código>.txt (ex.: es.txt) e
  traduza o lado direito das linhas; os textos do jogo entram no mesmo arquivo (números em jogo_original.txt).
  Falas e narração: preencha o "traducao" em idiomas/falas_pt.json (ou falas_es.json) e abra o jogo de novo.
  PC com placa de vídeo fraca: no menu Gráfico, ponha a Predefinição em "Mínimo".

MODO RPG (opcional, só em jogo novo)
  Single Player ou Ko-op -> personagem -> na escolha de dificuldade, cursor no HARD e aperte L3
  (F2 no teclado): aparece "RPG" ao lado do Hard. O jogo fica sempre no Hard, com inimigos mais fortes.
  Matar inimigos dá XP: o nível aparece acima do "EXP" (no Ko-op, um para cada jogador).
  Subiu de nível (ou derrotou um chefe): pausa (Select) e R3 (ou F1), aba Árvore: direcional ou analógico esquerdo
  escolhe, X pega o nó, analógico direito dá zoom. Algumas pontas dão habilidades ativas: na luta, L3 e R3 usam
  (o HUD mostra embaixo da barra de vida; a aba RPG escolhe qual vai em cada botão).
  Cada lutador começa na região dele; só se pega um nó ligado a outro já pego. Refazer a árvore: 1 vez por save
  (aba RPG), e mais 1 ao abrir a sala final. No Ko-op, cada jogador abre a janela com o R3 do próprio controle.
  Na tela Load Game, os saves RPG mostram "RPG · Nível N". Um save RPG continua RPG; gravar um jogo normal
  por cima tira o RPG daquele slot. Os números (XP por nível, força dos inimigos) estão no mksm.ini;
  a árvore, em arvore_rpg_padrao.txt (copie para arvore_rpg.txt para editar).

  Lutadores: no Versus todos vêm liberados, e Sub-Zero e Scorpion na seleção da história. Para jogar a história ou o Ko-op com outro
  lutador: num jogo novo, na escolha de dificuldade, L2/R2 no controle de cada jogador (Shift esq./dir. no teclado; segurado, passa
  sozinho). Fica no save. São 73 do jogo, nesta ordem: monges e Versus (os únicos com fatality própria); com especiais (Shao Kahn, Goro, Kano,
  Shang Tsung, Inferno Scorpion, Ermac chefe, Kintaro); só golpes normais (Mileena, Jade, Jax, as versões
  de história do Versus como "Scorpion Boss", Shadow Priest, Orochi, inimigos...);
  golpes com animação bugada; e os sem golpes próprios (Noob Saibot, Smoke, Raiden, Kabal, Sonya...), que usam os golpes do
  Kung Lao e os especiais dele (R1 + quadrado, triângulo ou bola; a Sonya, os do Jax nos três R1 + botão e no L2 + quadrado).
  Depois deles, os lutadores novos (pasta mods/lutadores: Kleber, LAGANDO e outros). Embaixo do nome aparece a situação.
  Fora dos monges e do Versus: R2 pega item do chão e agarra (o Kung Lao fica carregado por trás, sem entrar no jogo),
  L1 com a barra de fatality cheia abre as fatalities do Kung Lao (no Ko-op os dois, um de cada vez; sem o Kung Lao na partida)
  e L2 defende (conta nos trechos que pedem defesa).
  Golpe de qualquer lutador: GOLPE_<quem>_<botão>=<doador>_<botão> no mksm.ini (botões Q, T, O, com R1 ou R2 na frente, ou L2;
  ex.: GOLPE_64_R1Q=0_R1Q, R1 + quadrado do Shao Kahn = bola de fogo do Liu Kang; um doador por sala).
  Warrior Shrine: falar 3 vezes com uma estátua solta inimigos (Liu Kang: Shao Kahn; Raiden: Johnny Cage, Jax e Sub-Zero;
  Sonya, de cima da pedra ao lado: três Jax; Goro: um Shokan; Kano: Banshees e Green Tarkatas; Johnny Cage: ele e o de
  pedra). A frase da 3ª vez muda com FRASE_<estátua> no mksm.ini.
  Especiais que o R2 escondia: R1 + quadrado, triângulo ou bola. Chefes sem vaga no R1 (Goros, Kano, Shang Tsung...):
  R2 + botão logo depois do R2; nesses, um toque no R2 agarra ao soltar.
  No Ko-op, recomendado que um dos jogadores use um dos 4 clássicos (Liu Kang, Kung Lao, Sub-Zero ou Scorpion): alguns trechos
  da história pedem Brutality ou Multality, que só esses quatro fazem com certeza.

SAVES
  Ficam em jogo/mc0 (memory card 1) e jogo/mc1 (memory card 2). Copie essas pastas, e os arquivos rpg_mc0_slot*.ini se jogar no modo RPG, para fazer backup.

KO-OP ONLINE (beta)
  Os dois PCs com esta mesma versão (Linux com Windows funciona) e cada um com o próprio jogo. Quem hospeda é o jogador 1.
  Hospedar: ./jogar-online.sh hospedar (ou F1, aba Online, Hospedar). A janela mostra o código de convite (já copiado):
  mande ao amigo; quando ele mandar o código de resposta, cole na janela com Ctrl+V.
  Entrar: ./jogar-online.sh entrar (ou F1, aba Online, Entrar), cole o convite com Ctrl+V e mande de volta o código de
  resposta que a janela mostrar. Na mesma rede, dá para entrar pelo endereço: ./jogar-online.sh entrar 192.168.0.10
  O amigo joga com o cartão e as configurações de quem hospeda (numa cópia). No canto: ping e atraso.
  Firewall de quem hospeda: no Linux com firewall ligado (ufw), libere a porta uma vez: sudo ufw allow 47800/udp
  (só a rede de casa: sudo ufw allow from 192.168.0.0/24 to any port 47800 proto udp). Pelos códigos de convite e de
  resposta normalmente não precisa: quem hospeda manda os pacotes primeiro.
  Se não conectar: com CGNAT dos dois lados (alguns 4G e operadoras), use IPv6 ou abra a porta UDP 47800 de quem hospeda.
  Versões diferentes não conectam: a janela avisa.
EOF
echo "Pronto: $OUT ($(du -sh "$OUT" | cut -f1))"
