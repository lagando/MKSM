#!/usr/bin/env bash
# Compila o jogo para Windows a partir do Linux (MinGW-w64) e monta portatil/MKSM-windows.
# uso: scripts/build_windows.sh [raiz com PS2Recomp/ e extraido_full/]   (padrão: a raiz deste repositório)
# Com LLVM_MINGW=<pasta do LLVM-MinGW> compila com Clang em vez do GCC: build em out/build-win-llvm e a pasta
# portatil/MKSM-windows-clang (a do GCC não muda).
# Precisa de mingw-w64-gcc, cmake, ninja e glslc. O primeiro build baixa o FFmpeg para Windows (GitHub, o
# mesmo pacote que o PS2Recomp usa no Windows, 34 MB). O código gerado vai em lotes de 32 arquivos com cabeçalho
# pré-compilado: ~0,5 GB por job, menos de 1 h com JOBS = número de threads (o padrão).
set -euo pipefail
AQUI=$(cd "$(dirname "$0")/.." && pwd)
RAIZ=$(cd "${1:-$AQUI}" && pwd)
SRC=$RAIZ/PS2Recomp B=$RAIZ/PS2Recomp/out/build-win OUT=$RAIZ/portatil/MKSM-windows DEPS=$RAIZ/PS2Recomp/out/build/_deps
TOOLCHAIN=$AQUI/scripts/mingw-w64.cmake LDFLAGS_WIN=-static
if [[ -n "${LLVM_MINGW:-}" ]]; then
  [[ -x "$LLVM_MINGW/bin/x86_64-w64-mingw32-clang++" ]] || { echo "LLVM_MINGW não tem bin/x86_64-w64-mingw32-clang++" >&2; exit 1; }
  export LLVM_MINGW
  B=$SRC/out/build-win-llvm OUT=$RAIZ/portatil/MKSM-windows-clang
  TOOLCHAIN=$AQUI/scripts/mingw-w64-clang.cmake LDFLAGS_WIN="-static -Wl,--delayload=vulkan-1.dll"
else
  command -v x86_64-w64-mingw32-g++ >/dev/null || { echo "Falta o MinGW: sudo pacman -S mingw-w64-gcc" >&2; exit 1; }
fi
mkdir -p "$B"

# vulkan-1.dll vem com o driver de vídeo; a biblioteca de ligação sai da lista de funções que o runtime chama.
{ echo "LIBRARY vulkan-1.dll"; echo EXPORTS; grep -rhoE '\bvk[A-Z][A-Za-z0-9]+\(' "$SRC/ps2xRuntime/src" | tr -d '(' | sort -u; } > "$B/vulkan-1.def"
# Carga atrasada (-y): o Windows só procura o vulkan-1.dll na primeira chamada. Sem isso, PC sem Vulkan ou com um
# Vulkan 1.0 antigo nem abria ("ponto de entrada vkGetPhysicalDeviceFeatures2 não encontrado"); o runtime confere
# antes (ps2xVulkanLoaderUsable) e desenha pela CPU. Com Clang, a biblioteca do binutils com -y quebra (o jogo cai no
# primeiro vkResetCommandBuffer): lá a biblioteca é normal e a carga atrasada vem do lld (--delayload).
if [[ -n "${LLVM_MINGW:-}" ]]; then
  "$LLVM_MINGW/bin/x86_64-w64-mingw32-dlltool" -m i386:x86-64 -d "$B/vulkan-1.def" -l "$B/libvulkan-1.a"
else
  x86_64-w64-mingw32-dlltool -d "$B/vulkan-1.def" -y "$B/libvulkan-1.a"
fi

# Reaproveita as fontes que o build do Linux já baixou.
fontes=()
for par in raylib:RAYLIB imgui:IMGUI rlimgui:RLIMGUI vulkan_headers:VULKAN_HEADERS; do
  [[ -d "$DEPS/${par%%:*}-src" ]] && fontes+=("-DFETCHCONTENT_SOURCE_DIR_${par##*:}=$DEPS/${par%%:*}-src")
