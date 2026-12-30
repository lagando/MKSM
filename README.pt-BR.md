<p align="center"><img src="logo.png" alt="MKSM RPG" width="220"></p>
<p align="center"><a href="https://lagando.com.br/shaolinmonks/">lagando.com.br/shaolinmonks</a></p>

# ShaolinMonks RPG
### RECOMP, EXTRAS AND RPG BY: LAGANDO [GITHUB](https://github.com/lagando)

### [💬 Discord oficial](https://discord.gg/YsuSVxjhrq)

**[⬇️ Baixar](#baixar)** · **[Estado](#estado)** · **[Testes das fases](#testes-das-fases)** · **[Requisitos](#requisitos)** · **[Compilar e rodar](#compilar-e-rodar)** · **[Outros lutadores](#outros-lutadores)** · **[Modo RPG](#modo-rpg-opcional)** · **[Idiomas](#idiomas)** · **[Organização](#organizacao)** · **[Contribuir](#contribuir)** · **[Licença](#licenca)** · **[Créditos](#creditos)**

*Mortal Kombat: Shaolin Monks* (PS2) recompilado para PC, com modo RPG e lutadores extras.

<p align="center"><a href="https://www.youtube.com/shorts/ygmTTiSwM4E"><img src="https://img.youtube.com/vi/ygmTTiSwM4E/hqdefault.jpg" alt="🎬 O que tem de novo no jogo" width="320"></a><br><a href="https://www.youtube.com/shorts/ygmTTiSwM4E"><b>🎬 O que tem de novo no jogo</b></a></p>

### [⬇️ Baixar agora (Windows e Linux)](#baixar)

[English](README.md) · **Português (Brasil)**

<a id="baixar"></a>

## ⬇️ Baixar

| Sistema | Download | Tamanho |
|---|---|---|
| **Windows 10/11** | [**ShaolinMonksRPG-Windows.zip**](https://github.com/lagando/MKSM/releases/latest/download/ShaolinMonksRPG-Windows.zip) | 362 MB (traz o kit de compilação) |
| **Linux** | [**ShaolinMonksRPG-Linux.zip**](https://github.com/lagando/MKSM/releases/latest/download/ShaolinMonksRPG-Linux.zip) | 36 MB |

🌐 Página do projeto: **[lagando.com.br/shaolinmonks](https://lagando.com.br/shaolinmonks/)**

**Descompacte → ponha a ISO do seu jogo em `coloque_o_jogo_aqui` → dois cliques em `Instalar.bat` (Windows) ou `Instalar.sh` (Linux).** A primeira vez compila por algumas horas; depois é só abrir o `Jogar.bat` ou `Jogar.sh` que aparece na pasta principal. Detalhes em [Compilar e rodar](#compilar-e-rodar); todas as versões na [página de Releases](https://github.com/lagando/MKSM/releases).

> O zip não traz o jogo nem um executável pronto: ele compila o jogo no seu PC a partir da sua própria ISO.

O **ShaolinMonks RPG** é uma **recompilação estática** do *Mortal Kombat: Shaolin Monks* de **PlayStation 2** (USA, `SLUS-210.87`) para código nativo de PC, feita com o [**PS2Recomp**](https://github.com/ran-j/PS2Recomp).

Isto **não é um emulador** e **não é um remaster**. O código MIPS do jogo (o ELF) é traduzido para C++ e compilado como programa nativo. O hardware que não é CPU (GS, VU, DMA, IOP, SPU2) continua emulado pelo runtime do PS2Recomp, com as nossas mudanças por cima.

> **Este repositório não contém dados do jogo.** Nenhum ISO, ELF, código gerado, gravação ou arquivo do jogo, e ele não ajuda a obtê-los. Você precisa da sua própria cópia.

## ✨ O que o ShaolinMonks RPG traz

<p align="center"><img src="imagens/arvore.png" alt="A árvore de passivas do modo RPG" width="900"><br><sub>A árvore de passivas do modo RPG: inteira, no zoom afastado, e de perto, com o caminho pego aceso.</sub></p>

| | Recurso | O que faz |
|:-:|---|---|
| 🌳 | **Modo RPG com árvore de passivas** | O XP dá níveis e cada nível dá um ponto numa árvore de **744 nós** em quatro regiões (Sangue, Pedra, Espírito, Fúria), inspirada no Path of Exile. Os ramos se dividem e se ligam numa teia, com **dois caminhos para escolher em cada trecho**; nas pontas, chaves que mudam o jeito de jogar. Os inimigos ficam mais fortes a cada chefe. [Detalhes](#modo-rpg-opcional) |
| ⚡ | **Habilidade ativa no L3** | 8 pontas da árvore dão poderes de luta (Frenesi de Sangue, Pele de Ferro, Segundo Fôlego, Grito de Guerra…) que duram alguns segundos e recarregam, com o tempo no HUD. Você escolhe na árvore qual vai no L3. [Lista](#habilidades-ativas) |
| 🌐 | **Inglês, português e espanhol** | Menus, menu Start, tutoriais, avisos e as telas do RPG trocam de idioma na hora. Outras línguas entram por arquivo de texto, sem recompilar. [Detalhes](#idiomas) |
| 🥋 | **73 lutadores na história e no Ko-op** | Shao Kahn, Goro, Kano, Shang Tsung, Kintaro, Mileena, Jade, Jax, as versões Boss do Versus, inimigos da história e personagens cortados, escolhidos com L2/R2 na tela de dificuldade. [Detalhes](#outros-lutadores) |
| 🗡️ | **Todo lutador joga como os do Versus** | R2 pega cabeça, espada e outros itens e faz o agarrão, L1 abre a fatality, os especiais ficam em R1 + botão e cada um tem a própria lista de golpes no menu Start. |
| 🔫 | **Lutadores novos** | Personagens 3D que não existem no jogo (o Kleber, uma bala com punhos, o LAGANDO, modelo do próprio autor, e outros de modelos enviados por jogadores: números 92 a 100), com o corpo, os golpes, os especiais e a fatality de um lutador do jogo (o Liu Kang na maioria, o Sub-Zero na Lulu, o Shao Kahn na 18), e golpes extras no L2 e no L3 emprestados de outros lutadores (LAGANDO: Kung Lao e Kintaro), sem trocar ninguém: o Liu Kang continua igual e eles jogam juntos no Ko-op. Outros entram do mesmo jeito, sem recompilar. [Detalhes](#lutadores-novos-kleber) |
| 🗿 | **Lutas secretas nas estátuas** | Na Warrior Shrine, falar três vezes com uma estátua chama Shao Kahn, Jax, Johnny Cage e outros para a luta. |
| 🔓 | **Versus todo liberado** | E Sub-Zero e Scorpion já na seleção da história. |
| 🎮 | **Ko-op com dois controles** | Cada jogador remapeia os próprios botões, e um teclado e um controle bastam para dois. |
| 🛜 | **Ko-op online (beta)** | Pela internet, Linux com Windows, só com um código de convite; o modo RPG vai junto. [Detalhes](#online) |
| 🖥️ | **Gráfico de PC** | Resolução interna até 4x, tela 16:9, FXAA, tela cheia e predefinições do PC bom ao fraco. Se o PC não dá conta de desenhar tudo, o jogo mostra menos imagens em vez de ficar em câmera lenta. |
| 💻 | **Linux e Windows** | Pastas portáteis para levar a outro computador, e janela própria com o dragão do ícone do save. |

## Estado

| Área | Estado |
|---|---|
| Recompilar o ELF (13.651 arquivos C++) e compilar o runtime | ✅ Feito |
| Boot, threads, leitura de disco (CRI ADXF / `GAMEDATA.WAD`) | ✅ Feito |
| Telas de save, menu principal, seleção de personagem | ✅ Feito |
| Primeira fase 3D (Goro's Lair) com HUD, pausa e mapa | ✅ Feito |
| Música e falas (ADX) | ✅ Funcionando |
| GS na GPU (Vulkan) | ✅ Renderizador novo por lotes em 2x por padrão (mipmap por pixel); o antigo, exato, fica em `PS2X_GS_HW=0` |
| VU1 numa thread própria, JIT x86-64 | ✅ Funcionando |
| Velocidade cheia (60 campos/s) | 🟡 Velocidade certa em tudo (sem câmera lenta). Num i7-7700HQ com GTX 1050, a gameplay e as lutas rodam a 59–60 quadros/s, no Linux e no Windows; a chegada do Raiden também, desde a 2.2 (medido no Linux). Em PC fraco o jogo continua a 60 e mostra menos imagens: na luta mais pesada, 30 a 50 por segundo com placa Intel e 2 núcleos, 6 a 13 sem Vulkan (30 a 39 nos menus) ([`PLANO_WINDOWS_ONLINE.md`](PLANO_WINDOWS_ONLINE.md)) |
| Filmes CRI (FMV) | ✅ Abertura e os 8 filmes tocam; Start pula |
| Memory card (salvar e carregar) | ✅ Funcionando (arquivos em `extraido_full/mc0/`) |
| Som na gameplay | ✅ 48 kHz sem distorção; eco (reverb) do SPU2 aproximado (`PS2X_REVERB`) |
| Som dos filmes | ✅ Tocado direto dos arquivos `.SFD` (sem chiado) |
| Kung Lao como parceiro | ✅ Aparece (era invisível) |
| Resto das fases testadas do início ao fim | ✅ As 28, até o Ending: o usuário zerou o jogo com o Johnny Cage, 100%, em 03/12/2026 (ver [Testes das fases](#testes-das-fases)) |
| Build para Windows | 🟡 Compila no próprio Windows com o kit do zip (`Instalar.bat`) ou a partir do Linux (`scripts/build_windows.sh`); jogado num Windows de verdade (60 quadros/s, também nas lutas pesadas); abre também sem Vulkan (desenho pelo processador, ~3× mais rápido desde a 2.2) |
| Chão, paredes e raios de luz no Goro's Lair | ✅ Como no original (o VIF agora anda na frente da VU1: o jogo manda as cores de cada lote logo depois de começá-lo) |
| Liu Kang girando parado (uma instrução MMI do R5900 lia o registrador errado) | ✅ Corrigido |
| Momentos pesados da cutscene (chegada do Raiden) | ✅ Desde a 2.2 ficam em 59–60 quadros/s no Linux com a GTX 1050 (antes caíam por alguns segundos) |
| Lutadores | ✅ Os 8 liberados no Versus, e Sub-Zero e Scorpion na seleção da história (`MKSM_VERSUS_TODOS=0` volta às liberações originais); 73 lutadores (Versus, chefes como Shao Kahn, Goro e Shang Tsung, inimigos e personagens cortados) podem ser escolhidos para um jogo novo de história ou Ko-op com **L2/R2** na tela de dificuldade; todos zeram a história (ver [Testes dos lutadores](#testes-dos-lutadores), [`PLANO_PERSONAGENS.md`](PLANO_PERSONAGENS.md)) |
| Tela cheia | ✅ F11, ou "Tela cheia" na aba Gráfico do R3 (fica no `mksm.ini`) |
| Janela | ✅ Título "Mortal Kombat Shaolin Monks RPG" e o dragão do ícone do save do jogo como ícone |
| Ko-op com dois controles | ✅ Cada jogador remapeia os próprios botões (R3 no próprio controle) |
| Ko-op online | 🟡 Beta, desde a 2.1: Linux com Windows, pela internet só com o código de convite; testado no mesmo PC, entre Linux e Windows (Wine) e na rede de casa, falta entre duas casas (ver [Ko-op online](#online)) |
| Resolução interna maior | ✅ Renderizador novo em 2x por padrão, tão rápido quanto o antigo; `PS2X_GS_HW=0` volta ao antigo, `PS2X_SCALE=1..4` escolhe a escala |
| Menu de gráfico para PC fraco | ✅ R3 nos menus/pausa (ou F1): predefinições Alto, Médio, Mínimo e PC fraco (30 imagens/s), resolução interna, imagens por segundo, 16:9, FXAA, filtro, mistura de campos, renderizador; grava no `mksm.ini` |
| Widescreen | ✅ 16:9 no menu Gráfico ou `PS2X_WIDESCREEN=1` (o 3D ganha campo nas laterais; o 2D/HUD estica, como no PCSX2; filmes ficam 4:3) |
| Modo RPG (níveis, árvore de passivas e habilidades ativas) | 🟡 Implementado, Single Player e Ko-op, com nível, barra de XP e habilidades no HUD no estilo do jogo (ver [Modo RPG](#modo-rpg-opcional)); equilíbrio ainda em teste |
| Idiomas | ✅ Inglês (padrão), português e espanhol no menu Gráfico: menus, menu Start, tutoriais, avisos e telas do RPG (ver [Idiomas](#idiomas)) |

Estado detalhado: [`ESTADO.md`](ESTADO.md). Plano de desempenho com medições: [`PLANO_DESEMPENHO.md`](PLANO_DESEMPENHO.md).

## Testes das fases

Quanto de cada fase já foi jogado do início ao fim na recompilação (situação em 03/12/2026). Legenda: ✅ 100% testada, 🟡 testada em parte, ⬜ 0% ainda não testada.

Ordem completa da campanha, com o menu inicial antes dela:

| # | Fase | Progresso |
|---|---|---|
| — | Menu inicial — seleção de personagem e telas de save | ✅ 100% |
| 1 | Goro's Lair — Covil de Goro | ✅ 100% |
| 2 | Wu Shi Academy — Academia Shaolin | ✅ 100% |
| 3 | The Portal — Portal entre os reinos (área central) | ✅ 100% |
| 4 | Evil Monastery — Monastério do Mal | ✅ 100% (bug conhecido: alguns vídeos com o som todo errado) |
| 5 | Living Forest — Floresta Viva | ✅ 100% |
| 6 | Reptile's Lair — Covil de Reptile | ✅ 100% |
| 7 | The Portal — Retorno ao portal central | ✅ 100% |
| 8 | Soul Tombs — Tumbas das Almas | ✅ 100% |
| 9 | The Iron Maiden Room — Sala da Donzela de Ferro | ✅ 100% |
| 10 | The Spiked Ceiling Room — Sala do teto de espinhos | ✅ 100% |
| 11 | The Flaming Floor — Sala do chão em chamas | ✅ 100% |
| 12 | The Spinning Fan Room — Sala do ventilador giratório | ✅ 100% |
| 13 | The Soul Collector Room — Sala do coletor de almas | ✅ 100% |
| 14 | Wastelands — Terras Desoladas | ✅ 100% |
| 15 | Sub-Zero's Boat — Embarcação de Sub-Zero | ✅ 100% |
| 16 | Goro's Arena — Arena do confronto com Goro | ✅ 100% |
| 17 | The Portal — Retorno ao portal | ✅ 100% |
| 18 | The Dead Pool — Poço da Morte | ✅ 100% |
| 19 | Netherrealm — Submundo | ✅ 100% |
| 20 | Scorpion's Lair — Covil de Scorpion | ✅ 100% |
| 21 | The Foundry — Fundição | ✅ 100% |
| 22 | The Prison — Prisão onde estão Kitana e Johnny Cage | ✅ 100% |
| 23 | Kano's Secret Room — Sala do confronto secreto com Kano | ✅ 100% |
| 24 | Shao Kahn's Arena — Arena dos chefes finais | ✅ 100% |
| 25 | Shang Tsung — Primeiro chefe final | ✅ 100% |
| 26 | Kintaro — Segundo chefe final | ✅ 100% |
| 27 | Shao Kahn — Chefe final | ✅ 100% |
| 28 | Ending — Encerramento | ✅ 100% |

Áreas extras e opcionais (visitadas durante a exploração; só a Warrior Shrine testada até agora):

- The Warrior Shrine — ✅ 100%
- The Armory — ⬜ 0%
- The Pit — ⬜ 0%
- The Rooftops — ⬜ 0%
- The Tower — ⬜ 0%
- Ice Falls — ⬜ 0%
- Kombat Tomb — ⬜ 0%
- Wu Shi Shrine — ⬜ 0%

## Testes dos lutadores

Quais lutadores conseguem zerar a história do início ao fim. Todos em 100% (10/12/2026), menos os bichos Crow e Bat (50%) e os quatro cortados adicionados em 12/12, ainda não testados na história. Os lutadores novos (92–100, no fim da tabela) carregam e lutam, mas ninguém jogou a história inteira com eles ainda.

| Lutador | Grupo | Zera a história? |
|---|---|---|
| Liu Kang | Monge / história | ✅ 100% |
| Kung Lao | Monge / história | ✅ 100% |
| Sub-Zero | Monge / história | ✅ 100% |
| Scorpion | Monge / história | ✅ 100% |
| Johnny Cage | Versus | ✅ 100% confirmado (zerou o jogo com 100% em 03/12/2026) |
| Kitana | Versus | ✅ 100% |
| Reptile | Versus | ✅ 100% |
| Baraka | Versus | ✅ 100% |
| Shao Kahn | Outros | ✅ 100% |
| Goro | Outros | ✅ 100% |
| Goro (outro) | Outros | ✅ 100% |
| Kano | Outros | ✅ 100% |
| Shang Tsung | Outros | ✅ 100% |
| Inferno Scorpion | Outros | ✅ 100% |
| Ermac | Outros | ✅ 100% |
| Kintaro | Outros | ✅ 100% |
| Kintaro (outro) | Outros | ✅ 100% |
| Mileena | Outros | ✅ 100% |
| Jade | Outros | ✅ 100% |
| Jax | Outros | ✅ 100% |
| Scorpion Boss | Outros | ✅ 100% |
| Baraka Boss | Outros | ✅ 100% |
| Reptile Boss | Outros | ✅ 100% |
| Kitana Boss | Outros | ✅ 100% |
| Sub-Zero Boss | Outros | ✅ 100% |
| Johnny Cage Boss | Outros | ✅ 100% |
| Shadow Priest | Outros | ✅ 100% |
| Orochi Hellbeast | Outros | ✅ 100% |
| Red Dragon Merc | Outros | ✅ 100% |
| Mask Guard | Outros | ✅ 100% |
| Black Dragon Merc | Outros | ✅ 100% |
| Shokan | Outros | ✅ 100% |
| Oni Warlord | Outros | ✅ 100% |
| Demon Captain | Outros | ✅ 100% |
| Demon General | Outros | ✅ 100% |
| Demon Archer | Outros | ✅ 100% |
| Demon Handler | Outros | ✅ 100% |
| Tarkata | Outros | ✅ 100% |
| Stone Johnny Cage | Outros | ✅ 100% |
| Bloody Skeleton | Outros | ✅ 100% |
| Putrid Corpse | Outros | ✅ 100% |
| Undead Corpse | Outros | ✅ 100% |
| Elemental Knight | Outros | ✅ 100% |
| Brother of Shadow | Outros | ✅ 100% |
| Green Tarkata | Outros | ✅ 100% |
| Living Tree Arms | Outros | ✅ 100% |
| Banshee | Outros | ✅ 100% |
| Living Tree Mouth | Outros | ✅ 100% |
| Oni | Outros | ✅ 100% |
| Female Ninja | Outros | ✅ 100% |
| Ninja Wraith | Outros | ✅ 100% |
| Chan Chan | Outros | ✅ 100% |
| Nagiri Swamp | Outros | ✅ 100% |
| Oni de Fogo | Outros | ✅ 100% |
| Oni de Chifre | Outros | ✅ 100% |
| Noob Saibot | Outros | ✅ 100% |
| Smoke | Outros | ✅ 100% |
| Raiden | Outros | ✅ 100% |
| Kabal | Outros | ✅ 100% |
| Sonya | Outros | ✅ 100% |
| Shang Tsung (outro) | Outros | ✅ 100% |
| Ermac (Versus) | Outros | ✅ 100% |
| Burning Monk | Outros | ✅ 100% |
| Order of Light Monk | Outros | ✅ 100% |
| Armor Lion | Outros | ✅ 100% |
| Homem de terno | Outros | ✅ 100% |
| Shiva | Outros | ✅ 100% |
| Crow (corvo) | Bichos | 🟡 50% (funciona no Ko-op se o outro jogador, com um lutador 100%, carregar a história) |
| Bat (morcego) | Bichos | 🟡 50% (funciona no Ko-op se o outro jogador, com um lutador 100%, carregar a história) |
| Turban Guard | Cortados | 🟡 testado por cima: carrega, anda e bate; história ainda não testada |
| Nagiri azul | Cortados | 🟡 testado por cima: carrega, anda e bate; história ainda não testada |
| Liu Kang prateado | Cortados | 🟡 testado por cima: carrega, anda e bate; história ainda não testada |
| Tarkata Grunt | Cortados | 🟡 testado por cima: carrega, anda e bate; história ainda não testada |
| Kleber (92) | Novos | 🟡 corpo e golpes do Liu Kang (fatality conferida); história inteira ainda não jogada |
| Seu Siriguejo (93) | Novos | 🟡 corpo e golpes do Liu Kang; história inteira ainda não jogada |
| Po (94) | Novos | 🟡 corpo e golpes do Liu Kang; história inteira ainda não jogada |
| Caranguejo (95) | Novos | 🟡 corpo e golpes do Liu Kang; história inteira ainda não jogada |
| Formiga (96) | Novos | 🟡 corpo e golpes do Liu Kang; história inteira ainda não jogada |
| Galinha (97) | Novos | 🟡 corpo e golpes do Liu Kang (sem braços: os socos não aparecem); história inteira ainda não jogada |
| Lulu (98) | Novos | 🟡 corpo, golpes, congelamentos e fatality do Sub-Zero; história inteira ainda não jogada |
| 18 (99) | Novos | 🟡 corpo e golpes do Shao Kahn (o elmo e as ombreiras dele aparecem por cima); história inteira ainda não jogada |
| LAGANDO (100) | Novos | 🟡 corpo e golpes do Liu Kang, mais L2 + quadrado/triângulo/bola (especiais de R1 do Kung Lao) e L3 (R1 + bola do Kintaro); Ko-op conferido com o Shao Kahn e o Kintaro; história inteira ainda não jogada |

<a id="requisitos"></a>

## O que você precisa

- Sua própria cópia do jogo (PS2, USA, `SLUS-210.87`).
- **Windows 10 ou 11 (64 bits):** nada a instalar. O zip do Windows traz o kit de compilação (GCC, CMake e Ninja).
- **Linux 64 bits:** o compilador e as bibliotecas de desenvolvimento do sistema (`g++`, `cmake`, `ninja`, `7z`, `glslc`, Vulkan, FFmpeg, X11). O `Instalar.sh` instala o que faltar no Arch, Ubuntu/Debian ou Fedora, pedindo a senha uma vez.
- **Processador:** x86-64 de 64 bits com SSE4.1 e 4 núcleos ou mais (com 2 funciona na velocidade certa, com menos imagens por segundo nas cenas pesadas). Não precisa de AVX/AVX2.
- **Placa de vídeo com Vulkan 1.1:** NVIDIA desde a GTX 600, AMD desde a HD 7000, Intel HD 620 em diante (no Linux, a Intel HD 4000 tem um Vulkan incompleto que erra o desenho). Sem Vulkan, o jogo abre e desenha pela CPU, na velocidade certa e com bem menos imagens por segundo.
- **Para compilar:** 8 GB de RAM, ~20 GB livres no disco e algumas horas na primeira vez (o código gerado são 13 mil arquivos). Para jogar, ~1,5 GB de RAM bastam.

> **Não há executável pronto para baixar, e não vai haver.** O executável contém o código do jogo traduzido, então distribuí-lo seria distribuir o jogo. Cada pessoa compila a partir da própria cópia com o script abaixo.

## Compilar e rodar

**Do jeito mais simples:**

1. Baixe o zip do seu sistema na [página de **Releases**](https://github.com/lagando/MKSM/releases/latest) (`ShaolinMonksRPG-Linux.zip` ou `ShaolinMonksRPG-Windows.zip`: trazem tudo para compilar sem internet) e descompacte. No Windows, numa pasta **sem espaço nem acento** no caminho (ex.: `C:\ShaolinMonksRPG`): o compilador não funciona de outro jeito, e o instalador avisa. No Linux, o repositório puro também serve (`git clone`; aí o instalador baixa o que faltar); no Windows, use o zip, que traz o kit de compilação.
2. Ponha a ISO do seu jogo (PS2, USA, `SLUS-210.87`) na pasta `coloque_o_jogo_aqui`.
3. Dê dois cliques no instalador:
   - **Linux:** `Instalar.sh`. Ele instala o que faltar (pede a senha uma vez), compila e monta `portatil/MKSM-linux`.
   - **Windows:** `Instalar.bat`. Compila no próprio Windows com o kit que vem no zip do Windows (GCC, CMake e Ninja, na pasta `ferramentas`), **sem instalar nada, sem administrador e sem internet**, monta `portatil\MKSM-windows` e, no fim, apaga o kit e os arquivos intermediários.
4. Jogue: dois cliques em `Jogar.sh` (Linux) ou `Jogar.bat` (Windows), que o instalador cria na pasta principal (atalho para a pasta `portatil`). Cada zip traz só o instalador do seu sistema.

A primeira compilação leva algumas horas. Se parar no meio, rode o instalador de novo: as etapas prontas são puladas. A pasta `portatil` leva o seu jogo: é só para você.

**Passo a passo manual** (o que os instaladores fazem por baixo):

Um comando extrai a ISO, baixa o PS2Recomp no commit fixado, aplica os nossos patches, recompila o ELF e compila tudo:

```bash
scripts/instalar.sh "caminho/da/sua.iso"
```

Use `JOBS=1` se faltar memória. Se parar no meio, rode de novo: as etapas prontas são puladas.

Opcional, no Linux: `scripts/pgo_runtime.sh` treina o runtime com o seu jogo (~15 min, abre a janela sozinho) e recompila com o perfil. A imagem fica idêntica, e a VU1 e o desenho ficam ~10% mais leves.

Para jogar:

```bash
scripts/jogar.sh
```

A janela se chama "Mortal Kombat Shaolin Monks RPG" e usa como ícone o dragão do ícone do save do jogo (`mc0/BASLUS-21087/game.icn`, criado no primeiro save; sem ele, fica o ícone padrão). Ele lê configurações opcionais do `mksm.ini` na raiz do projeto (uma `VARIAVEL=valor` por linha; a lista está no começo do [`scripts/jogar.sh`](scripts/jogar.sh)). Teclas: **F11** tela cheia, **F10** captura de tela (`capturas/`), **F9** grava a cena atual para relatar defeito (`gsrec/`; são dados do jogo, não publique). **Menu Gráfico:** **R3** no controle nos menus, na pausa do Select e no mapa, ou **F1** a qualquer hora (setas, Enter, Page Up/Page Down e Esc sempre funcionam nela, seja qual for o dispositivo escolhido; predefinições, resolução interna, imagens por segundo, 16:9, tela cheia, FXAA, filtro de ampliação, mistura de campos, renderizador; grava no `mksm.ini`). **F12** abre o painel de depuração.

**PC fraco:** no menu Gráfico, desça a **Predefinição**: Alto, Médio, Mínimo e **PC fraco (30 imagens/s)**. A última desenha metade das imagens e deixa o jogo na velocidade certa. Em qualquer predefinição, quando o PC não dá conta de desenhar tudo, o jogo pula desenhos em vez de ficar em câmera lenta.

**Pastas portáteis:** depois do build, `scripts/empacotar_linux.sh` monta `portatil/MKSM-linux` (roda em outro Linux sem instalar nada) e `scripts/build_windows.sh` monta `portatil/MKSM-windows` (dois cliques no `Jogar.bat`). Elas levam os arquivos do seu jogo: são só para você.

**Notebook com duas placas de vídeo:** sem isso a janela pode abrir na placa integrada. Rode com `prime-run` na frente (ou `__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia`).

**Controle:** um controle comum (USB/Bluetooth) funciona; no Windows, os de PS4, PS5 e Switch também sem fio com a Steam aberta; os genéricos funcionam nos dois sistemas (até a 2.2 o controle aparecia ligado e nenhum botão chegava). Jogando sozinho ou online, vale o controle em que você apertar: para trocar, é só pegar outro; o teclado e o F1 funcionam sempre. O analógico tem zona morta de 25% (`PS2X_DEADZONE` no `mksm.ini`). Na aba **Controles** (F1/R3), qualquer jogador escolhe o **jogador** e o **dispositivo** dele (teclado, controle 1 ou controle 2: dá para jogar em dois com teclado e um controle só) e remapeia os botões e as teclas, inclusive as do **analógico** (no teclado, WASD anda; as setas são o direcional). **Teclado, jogador 1:** WASD analógico, setas direcional, **J** quadrado, **K** ou **Espaço** X, **I** triângulo, **L** bolinha, **Q** L1, **E** R1, **Shift esquerdo/direito** L2/R2, **Enter** Start, **Tab** Select. **Jogador 2** (dois no mesmo teclado): analógico no teclado numérico (8 5 4 6), direcional em Home/End/Delete/Page Down, N M H U Y O B P nos botões.

Variáveis de ambiente úteis (todas no [`ARQUITETURA.md`](ARQUITETURA.md) §6):

| Variável | Efeito |
|---|---|
| `MKSM_SKIP_INTRO=1` | Pula os vídeos de abertura |
| `PS2X_VOL_MASTER`, `PS2X_VOL_MUSIC`, `PS2X_VOL_SFX` | Volumes, de 0 a 100 |
| `PS2X_REVERB=22` | Eco nos efeitos sonoros (0 desliga) |
| `PS2X_FXAA=1` | Suavização de bordas (ligada por padrão no Windows; no Linux vem desligada, que rende mais quadros) |
| `PS2X_GS_HW=0` | Renderizador antigo (resolução do PS2, exato) no lugar do novo |
| `PS2X_SCALE=1` | Resolução interna do renderizador novo, 1 a 4 (padrão 2; 1 para placa fraca) |
| `PS2X_DRAW_SKIP=2` | Até 30 imagens por segundo, com o jogo na velocidade certa (`1`, o padrão: até 60, menos quando o PC não dá conta) |
| `PS2X_WIDESCREEN=1` | Tela 16:9 (3D mais largo; o 2D/HUD estica; filmes ficam 4:3) |
| `PS2X_RUMBLE=0` | Sem vibração no controle |
| `PS2X_DEINTERLACE=1` | Mistura os dois campos (ligada por padrão no Windows; no Linux vem desligada, que alivia o processador) |
| `PS2X_VSYNC=1` | Sincronia vertical: a imagem troca junto com o monitor (contra engasgo com o jogo a 60; também no menu Gráfico) |
| `PS2X_UNCAPPED=1` | Sem trava de tempo real (medir vazão; o jogo acelera) |
| `PS2X_PERF=1` | Mostra fps, carga do GS e da GPU e para onde vai o tempo de cada quadro, a cada 2 s |
| `PS2X_PIN=0` | Não fixa as quatro threads pesadas em núcleos físicos separados (Linux e Windows) |
| `PS2X_GS_GPU=0` | Com `PS2X_GS_HW=0`: o renderizador antigo só na CPU |
| `PS2X_GS_RASTER=0` | Tiles em compute na GPU em vez do rasterizador |
| `PS2X_VU1_THREAD=0` | VU1 na thread do jogo |

## Outros lutadores

- **Liberados:** os 8 lutadores do Versus (Liu Kang, Kung Lao, Sub-Zero, Scorpion, Baraka, Reptile, Kitana, Johnny Cage), e Sub-Zero e Scorpion na seleção da história (o jogo normalmente os libera depois de zerar com cada monge). `MKSM_VERSUS_TODOS=0` no `mksm.ini` volta às liberações originais.
- **Como os do Versus:** quem é de fora do Versus pega cabeça, espada e outros itens com o R2 e faz o agarrão (parado e correndo); o L1 com a barra de fatality cheia abre a fatality; os especiais que o R2 ou o L1 escondiam foram para R1 + botão onde o lutador tem vaga (os chefes sem vaga mantêm o R2 + botão: o agarrão deles espera um instante); e a defesa do Kintaro conta como defesa (os tutoriais passam). O agarrão, as fatalities e os golpes de quem não tem golpes próprios vêm do Kung Lao, carregado escondido quando ele não está na partida.
- **História e Ko-op com outro lutador:** num **jogo novo**, na tela *Select Difficulty*, cada jogador aperta **L2/R2** no próprio controle (**Shift esquerdo/direito** no teclado, jogador 1; segurado, passa sozinho) para escolher um dos 73 lutadores, na ordem da tabela abaixo; os lutadores novos (92–100) vêm depois deles. A escolha fica no save e não muda depois, para os golpes comprados nunca se misturarem entre personagens. Na história, os especiais são **R1 + um botão**.

| Grupo (na ordem da lista) | Lutadores | Situação |
|---|---|---|
| Monges e Versus | Liu Kang, Kung Lao, Sub-Zero, Scorpion, Kitana, Johnny Cage, Baraka, Reptile | Golpes, especiais e fatalities (são os únicos com animação de fatality nos dados do jogo) |
| Com especiais | Shao Kahn, Goro (dois), Kano, Shang Tsung, Inferno Scorpion, Ermac (o chefe), Kintaro (dois) | Golpes e especiais próprios; o Goro fica de braços abertos quando parado; o Shang Tsung não volta se sumir |
| Só golpes normais | Mileena, Jade, Jax, as versões de história do Versus (Scorpion Boss, Baraka Boss, Reptile Boss, Kitana Boss, Sub-Zero Boss, Johnny Cage Boss), Shadow Priest, Orochi Hellbeast, os inimigos da história (Mercs, Mask Guard, Oni Warlord, Demons, Tarkata, Corpses, Elemental Knight, Living Trees...) e alguns cortados (Shokan, Green Tarkata, Banshee) | Atacam, sem especial; Mileena e Jade se movem perfeitamente; os Corpses explodem e somem |
| Golpes, mas bugados | Oni (falha ao bater e correr), Female Ninja, Ninja Wraith, Chan Chan, Nagiri Swamp, Oni de Fogo, Oni de Chifre | Atacam, com animação quebrada |
| Golpes emprestados | Noob Saibot, Smoke, Raiden, Kabal, Sonya, o outro Shang Tsung, Ermac (do Versus), Burning Monk, Order of Light Monk, Armor Lion, homem de terno | Sem golpes próprios: quadrado, triângulo e bola do Kung Lao, com os combos dele, e os especiais dele em R1 + quadrado, triângulo e bola (desde a 1.5; antes só andavam); no ar, a sequência do Kung Lao (pulo + quadrado, quadrado...) sai inteira desde a 2.1.1. A Sonya tem os golpes do Jax nos três R1 + botão e no L2 + quadrado, com 1,5× de dano desde a 2.1.1, como os chefes jogáveis (os arquivos do jogo não têm golpes dela) |
| Golpes próprios, ligados pelo runtime | Shiva | As animações dela, cortadas, não tinham os eventos de acerto: quadrado, triângulo e bola (e R1 + cada um) usam as dela, e o runtime põe os eventos que fazem acertar. Sem combos nem especiais |
| Bichos | Crow (corvo), Bat (morcego) | Voam e atacam como os inimigos; sozinhos não passam a história: use no Ko-op, com o outro jogador num lutador 100% |
| Cortados, pouco testados | Turban Guard (sai amarelado, sem textura), Nagiri azul, Liu Kang prateado, Tarkata Grunt | Carregam, andam e batem na sala do tutorial; a história ainda não foi jogada com eles |

- **Ko-op: recomendado que um dos jogadores use um dos 4 clássicos** (Liu Kang, Kung Lao, Sub-Zero ou Scorpion). Alguns trechos da história pedem Brutality ou Multality, que só esses quatro fazem com certeza.
- **Portões de Multality e Brutality:** quem não tem Multality ou Brutality (Johnny Cage e outros) passa pelos portões "faça uma Multality/Brutality" digitando as setas; o jogo cancela o golpe, mas o portão abre.
- **Fatality fora do Versus:** com o Kung Lao fora da partida, os lutadores de fora do Versus usam as fatalities dele (no Ko-op os dois, um de cada vez: o L1 as passa para quem apertou): depois da moeda da fatality (como no jogo), encha a barra com combos, aperte L1 perto de um inimigo e digite as setas. Depois da moeda da Multality, as duas Multalities dele também saem (↑→↓←△ e ←→→←△, barra cheia). Como no jogo original, não há fatality em luta de chefe.
- **Estátuas da Warrior Shrine:** falar três vezes com uma estátua solta inimigos (a do Liu Kang, três Shao Kahn; a do Raiden, Johnny Cage, Jax e Sub-Zero juntos; a da Sonya, falando de cima da pedra ao lado dela, três Jax; a do Goro, um guerreiro Shokan que bate em dobro, porque o Goro não cabe na memória de modelos da sala; a do Kano, três Banshee e três Green Tarkata; a do Johnny Cage, ele e a versão de pedra dele juntos). Na terceira vez, a estátua diz uma frase de luta que cita Lagando; troque com `FRASE_LIU`, `FRASE_GORO`, `FRASE_KANO`, `FRASE_CAGE`, `FRASE_RAIDEN` ou `FRASE_SONYA` no `mksm.ini` (`\n` quebra a linha, `0` deixa o texto do jogo). As estátuas continuam respondendo depois da luta secreta do Ermac.
- **Golpe de qualquer lutador:** ponha no `mksm.ini` uma linha como `GOLPE_72_R1Q=0_R1Q` (o R1 + quadrado do lutador 72, o Raiden, vira o R1 + quadrado do Liu Kang, a bola de fogo). Formato `GOLPE_<quem recebe>_<botão>=<doador>_<botão>`, com os números da lista de lutadores e os botões `Q` (quadrado), `T` (triângulo), `O` (bola), com `R1` ou `R2` na frente se quiser, ou `L2` em quem recebe (`L2Q` = L2 + quadrado). Vale para quem é de fora do Versus. O doador pode ser qualquer um da partida; quem não está nela é carregado escondido como 4º jogador, **um por sala** (um segundo travava a carga da sala). Golpe de lutador do Versus emprestado assim acerta; golpe de inimigo carregado escondido pode não acertar (os do Jax acertam; os da Jade, com o bastão, não). De fábrica: o R1 + bola dos sem golpes próprios (menos a Sonya e a Shiva) é a bola de fogo do Liu Kang, no lugar do giro do Kung Lao (`GOLPE_53_R1O=0` desliga no Noob Saibot); a Sonya tem a bola do Jax no R1 + quadrado, o triângulo dele no R1 + triângulo e o quadrado no L2 + quadrado (`GOLPE_75_L2Q=0` desliga esse).
- **Portões de fatality:** quando nenhum jogador tem fatality (nenhum monge nem lutador do Versus na partida), os portões "faça uma fatality" da história abrem sozinhos. Os chefes jogáveis (Shao Kahn, os dois Goros e os dois Kintaros) causam 1,5× de dano na história.
- **Defesa (L2):** é a do próprio lutador. O Shao Kahn defende normalmente, e a defesa do Kintaro conta como defesa (o tutorial do L2 passa); quem não tem defesa nos dados de golpes simplesmente não defende.
- **Fora da lista:** quem quebra a câmera, não fica de pé ou trava (bichos, árvores, chefes gigantes e alguns cortados). Ficam anotados no [`PLANO_PERSONAGENS.md`](PLANO_PERSONAGENS.md).

- **Ainda não é perfeito:** os lutadores do Versus foram feitos para luta 1 contra 1. A loja de golpes, as fatalities da história e as cutscenes (que continuam mostrando os monges) podem não casar. Quem não tem golpes próprios usa os golpes, os golpes no ar, os especiais e as fatalities do Kung Lao ([`PLANO_AJUSTES.md`](PLANO_AJUSTES.md)); consertar a animação parada do Goro exige misturar os pacotes de dados de dois personagens, o que ainda não foi descoberto. Situação, números dos personagens e a fórmula de dano do jogo: [`PLANO_PERSONAGENS.md`](PLANO_PERSONAGENS.md).
- **Teste:** a pasta portátil do Windows traz o `TESTAR.txt`, um roteiro passo a passo (RPG, lutadores, Ko-op, Versus, saves e online).

## Lutadores novos (Kleber)

<p align="center"><img src="imagens/kleber.png" alt="O Kleber" width="400"><br><sub>O Kleber (prévia do modelo, renderizada no Blender).</sub></p>

- **O Kleber** é o primeiro personagem novo de verdade: um modelo 3D feito fora do jogo (uma bala de metal gasto com punhos e pés), convertido para o formato do PS2. Por dentro ele é uma cópia do **Liu Kang**: golpes, especiais, golpes no ar, agarrão e fatalities são os dele, com outro modelo e outra textura. O Liu Kang original não muda, e os dois jogam juntos no Ko-op (o Liu Kang vem com a roupa alternativa, como sempre que o mesmo lutador aparece duas vezes).
- **Como jogar com ele:** na tela *Select Difficulty*, L2/R2 até **KLEBER** (depois dos lutadores do jogo). Os arquivos dele ficam em `mods/lutadores/` (pastas portáteis já trazem) e nada do jogo é alterado. Um save com o Kleber volta com ele (o número fica em `lutadores_mc0_slot<n>.ini`, ao lado do `mksm.ini`: copie junto com o save).
- **Outros já convertidos (15/12):** Seu Siriguejo (93), Po (94), Caranguejo (95), Formiga (96) e Galinha (97), de modelos 3D enviados por jogadores, com os golpes do Liu Kang, e **Lulu (98) com os golpes, congelamentos e fatality do Sub-Zero**, **18 (99)** no corpo do Shao Kahn e **LAGANDO (100)**, o modelo 3D do próprio autor do projeto, com os golpes do Liu Kang e mais alguns: L2 + quadrado/triângulo/bola são os especiais de R1 do Kung Lao, e o L3 é o R1 + bola do Kintaro, um pulo que cai com um pisão (qualquer lutador pode ser a base: `"corpo"` na configuração do personagem; o corpo do Sub-Zero cabe ~1.000 triângulos). Os modelos preparados (malha e textura, nada do jogo) ficam em `personagens/prontos/`; os arquivos do lutador são montados em cada PC a partir do jogo de quem joga (o instalador faz, ou o atalho abaixo).
- **Adicionar o seu:** ponha um modelo 3D (`.glb`, `.gltf`, `.fbx`, `.obj`, `.blend`) em `personagens/novos/` e rode `personagens/Adicionar personagens.bat` (Windows) ou `personagens/adicionar-personagens.sh` (Linux): ele aparece depois dos outros, com o próximo número. Precisa do Python 3, e do Blender para modelos novos. Passo a passo em [`personagens/LEIA.txt`](personagens/LEIA.txt).
- **O que o conversor já resolve:** modelos de peças rígidas (um osso por peça, juntas coladas na vizinha) ou de pele única em pose T (ossos e pesos calculados pela forma: tronco, cabeça, braço a partir de onde o corpo acaba, perna abaixo do quadril); `.fbx`, `.glb`, `.blend` e, com a extensão "Import Autodesk MAX" do Blender, `.max`; texturas do próprio modelo ou cores lisas; ajustes de forma (casco mais largo, garras maiores, patinhas acrescentadas); modelos sem braços.
- **Golpes de outros lutadores (2.0):** `golpe_l3`, `golpe_l2q`, `golpe_l2t` e `golpe_l2o` no `personagem.json` do personagem põem um golpe de outro lutador no L3 e no L2 + quadrado/triângulo/bola (formato `<lutador>_<botão>`, ex.: `81_R1O` = R1 + bola do Kintaro, `1_R1Q` = R1 + quadrado do Kung Lao). O Kung Lao (1) está sempre carregado; de outro doador cabe um por sala, e no Ko-op o golpe dele só funciona se esse lutador for o parceiro. O L2 + X do jogo (esquiva) continua.
- **Limites de agora:** no corpo do Liu Kang, uns 5.000 triângulos e textura de 512×512 (desde a 2.0 os lutadores novos têm área de memória própria, de 4 MB; o LAGANDO usa isso); todos se mexem como o Liu Kang (um caranguejo ou uma galinha ficam de pé e lutam como ele); no Ko-op com o Liu Kang, o nome no HUD sai "LIU KANG" nos dois; dois lutadores novos no mesmo corpo, juntos no Ko-op, aparecem cada um com o seu modelo, mas com um nome só no HUD.
- **Testar um novo:** `scripts/teste_lutador_novo.sh <número>` confere sozinho um jogo novo com o vídeo de abertura, parado com L3 e L2, e Ko-op, e mostra de quem é cada animação tocada.
- **Outros personagens:** cada um é um arquivo de texto e dois arquivos em `mods/lutadores/`, sem recompilar (`regiao=` no arquivo escolhe onde ele começa a árvore do RPG: `sangue`, `pedra`, `espirito` ou `furia`); o `scripts/lutador_novo.py` monta tudo a partir do modelo preparado. Passo a passo em [`GUIA_PERSONAGEM_NOVO.md`](GUIA_PERSONAGEM_NOVO.md); plano em [`PLANO_LUTADORES_NOVOS.md`](PLANO_LUTADORES_NOVOS.md).

## Modo RPG (opcional)

Um modo opcional, escolhido só ao começar um jogo novo, em que a experiência dá **níveis** e cada nível dá um **ponto para a árvore de passivas**. A economia do jogo não muda: os inimigos dão o mesmo XP e os golpes custam o mesmo.

- **Ligar:** Single Player ou Ko-op → personagem → na *Select Difficulty*, cursor no **Hard** e aperte **L3** (**F2** no teclado). Aparece "RPG" dourado ao lado do Hard. No Ko-op, qualquer um dos dois jogadores liga. O RPG é sempre no Hard, com inimigos mais fortes no começo (+30% de dano e +30% de vida): o começo é mais duro que o Hard e vai ficando mais fácil conforme você evolui.
- **Níveis:** o nível sai de todo o XP ganho (comprar golpe não tira nível). Do 1 para o 2 custa 400 de XP, depois 480, 560, 640... (cada degrau custa 80 a mais), até o nível 100; a história inteira leva a uns 40 níveis. O nível, uma barra do XP até o próximo e o número (`120/550`) aparecem acima do "EXP", no estilo do HUD do jogo; um "+N" verde pisca quando há pontos para distribuir. No Ko-op, um para cada jogador.
- **Morrer:** ao morrer e continuar, você perde o XP ganho desde o último checkpoint (o mesmo que o jogo tira do "EXP"), mas **nunca perde nível**: a perda para no começo do nível atual. Voltar a uma fase e ganhar XP de novo dos mesmos inimigos continua valendo. Carregar um save também volta o RPG para o que estava salvo. `RPG_PERDE_XP_AO_MORRER=0` desliga a perda.
- **Árvore de passivas:** 1 ponto por nível e mais 1 por chefe derrotado na história. São 744 nós: cada ramo se divide em dois, ramos vizinhos se ligam por pontes, um anel por fora liga as regiões, e em cada trecho saem **dois caminhos com atributos diferentes** (ex.: Força ou Sanguessuga no Sangue). A árvore tem quatro regiões: **Sangue** (dano e roubo de vida), **Pedra** (defesa e vida), **Espírito** (regeneração e XP) e **Fúria** (combos e especiais). Cada lutador começa na região dele, e só se pega um nó ligado a outro já pego. Nós pequenos dão bônus modestos; os notáveis, mais fortes; as **chaves**, nas pontas, mudam o jeito de jogar com um custo (ex.: Pacto de Sangue triplica o roubo de vida e desliga a regeneração; Pele de Pedra tira 40% do dano recebido e 25% do causado). Oito pontas dão **habilidades ativas**, usadas na luta com o **L3** ([lista abaixo](#habilidades-ativas)): duram alguns segundos e depois recarregam; o HUD mostra a do L3 embaixo da barra de vida. A velocidade nunca muda: golpes, combos e colisões ficam os originais.
- **Pegar nós:** pausa (Select) → **R3** (ou **F1**) → aba **Árvore** (abre direto quando há pontos). Direcional ou analógico esquerdo escolhem, X pega, analógico direito, L2/R2 ou a roda do mouse dão zoom (até ver a árvore inteira), arrastar move o mapa; o caminho pego fica aceso. Os nós pequenos têm a cor do atributo que dão (legenda no canto). Escolhendo um nó fora de alcance, um tracejado dourado mostra o caminho mais curto e quanto custa, e o X pega o caminho todo. A aba **RPG** mostra o resumo dos efeitos e a dificuldade atual. **Refazer** a árvore inteira: 1 vez por save, e mais 1 ao abrir a sala final. No Ko-op, cada jogador tem a própria árvore: o jogador 2 abre a janela com o R3 do segundo controle.
- **Dificuldade que cresce:** os inimigos ficam mais fortes a cada chefe derrotado e a cada moeda (Fatality, Multality, Brutality); os chefes têm vida a mais.
- **Saves:** um save feito no modo RPG continua RPG. Na tela *Load Game* ele aparece com a tag "RPG · Nível N". Os dados do RPG ficam ao lado do `mksm.ini`, em `rpg_mc0_slot<n>.ini` (um por slot); o save do memory card não muda e abre sem o modo. No backup, copie esses arquivos junto com o `mc0/`.
- **Ajustes:** a árvore vem em `arvore_rpg_padrao.txt` ao lado do `mksm.ini`; copie para `arvore_rpg.txt` e edite para mudar nós e números. Curva de XP e força dos inimigos são chaves `RPG_*` do `mksm.ini` (lista no começo do [`scripts/jogar.sh`](scripts/jogar.sh)). Com o modo desligado, o jogo roda igual ao original.
- Desenho, endereços e o que já foi testado: [`PLANO_RPG.md`](PLANO_RPG.md) e [`PLANO_ARVORE.md`](PLANO_ARVORE.md).

<a id="habilidades-ativas"></a>

### ⚡ Habilidades ativas

Duas por região, nas pontas da árvore. A primeira que você pega já vai para o **L3**. Para trocar, aperte **X** na árvore em cima de um poder já pego: ele vai para o L3 (X de novo tira); a aba RPG também troca. Ao usar, o nome aparece em destaque, e o HUD fica verde (pronta), amarelo (em efeito) ou cinza (recarregando).

| Habilidade | Região | O que faz | Duração | Recarga |
|---|---|---|:-:|:-:|
| 🩸 Frenesi de Sangue | Sangue | +25% de dano e cura 10% do dano causado | 8 s | 40 s |
| 🗡️ Lâmina Faminta | Sangue | inimigo fraco (menos de 20% de vida) toma o dobro, e matar cura 5% | 10 s | 45 s |
| 🛡️ Pele de Ferro | Pedra | 70% menos dano recebido | 6 s | 45 s |
| 💚 Segundo Fôlego | Pedra | cura 30% da vida na hora | na hora | 60 s |
| 🧘 Meditação | Espírito | regenera 3% da vida por segundo | 8 s | 50 s |
| ✨ Exibir-se | Espírito | o dobro de XP | 15 s | 60 s |
| 🔥 Fúria Desperta | Fúria | 50% mais dano | 8 s | 45 s |
| 📣 Grito de Guerra | Fúria | +25% de dano e 20% menos dano recebido, nos dois jogadores no Ko-op | 10 s | 60 s |

<a id="online"></a>

## 🎮 Ko-op online (beta, desde a 2.1)

Dois PCs jogam o Ko-op pela rede como se estivessem no mesmo sofá: cada PC roda o jogo inteiro e os dois trocam só os botões de cada quadro (lockstep), então a imagem e o som de cada um são perfeitos e o atraso é igual para os dois (2 quadros, ~33 ms, numa rede comum). Linux com Windows funciona.

- **Os dois precisam:** desta mesma versão e do próprio jogo (o ISO). Quem hospeda é o jogador 1; quem entra é o jogador 2 e joga com o cartão de memória e as configurações de quem hospeda (numa cópia: o cartão dele não muda).
- **Hospedar:** no jogo, **F1 → aba Online → Hospedar** (X duas vezes: o jogo reinicia e espera o amigo), ou `jogar-online.sh hospedar` (Linux) / `Jogar-online.bat` → H (Windows). A janela mostra o **código de convite** (já copiado): mande para o amigo (WhatsApp, Discord...) e espere com ela aberta. Cada sala tem um código novo.
- **Entrar:** **F1 → Online → Entrar**, ou `jogar-online.sh entrar` / `Jogar-online.bat` → E. O jogo reinicia e pede o código de convite: cole com **Ctrl+V**. É só isso: desde a 2.2 não há mais código para mandar de volta (ele só aparece se os serviços que apresentam os dois PCs estiverem fora do ar).
- **Na mesma rede (ou com a porta UDP 47800 aberta, ou por IPv6):** dá para entrar direto pelo endereço que aparece na janela de quem hospeda (`entrar 192.168.0.10`), sem código.
- **Primeiras telas:** do aviso do memory card até a escolha dos personagens, só quem hospeda aperta os botões; assim os dois nunca trocam de personagem. Depois, cada um com o seu.
- **Modo RPG:** funciona igual ao Ko-op no sofá. Qualquer um dos dois liga (L3 ou F2 no Hard), cada um tem a própria árvore, e os lutadores novos e a árvore de quem hospeda vão para o amigo sozinhos.
- **Na tela:** no rodapé, anfitrião/convidado, ping e atraso. O atraso segue o ping e muda sozinho no meio da partida (2 quadros até ~40 ms de ping, 4 com ~90 ms, 7 com ~180 ms; testado com 10% dos pacotes perdidos e com a conexão piorando no meio: sobe em ~2 s e desce devagar quando a conexão melhora). Se um dos PCs for fraco, ele mostra menos imagens, e o jogo segue na velocidade certa para os dois. Se os dois jogos divergirem, "DESSINCRONIA" aparece por um instante enquanto quem hospeda manda as páginas da memória que diferem (cerca de um décimo de segundo); avise com o log se voltar sempre.
- **Firewall:** no Windows, o próprio jogo pede a liberação e pergunta de novo até você aceitar: aperte Enter e clique em **Sim** (sem a senha de administrador, Backspace segue assim mesmo). No Linux, pelo código de convite normalmente não precisa de nada. Para o amigo entrar **pelo endereço** num Linux com firewall ligado (o `ufw` vem ligado em várias distribuições), libere a porta uma vez: `sudo ufw allow 47800/udp` (ou só a rede de casa: `sudo ufw allow from 192.168.0.0/24 to any port 47800 proto udp`); o `jogar-online.sh hospedar` lembra disso.
- **Um dos dois sai:** o outro é avisado e continua sozinho.
- **Versões diferentes:** se os dois abrirem versões diferentes do jogo, as duas janelas avisam e o jogo não conecta.
- **Limites desta versão:** os dois jogos começam juntos, do menu (não dá para entrar no meio de uma partida); com CGNAT dos dois lados (alguns 4G e operadoras) a ligação direta pode não fechar: a janela avisa, e a saída grátis é os dois instalarem o [Tailscale](https://tailscale.com/download) e abrirem uma sala nova. Se não conectar, o arquivo `online.log`, ao lado do `mksm.ini`, diz o motivo. Detalhes e testes: [`PLANO_ONLINE.md`](PLANO_ONLINE.md).

<a id="idiomas"></a>

## 🌐 Idiomas

Inglês (padrão), português e espanhol, escolhidos na **primeira linha do menu Gráfico** ("Idioma / Language", com R3 nos menus e na pausa, ou F1). A troca vale na hora, sem reiniciar.

| O que muda | Exemplos |
|---|---|
| Menus de texto do jogo | pausa, opções, salvar e carregar, escolha de dificuldade |
| Menu Start | ficha do lutador e lista de golpes, com as descrições |
| Avisos e tutoriais | habilidades novas, objetivos das fases, portas trancadas, desbloqueios, legendas das estátuas |
| Telas do RPG | menu R3, árvore, habilidades e HUD |

Também mudam os lugares e os mapas, os gritos de MK ("Acabe com ele!"), as dicas, os nomes dos inimigos e os créditos. Em português, as falas dos personagens e a narração também estão traduzidas (por Lagando); em espanhol, ficam em inglês. Ficam em inglês os nomes de golpes e de lutadores, o som e os filmes, e os itens do menu principal (que são imagens). A fonte do jogo tem os acentos e o ñ, ¿ e ¡ do espanhol, mas não tem ã nem õ: em português eles saem sem o til.

**Outras línguas, sem recompilar:** tudo vem de arquivos de texto na pasta `idiomas/`, ao lado do `mksm.ini`, que o jogo cria sozinho:

- `en_modelo.txt`, `pt_modelo.txt` e `es_modelo.txt`: as traduções que já vêm prontas, para servir de modelo.
- `jogo_original.txt`: todos os textos do jogo com o número de cada um, tirados do seu jogo (não distribua).
- **Língua nova:** copie o `en_modelo.txt` para `<código>.txt` (ex.: `fr.txt`), mude o `@nome` e traduza o lado direito das linhas; os textos do jogo entram no mesmo arquivo como `0x<número> = <texto>`. Ela aparece no menu no próximo início.
- **Corrigir uma língua que já existe:** crie `pt.txt` ou `es.txt` só com as linhas que quiser mudar.
- **Falas e narração:** o jogo cria `falas_pt.json`, `falas_es.json` (e um para cada língua nova) com as 128 falas e trechos de narração que ficam em inglês: o número, o texto original e um `"traducao"` vazio. Quem tiver os direitos preenche o `"traducao"` e abre o jogo de novo. O arquivo nunca é regravado por cima; se o JSON tiver erro, o log diz a linha e nada dele é aplicado.

<a id="organizacao"></a>

## Como o repositório é organizado

O PS2Recomp **não é copiado para cá**. O `scripts/aplicar_patches.sh` clona-o no commit de [`patches/UPSTREAM_COMMIT`](patches/UPSTREAM_COMMIT) e aplica o [`patches/runtime_atual.diff`](patches/runtime_atual.diff) mais os arquivos novos listados em [`patches/arquivos.txt`](patches/arquivos.txt). A pasta `PS2Recomp/` resultante é ignorada pelo git: você trabalha nela e roda `scripts/atualizar_patches.sh` para trazer as mudanças de volta para `patches/`.

| Caminho | O que é |
|---|---|
| `sm.toml` | Configuração do PS2Recomp para este jogo (stubs, overrides, laços ociosos) |
| `patches/` | Nossas mudanças no runtime, IOP, recompilador e testes do PS2Recomp |
| `scripts/` | Compilação, patches e testes |
| [`ARQUITETURA.md`](ARQUITETURA.md) | Arquitetura: threads, locks, o caminho de um quadro, tempo, armadilhas do jogo, testes sem bootar o jogo. **Comece por aqui.** |
| [`ROTEIRO.md`](ROTEIRO.md) | Roteiro: a situação de hoje, os testes que faltam e as prioridades de todos os planos, em ordem |
| [`PLANO_DESEMPENHO.md`](PLANO_DESEMPENHO.md) | Desempenho e imagem: tarefas, medições e as rotinas de teste |
| [`PLANO_WINDOWS.md`](PLANO_WINDOWS.md) | Desempenho no Windows: medidas no Windows de verdade e no Wine |
| [`PLANO_ONLINE.md`](PLANO_ONLINE.md) | Ko-op online: lockstep, modo determinístico, internet sem mexer no roteador, testes |
| [`PLANO_RPG.md`](PLANO_RPG.md) | O modo RPG opcional: desenho, endereços do jogo, o que foi testado |
| [`PLANO_ARVORE.md`](PLANO_ARVORE.md) | A árvore de passivas do RPG, as habilidades ativas e a dificuldade |
| [`PLANO_PERSONAGENS.md`](PLANO_PERSONAGENS.md) | Lutadores extras: liberação, números dos personagens, fórmula de dano, o que funciona na história |
| [`PLANO_AJUSTES.md`](PLANO_AJUSTES.md) | Ajustes e extras pedidos nos testes de 03/12/2026 (golpes, golpes finais, estátuas da Warrior Shrine) |
| [`PLANO_LUTADORES_NOVOS.md`](PLANO_LUTADORES_NOVOS.md) | Lutadores novos em números novos (92 em diante), sem trocar os do jogo |
| [`PLANO_KLEBER.md`](PLANO_KLEBER.md) | O Kleber, o primeiro lutador novo: formatos do modelo e das texturas, conversor |
| [`GUIA_PERSONAGEM_NOVO.md`](GUIA_PERSONAGEM_NOVO.md) | Receita para pôr um personagem 3D novo no jogo |
| [`PLANO_JOGADOR3.md`](PLANO_JOGADOR3.md) | Terceiro jogador de verdade, base para 3º/4º jogador (pausado) |
| [`PLANO_CORRECOES.md`](PLANO_CORRECOES.md) | Correções: save state de depuração, trava da Wu Shi, HUD, escurecimento e luta lenta contra o Sub-Zero (resolvidos); textura parada (espera um save) |
| [`PLANO.md`](PLANO.md) | Histórico: o diário de investigação até 13/11, com a evidência de cada correção |
| [`MODDING.md`](MODDING.md) | Endereços e formatos do jogo (level select, fases, golpes, animações, `GAMEDATA.WAD`, bloom...) |
| [`ESTADO.md`](ESTADO.md) | Estado técnico, o diário (o mais novo primeiro) e como publicar uma versão |
| `notas/` | O texto de cada versão publicada e notas de investigação |

## Contribuir

Veja o [`CONTRIBUTING.md`](CONTRIBUTING.md). Em resumo: nunca envie dados do jogo, mantenha o renderizador bit a bit exato (há testes de replay para isso) e mantenha a documentação em dia com o código.

<a id="licenca"></a>

## Licença

[GPL-3.0](LICENSE), a mesma do PS2Recomp, de onde `patches/` deriva.

<a id="creditos"></a>

## Créditos

- **[Lagando](https://github.com/lagando)**: recompilação estática, correções do runtime, modo RPG, lutadores extras, lutas das estátuas e todo o resto deste projeto. Site: [lagando.com.br/shaolinmonks](https://lagando.com.br/shaolinmonks/).
- [PS2Recomp](https://github.com/ran-j/PS2Recomp), de ran-j: o recompilador e o runtime sobre os quais este projeto é feito.
- *Mortal Kombat: Shaolin Monks* © Midway / Warner Bros. Interactive Entertainment. Projeto de fãs, sem fins lucrativos e sem afiliação com os detentores dos direitos.
