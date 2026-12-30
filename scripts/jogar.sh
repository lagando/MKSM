#!/usr/bin/env bash
# Roda o jogo. Configuração opcional em mksm.ini na raiz do projeto (linhas VAR=valor):
#   MKSM_SKIP_INTRO=1     pula os filmes da abertura
#   MKSM_IDIOMA=pt        idioma dos menus e textos do jogo e das telas do RPG: en (padrão), pt, es ou o código de um
#                         idiomas/<código>.txt (modelos e textos originais na pasta idiomas/). O menu Gráfico também troca.
#   PS2X_REVERB=22        eco dos efeitos (0 desliga, até 100)
#   PS2X_VOL_MASTER=100   volume geral (0 a 100)
#   PS2X_VOL_MUSIC=100    volume da música e das falas
#   PS2X_VOL_SFX=100      volume dos efeitos
#   PS2X_VIF_AHEAD=0      ordem antiga VIF/VU1 (chão quadriculado; só para comparar)
#   PS2X_DEINTERLACE=1    mistura os campos (padrão: ligado no Windows, desligado no Linux)
#   PS2X_VSYNC=1          sincronia vertical: a imagem troca junto com o monitor (contra engasgo)
#   MKSM_TELA_CHEIA=1     abre em tela cheia sem borda (a linha "Tela cheia" do menu R3 e o F11 trocam; o menu grava)
#   PS2X_EFFECTS=0        efeitos de luz simples: o brilho sem o desfoque (mais leve para placas de vídeo fracas)
#   PS2X_FXAA=1           suavização de bordas na resolução do PS2 (padrão: ligada no Windows, desligada no Linux)
#   PS2X_UPSCALE=0        amplia a imagem com filtro bilinear (o padrão é bicúbico, mais nítido)
#   PS2X_GPU_AUTO=0       não força a placa NVIDIA na janela
#   PS2X_RUMBLE=0         sem vibração no controle
#   PS2X_DEADZONE=25      zona morta do analógico em % (aumente se o personagem anda sozinho)
#   PS2X_PAD_X=7 / PS2X_TECLA_X=75,32   botão do controle e teclas de cada botão do PS2 (o menu, aba Controles, grava isto;
#                                       jogador 2: PS2X_PAD2_* / PS2X_TECLA2_*; analógico: ANALOGICO_CIMA, _BAIXO, _ESQUERDA, _DIREITA)
#   MKSM_DISP_J1=0 / MKSM_DISP_J2=0     dispositivo de cada jogador: 0 automático, 1 teclado, 2 controle 1, 3 controle 2
#   MKSM_DIAG_CONTROLE=1                um controle não funciona: grava em controle.log, ao lado deste arquivo, o que o jogo viu dele
#   PS2X_MOVIE_AUDIO=0    som dos filmes pelo caminho emulado (o padrão toca direto do .SFD)
#   PS2X_GS_CSR_LAG=0     o jogo espera o GS terminar cada quadro (mais lento; só para comparar)
#   PS2X_GS_HW=0          renderizador antigo, só na resolução do PS2 (o padrão é o novo, por lotes, em 2x)
#   PS2X_SCALE=2          resolução interna do renderizador novo: 1 a 4 (padrão 2)
#   PS2X_DRAW_SKIP=2      até 30 imagens por segundo, com o jogo na velocidade certa (PC fraco); 1 = o padrão, até 60 e menos
#                         quando o PC não dá conta (o menu: "Imagens por segundo")
#   PS2X_GS_HW_THREAD=0   renderizador novo numa thread só (o padrão usa uma thread a mais com 4+ núcleos lógicos)
#   PS2X_WIDESCREEN=1     tela 16:9 (o 3D ganha campo nas laterais; o 2D estica; os filmes ficam 4:3)
#   MKSM_BLOOM=1         liga o brilho (bloom) do jogo; desligado por padrão: numa placa como a GTX 1050 ele derruba a luta do Evil Monastery para ~33 quadros/s
# Modo RPG (jogo novo: na escolha de dificuldade, cursor no Hard, L3 ou F2 liga). Números ajustáveis:
#   RPG_XP_PRIMEIRO=400   XP do nível 1 para o 2      RPG_XP_AUMENTO=80    quanto cada degrau custa a mais
#   RPG_XP_ACELERA=0      quanto cada aumento cresce   RPG_NIVEL_MAX=100    nível máximo
#   RPG_XP_EXTRA_1=0      a mais por degrau até o nível 10   RPG_XP_EXTRA_2=0   do 10 ao 29   RPG_XP_EXTRA_3=0   do 30 em diante
#   RPG_PONTOS_POR_NIVEL=1   pontos da árvore a cada nível   RPG_PONTOS_POR_CHEFE=1   a mais por chefe derrotado
#   RPG_REFAZER_LIVRE=0      1 = refazer a árvore sem gastar (testes); a árvore em si: arvore_rpg.txt (modelo: arvore_rpg_padrao.txt)
#   RPG_PERDE_XP_AO_MORRER=1 morreu e continuou: perde o XP desde o checkpoint, sem cair de nível (0 desliga)
#   RPG_INIMIGO_DANO=30      % de dano a mais dos inimigos   RPG_INIMIGO_VIDA=30   % de vida a mais dos inimigos
#   RPG_INIMIGO_POR_NIVEL=0  % a mais nos dois por nível do jogador
#   RPG_INIMIGO_POR_CHEFE=6  % a mais nos dois por chefe derrotado (a partir do 2º: RPG_INIMIGO_DESDE_CHEFE=1)
#   RPG_INIMIGO_POR_MOEDA=4  % a mais por moeda (Fatality, Multality, Brutality)   RPG_INIMIGO_EXTRA_MAX=100   teto desses extras
#   RPG_CHEFE_VIDA=50        % de vida a mais dos chefes
# Cada slot RPG guarda o perfil em rpg_mc0_slot<n>.ini, ao lado deste mksm.ini (copie junto com o save).
# Golpe de outro lutador em quem é de fora do Versus: GOLPE_<quem>_<botão>=<doador>_<botão>, com os números da
#   escolha de lutador (README, "Outros lutadores"). Botões Q, T, O; com R1 ou R2 na frente, segurado (R1T = R1 + triângulo);
#   L2Q, L2T e L2O (L2 + botão) só em quem recebe.
#   GOLPE_64_R1Q=0_R1Q    R1 + quadrado do Shao Kahn = bola de fogo do Liu Kang (os sem golpes, fora a Sonya e a Shiva, já a têm no R1 + bola)
#   GOLPE_75_L2Q=0        desliga a troca de fábrica (L2 + quadrado da Sonya = quadrado do Jax)    um doador por sala
# Frase da 3ª conversa com uma estátua da Warrior Shrine (a que solta a luta): FRASE_LIU, FRASE_GORO, FRASE_KANO,
#   FRASE_CAGE, FRASE_RAIDEN, FRASE_SONYA. \n quebra a linha (cabem umas 30 letras por linha); acentos saem (menos o til de
#   ã e õ: a fonte do jogo não tem); 0 deixa o texto original da estátua.
#   FRASE_RAIDEN=O trovao ecoa pelo templo!\nPrepare-se para lutar!
# Menu "Gráfico": R3 nos menus, na pausa (Select) e no mapa, ou F1 a qualquer hora. As opções valem na
# hora (renderizador e thread ao reiniciar) e ficam gravadas neste mksm.ini. F12: painel de depuração.
# Dois controles: o segundo joga na porta 2; o teclado só no primeiro jogador.
# F5 grava um save state (savestate.bin, nesta pasta) e F6 carrega; só vale no mesmo executável. MKSM_SAVESTATE=0 desliga.
# F11 alterna tela cheia. F9 grava a cena (2 quadros do GS) em gsrec/cena_<data>.gsr; F10 salva a tela em capturas/.
set -euo pipefail
raiz="$(cd "$(dirname "$0")/.." && pwd)"
if [[ -f "$raiz/mksm.ini" ]]; then
    while IFS='=' read -r chave valor; do
        [[ -z "$chave" || "$chave" == \#* ]] && continue
        export "$chave=$valor"
    done < "$raiz/mksm.ini"
fi
export PS2X_GS_RECORD_DIR="${PS2X_GS_RECORD_DIR:-$raiz/gsrec}" PS2X_CAPTURE_DIR="${PS2X_CAPTURE_DIR:-$raiz/capturas}"
export MKSM_INI="$raiz/mksm.ini" # o menu Gráfico grava aqui
: "${MKSM_MODS:=$raiz/mods}"; export MKSM_MODS # pasta de mod: mods/wad/<ID>.bin e mods/lutadores/<nome>.txt (GUIA_PERSONAGEM_NOVO.md)
mkdir -p "$PS2X_GS_RECORD_DIR" "$PS2X_CAPTURE_DIR"
cd "$raiz/PS2Recomp"
exec ./out/build/ps2xRuntime/ps2EntryRunner ../extraido_full/SLUS_210.87 "$@"