done
# Rodar de outro checkout (um worktree) muda o caminho do toolchain, e o CMake apaga o cache: o PS2X_PGO=usar do
# scripts/pgo_windows.sh sumia e o .exe saía sem PGO (~4% mais lento). Guarda a escolha antes.
pgo=$(sed -n 's/^PS2X_PGO:STRING=//p' "$B/CMakeCache.txt" 2>/dev/null || true)
cmake -S "$SRC" -B "$B" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN" ${pgo:+-DPS2X_PGO=$pgo} \
  -DCMAKE_CXX_FLAGS="-msse4.1 -O1 -g0" -DCMAKE_EXE_LINKER_FLAGS="$LDFLAGS_WIN" \
  -DPS2X_BUILD_RECOMP=OFF -DPS2X_BUILD_ANALYZER=OFF -DPS2X_BUILD_STUDIO=OFF -DPS2X_BUILD_TEST=OFF \
  -DPS2X_NATIVE_ARCH=OFF -DPS2X_OPTIMIZE_RUNTIME_LIB=ON -DPS2X_SHOW_WINDOWS_CONSOLE=OFF \
  -DPS2X_VULKAN_LIBRARY="$B/libvulkan-1.a" "${fontes[@]}"
ninja -C "$B" -j "${JOBS:-$(nproc)}" ps2EntryRunner

mkdir -p "$OUT/bin" "$OUT/jogo"
cp "$B/ps2xRuntime/ps2EntryRunner.exe" "$OUT/bin/MKSM.exe"
cp "$B"/ThirdParty/ffmpeg-prefix/src/ffmpeg_external/bin/*.dll "$OUT/bin/" # FFmpeg e o que ele usa
# Os arquivos do jogo viram links para extraido_full (o jogo só os lê; copiar a pasta para um pendrive copia o
# conteúdo). Os memory cards são cópias de verdade, só na primeira vez, e vêm da pasta Linux se você já jogou nela.
# Só os arquivos do jogo: as sobras de testes no extraido_full (mksm.ini, perfis do RPG, save states, logs) não entram;
# a pasta portátil guarda os dela ao lado do mksm.ini principal.
rsync -a --exclude=mc0 --exclude=mc1 --exclude='*.ini' --exclude='savestate*' --exclude='*.log' --link-dest="$RAIZ/extraido_full/" "$RAIZ/extraido_full/" "$OUT/jogo/"
[[ -d "$RAIZ/mods" ]] && rsync -a "$RAIZ/mods/" "$OUT/mods/" # lutadores novos (GUIA_PERSONAGEM_NOVO.md)
"$AQUI/scripts/copiar_personagens.sh" "$OUT" # personagens/: adicionar lutadores com um clique (personagens/LEIA.txt)
saves=$RAIZ/extraido_full
[[ -d "$RAIZ/portatil/MKSM-linux/jogo/mc0" ]] && saves=$RAIZ/portatil/MKSM-linux/jogo
cp -rn "$saves/mc0" "$saves/mc1" "$OUT/jogo/" 2>/dev/null || true

crlf() { sed 's/$/\r/'; }
crlf > "$OUT/Jogar.bat" <<'EOF'
@echo off
rem Roda o jogo. Configuracao em mksm.ini (ao lado deste arquivo).
setlocal
set "D=%~dp0"
if exist "%D%mksm.ini" for /f "usebackq eol=# tokens=1,* delims==" %%a in ("%D%mksm.ini") do set "%%a=%%b"
if not defined PS2X_CAPTURE_DIR set "PS2X_CAPTURE_DIR=%D%capturas"
if not defined PS2X_GS_RECORD_DIR set "PS2X_GS_RECORD_DIR=%D%gsrec"
set "MKSM_INI=%D%mksm.ini"
if not defined MKSM_MODS set "MKSM_MODS=%D%mods"
if not exist "%PS2X_CAPTURE_DIR%" mkdir "%PS2X_CAPTURE_DIR%"
if not exist "%PS2X_GS_RECORD_DIR%" mkdir "%PS2X_GS_RECORD_DIR%"
rem O runtime cria mc0\ na pasta atual antes de saber onde esta o ELF.
cd /d "%D%jogo"
start "" "%D%bin\MKSM.exe" "%D%jogo\SLUS_210.87"
EOF
# Ko-op online (PLANO_ONLINE.md): pergunta hospedar ou entrar (e o endereço) e chama o Jogar.bat com MKSM_ONLINE.
crlf > "$OUT/Jogar-online.bat" <<'EOF'
@echo off
rem Ko-op online: os dois PCs com esta mesma versao e o proprio jogo. Quem hospeda e o jogador 1; quem entra, o 2, e joga
rem com o cartao de memoria de quem hospeda (numa copia: o dele nao muda). Pela internet, sem mexer no roteador: quem
rem hospeda manda o codigo de convite da janela (ja copiado) e quem entra cola o codigo na janela dele (Ctrl+V). Se o
rem firewall do Windows nao liberou o jogo, a janela pede: Enter e Sim. Dentro do jogo da para fazer o mesmo: F1, aba Online.
setlocal
set "D=%~dp0"
echo Ko-op online
echo   H = hospedar: voce e o jogador 1; a janela mostra o codigo de convite para mandar ao amigo
echo       (na primeira vez, a janela pede para liberar o firewall: aperte Enter e clique em Sim)
echo   E = entrar: o amigo hospeda e te manda o codigo de convite; voce cola na janela do jogo (Ctrl+V) e e o jogador 2
choice /c HE /m "Hospedar ou entrar"
if errorlevel 2 goto entrar
set "MKSM_ONLINE=hospedar"
goto jogar
:entrar
set "MKSM_ONLINE=entrar"
:jogar
call "%D%Jogar.bat"
EOF
# Igual ao Jogar.bat, com a medição ligada: a cada 2 s, quadros do jogo, imagens novas e o pior intervalo vão para
# medida.txt (o usuário manda o arquivo; N22, A1).
crlf > "$OUT/Jogar-medindo.bat" <<'EOF'
@echo off
rem Igual ao Jogar.bat, mas grava a medida de desempenho em medida.txt e as amostras das threads em
rem amostras_windows.txt (nesta pasta). Jogue onde engasga e feche o jogo; mande os dois arquivos.
setlocal
set "D=%~dp0"
if exist "%D%mksm.ini" for /f "usebackq eol=# tokens=1,* delims==" %%a in ("%D%mksm.ini") do set "%%a=%%b"
if not defined PS2X_CAPTURE_DIR set "PS2X_CAPTURE_DIR=%D%capturas"
if not defined PS2X_GS_RECORD_DIR set "PS2X_GS_RECORD_DIR=%D%gsrec"
set "MKSM_INI=%D%mksm.ini"
if not defined MKSM_MODS set "MKSM_MODS=%D%mods"
set "PS2X_PERF=1"
if not defined PS2X_AMOSTRAR set "PS2X_AMOSTRAR=1"
if not exist "%PS2X_CAPTURE_DIR%" mkdir "%PS2X_CAPTURE_DIR%"
if not exist "%PS2X_GS_RECORD_DIR%" mkdir "%PS2X_GS_RECORD_DIR%"
echo Medindo. Jogue onde engasga e feche o jogo; mande medida.txt e amostras_windows.txt desta pasta.
cd /d "%D%jogo"
"%D%bin\MKSM.exe" "%D%jogo\SLUS_210.87" > "%D%medida.txt" 2>&1
if exist "%D%jogo\amostras_windows.txt" move /y "%D%jogo\amostras_windows.txt" "%D%" >nul
EOF

# Medida automática (PLANO_WINDOWS.md W7): abre o jogo sozinho e mede a mesma rotina do Linux e do Wine.
crlf > "$OUT/Medir-automatico.bat" <<'EOF'
@echo off
rem Medida automatica: abre o jogo sozinho e mede (PLANO_WINDOWS.md W7). Nao mexa no teclado nem no controle.
rem Cada versao: primeira luta pela rotina de botoes (~2 min) e, se existir savestate_luta_pesada.bin nesta pasta, a
rem luta pesada (Kitana, Mileena e Jade, ~1,5 min). Versoes (~11 min): atual; prioridade (threads pesadas acima do normal, PS2X_PRIO=1);
rem fixar (threads presas em nucleos, PS2X_PIN=1); e bin\MKSM_comparar.exe, se existir. Tudo vai para medidas\
rem (DLLs do Windows em medidas\dlls, plano de energia, CPU e placa em medidas\sistema.txt); o seu mksm.ini e o seu
rem savestate.bin nao sao tocados.
setlocal
set "D=%~dp0"
set "M=%D%medidas"
if not exist "%M%\dlls" mkdir "%M%\dlls"
for %%f in (ntdll.dll ucrtbase.dll kernelbase.dll kernel32.dll win32u.dll) do copy /y "%SystemRoot%\System32\%%f" "%M%\dlls\" >nul
powershell -NoProfile -Command "powercfg /getactivescheme; Get-CimInstance Win32_Processor | Format-List Name,NumberOfCores,NumberOfLogicalProcessors,MaxClockSpeed; Get-CimInstance Win32_VideoController | Format-List Name,DriverVersion; Get-CimInstance Win32_Battery | Format-List BatteryStatus,EstimatedChargeRemaining; Get-CimInstance Win32_OperatingSystem | Format-List Caption,Version" > "%M%\sistema.txt" 2>&1
if exist "%D%mksm.ini" copy /y "%D%mksm.ini" "%M%\mksm.ini" >nul
if exist "%M%\savestate.bin" del "%M%\savestate.bin"
if exist "%D%savestate_luta_pesada.bin" copy /y "%D%savestate_luta_pesada.bin" "%M%\savestate.bin" >nul
if exist "%M%\mksm.ini" for /f "usebackq eol=# tokens=1,* delims==" %%a in ("%M%\mksm.ini") do set "%%a=%%b"
set "MKSM_INI=%M%\mksm.ini"
set "PS2X_PERF=1"
set "PS2X_AMOSTRAR=1"
set "MKSM_SKIP_INTRO=1"
set "MKSM_SAVESTATE_IGNORE_EXE=1"
cd /d "%D%jogo"
call :versao MKSM.exe atual
call :versao MKSM.exe prioridade "PS2X_PRIO=1"
call :versao MKSM.exe fixar "PS2X_PIN=1"
if exist "%D%bin\MKSM_comparar.exe" call :versao MKSM_comparar.exe comparar
echo Pronto. Os resultados estao em medidas\.
pause
exit /b 0

:versao
setlocal
if not "%~3"=="" set "%~3"
echo [%2] primeira luta automatica (~2 min). Nao mexa em nada.
set "MKSM_AUTO_PAD=xs"
set "MKSM_AUTO_PAD_UNTIL=40"
set "MKSM_AUTO_HOLD=x@45-45.3,x@50-50.3,x@55-55.3,x@60-60.3,x@65-65.3,x@70-70.3,x@75-75.3,x@80-80.3,x@85-85.3,x@90-90.3,x@95-95.3,x@100-100.3,x@105-105.3,x@110-110.3,x@115-115.3,x@120-120.3"
start "" /b cmd /c ""%D%bin\%1" "%D%jogo\SLUS_210.87" > "%M%\medida_%2_r5.txt" 2>&1"
ping -n 126 127.0.0.1 >nul
taskkill /im %1 /f >nul 2>&1
ping -n 4 127.0.0.1 >nul
if exist "%D%jogo\amostras_windows.txt" move /y "%D%jogo\amostras_windows.txt" "%M%\amostras_%2_r5.txt" >nul
if not exist "%M%\savestate.bin" goto :fim
echo [%2] luta pesada automatica (~1,5 min). Nao mexa em nada.
set "MKSM_AUTO_PAD="
set "MKSM_AUTO_PAD_UNTIL="
set "MKSM_AUTO_HOLD="
set "MKSM_SAVESTATE_AUTO=load@15"
start "" /b cmd /c ""%D%bin\%1" "%D%jogo\SLUS_210.87" > "%M%\medida_%2_sz.txt" 2>&1"
ping -n 81 127.0.0.1 >nul
taskkill /im %1 /f >nul 2>&1
ping -n 4 127.0.0.1 >nul
if exist "%D%jogo\amostras_windows.txt" move /y "%D%jogo\amostras_windows.txt" "%M%\amostras_%2_sz.txt" >nul
:fim
endlocal
exit /b 0
EOF
# O save da luta pesada (Kitana, Mileena e Jade, sala 0xC3; dados do jogo: fica fora do git) vai junto quando existe aqui.
# (O da luta do Sub-Zero era do formato antigo de save state, que o jogo não carrega mais.)
rm -f "$OUT/savestate_luta_subzero.bin"
[ -f "$RAIZ/capturas/savestates/luta_kitana_mileena_jade.bin" ] && cp "$RAIZ/capturas/savestates/luta_kitana_mileena_jade.bin" "$OUT/savestate_luta_pesada.bin"

if [[ ! -f "$OUT/mksm.ini" ]]; then  # o jogo regrava as chaves gráficas e mantém o resto
  { echo "# Configuração do jogo: tire o # da frente de uma linha VAR=valor para usar."
    sed -n '3,/^set -euo/{/^#/p}' "$AQUI/scripts/jogar.sh"; } | crlf > "$OUT/mksm.ini"
fi
grep -q 'RPG_' "$OUT/mksm.ini" || # pasta de antes do modo RPG: só acrescenta as chaves dele
  sed -n '/^# Modo RPG/,/^# Cada slot RPG/p' "$AQUI/scripts/jogar.sh" | crlf >> "$OUT/mksm.ini"
grep -q 'GOLPE_' "$OUT/mksm.ini" || # pasta de antes das trocas de golpes: só acrescenta o exemplo
  sed -n '/^# Golpe de outro lutador/,/^#   GOLPE_75/p' "$AQUI/scripts/jogar.sh" | crlf >> "$OUT/mksm.ini"
grep -q 'FRASE_' "$OUT/mksm.ini" || # pasta de antes das frases das estátuas: só acrescenta o exemplo
  sed -n '/^# Frase da 3ª conversa/,/^#   FRASE_RAIDEN/p' "$AQUI/scripts/jogar.sh" | crlf >> "$OUT/mksm.ini"

crlf > "$OUT/LEIA-ME.txt" <<'EOF'
ShaolinMonks RPG: Mortal Kombat: Shaolin Monks recompilado para PC, versão Windows portátil

COMO JOGAR
  Dê dois cliques em Jogar.bat. Não precisa instalar nada.
  Engasgando? Use o Jogar-medindo.bat: ele grava a medida de desempenho em medida.txt e as amostras em
  amostras_windows.txt (mande os dois arquivos).
  Num notebook, use o plano de energia "Alto desempenho" e o carregador ligado: no "Equilibrado" o Windows
  baixa o clock do processador e o jogo perde quadros.
  Se o Windows mostrar "O Windows protegeu o computador", clique em "Mais informações" e
  "Executar assim mesmo" (o programa não tem assinatura digital).

PRECISA
  Windows 10 ou 11, 64 bits, com driver de vídeo atualizado (Vulkan e OpenGL: NVIDIA, AMD ou Intel).
  Sem Vulkan, o jogo desenha pelo processador (na resolução do PS2), com menos imagens por segundo.

CONTROLES
  Controle (gamepad), com ou sem fio: funciona direto. Jogando sozinho ou online, vale o que você pegar:
  para trocar de controle, é só apertar um botão no outro. No Ko-op, o segundo controle é o jogador 2.
  PS4, PS5 e Switch: com ou sem fio, mesmo com a Steam aberta. Com o DS4Windows aberto, vale o controle de Xbox que ele cria.
  Teclado, jogador 1:
    WASD = andar (analógico)          Setas = direcional
    K ou Espaço = X                   L ou Esc = Círculo
    J = Quadrado                      I = Triângulo
    Q/E = L1/R1, Shift esquerdo/direito = L2/R2, F2 = L3
    Enter = Start                     Tab = Select
  Teclado, jogador 2: 8 5 4 6 do teclado numérico = andar; N = X, M = Círculo, H = Quadrado, U = Triângulo;
    Y/O = L1/R1, B/P = L2/R2, 0 do numérico = L3; Enter e + do numérico = Start e Select
  Para trocar os botões: F1 (ou R3 nos menus), L1/R1 até a aba Controles.
  Controle genérico com botões trocados: conserte ali; cada modelo guarda os botões dele, os outros não mudam.
  O F1 e as setas do teclado funcionam sempre, mesmo com o controle errado ou desligado.
  Se um controle não funcionar: ponha MKSM_DIAG_CONTROLE=1 no mksm.ini, jogue e mande o controle.log,
  que aparece ao lado dele.
  Um teclado e um controle bastam para dois (aba Controles, dispositivo).
  F1 = menu Gráfico    F11 = tela cheia    F10 = salva a tela em capturas\

CONFIGURAÇÃO
  mksm.ini (abra no Bloco de Notas) tem todas as opções comentadas (volume, tela 16:9,
  resolução interna, pular os filmes...). O menu Gráfico (F1, ou R3 nos menus) grava as escolhas ali.
  Idioma / Language: primeira linha do menu Gráfico (inglês, português ou espanhol; troca os menus e avisos do jogo e as
  telas do RPG). Outro idioma: na pasta idiomas/, copie o en_modelo.txt para <código>.txt (ex.: es.txt) e
  traduza o lado direito das linhas; os textos do jogo entram no mesmo arquivo (números em jogo_original.txt).
  Falas e narração: preencha o "traducao" em idiomas/falas_pt.json (ou falas_es.json) e abra o jogo de novo.
  PC fraco: no menu Gráfico, desça a Predefinição: Alto, Médio, Mínimo e "PC fraco (30 imagens/s)". O jogo fica na
  velocidade certa: quando o PC não dá conta de desenhar tudo, ele mostra menos imagens em vez de ficar em câmera lenta.

MODO RPG (opcional, só em jogo novo)
  Single Player ou Ko-op -> personagem -> na escolha de dificuldade, cursor no HARD e aperte L3
  (F2 no teclado): aparece "RPG" ao lado do Hard (no Ko-op, qualquer um dos dois liga). O jogo fica sempre no Hard, com inimigos mais fortes.
  Matar inimigos dá XP: o nível aparece acima do "EXP" (no Ko-op, um para cada jogador).
  Subiu de nível (ou derrotou um chefe): pausa (Select) e R3 (ou F1), aba Árvore: direcional ou analógico esquerdo
  escolhe, X pega o nó, analógico direito dá zoom. Algumas pontas dão habilidades ativas: na luta, o L3 usa
  (o HUD mostra embaixo da barra de vida). A primeira vai sozinha para o L3; para trocar, aperte X em cima de outra já pega.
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
  Ficam em jogo\mc0 (memory card 1) e jogo\mc1 (memory card 2). Copie essas pastas, e os arquivos rpg_mc0_slot*.ini se jogar no modo RPG, para fazer backup.

KO-OP ONLINE (beta)
  Os dois PCs com esta mesma versão (Windows com Linux funciona) e cada um com o próprio jogo. Quem hospeda é o jogador 1.
  Hospedar: Jogar-online.bat e H (ou F1, aba Online, Hospedar). A janela mostra o código de convite (já copiado):
  mande ao amigo e espere com ela aberta. Cada sala tem um código novo.
  Entrar: Jogar-online.bat e E (ou F1, aba Online, Entrar) e cole o convite com Ctrl+V. É só isso: não precisa mandar
  código de volta. Na mesma rede, dá para colar o endereço de quem hospeda no lugar do convite.
  Firewall: se o Windows ainda não liberou o jogo, a janela pede, dos dois lados: aperte Enter e clique em Sim. Pergunta de
  novo até você aceitar; sem a senha de administrador, Backspace segue assim mesmo (e pode não conectar).
  Do aviso do memory card até a escolha dos personagens, só quem hospeda aperta os botões; depois, cada um com o seu.
  O amigo joga com o cartão, os lutadores novos e as configurações de quem hospeda (numa cópia). O modo RPG funciona igual
  ao Ko-op no sofá: qualquer um dos dois liga, e cada um tem a sua árvore. No rodapé: ping e atraso.
  Se não conectar: a janela diz o que falta, e o online.log (ao lado do mksm.ini) guarda o motivo: mande os dos dois PCs.
  Com CGNAT dos dois lados (alguns 4G e operadoras): instalem os dois o Tailscale (tailscale.com/download, grátis), entrem na
  mesma conta ou convidem um ao outro, e abram uma sala nova.
  Versões diferentes não conectam: a janela avisa.
EOF
crlf > "$OUT/TESTAR.txt" <<'EOF'
Roteiro de teste no Windows (marque o que funcionou e conte o que não funcionou)

1. Abrir: dois cliques em Jogar.bat. Abre a janela, toca a abertura, chega ao menu.
2. Controle: o gamepad mexe no menu; tem outro? Aperte um botão nele, e passa a valer ele. F11 tela cheia.
   F1 abre o menu Gráfico, e as setas do teclado andam nele.
3. Desempenho: menu Gráfico > Predefinição. "Alto" num PC bom, "Mínimo" ou "PC fraco (30 imagens/s)" num fraco.
4. Modo RPG: Single Player > personagem > dificuldade: cursor no Hard, L3 (F2) mostra "RPG".
   Matar inimigos enche a barra de XP acima do EXP. Subiu de nível: aviso no meio da tela; Select, R3, aba Árvore, X pega um nó.
   Poder (nó da ponta): X nele de novo põe no L3; na luta, L3 usa.
5. Lutador novo: Sub-Zero e Scorpion já aparecem na seleção. Na tela de dificuldade, L2/R2 escolhe
   qualquer um dos 73, e os lutadores novos depois deles (segure para passar rápido; a situação aparece embaixo do nome).
   Na fase: golpes (quadrado, triângulo, bola), especiais (R1 + botão), lista em Start > Moves.
   Tente uma fatality quando a barra azul encher (veja os comandos em Start > Moves > Fatalities).
   Os outros: golpes (e especiais em alguns), R2 pega item e agarra; sem o Kung Lao na partida, um deles usa as
   fatalities do Kung Lao (L1 com a barra cheia).
6. Ko-op: dois controles, Ko-op, cada um escolhe o lutador com L2/R2 no próprio controle (recomendado: um dos dois
   com Liu Kang, Kung Lao, Sub-Zero ou Scorpion, por causa dos trechos de Brutality/Multality).
   Controle com botões trocados: F1, aba Controles.
7. Versus: todos os 8 lutadores liberados.
8. Save: salvar num slot, fechar, abrir, Load Game. O slot RPG mostra "RPG · Nível N".
9. Ko-op online (com um amigo; os dois com esta mesma versão, Windows ou Linux): Jogar-online.bat, um hospeda (H) e manda
   o convite; o outro entra (E) e cola (Ctrl+V). Liguem o RPG (L3 no Hard), gastem pontos e usem o poder do L3. Joguem uma
   fase inteira. No rodapé aparecem o ping e o atraso; se "DESSINCRONIA" aparecer toda hora ou o jogo travar, tire print
   (F10), conte em que ponto foi e mande o online.log dos dois PCs.

Se der erro ou fechar sozinho: mande print e diga em que passo foi.
EOF
echo "Pronto: $OUT ($(du -sh "$OUT" | cut -f1))"
