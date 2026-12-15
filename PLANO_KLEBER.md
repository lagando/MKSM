# Plano: o Kleber, personagem novo em 3D

Pedido do usuário (12/12): pôr no jogo o **Kleber**, um personagem 3D dele. Primeiro com o visual (modelo e textura) no lugar de um lutador que já existe; depois com animações e ataques novos.

O caminho geral, para repetir com outro personagem, fica no [`GUIA_PERSONAGEM_NOVO.md`](GUIA_PERSONAGEM_NOVO.md); este plano é o histórico do Kleber.

Formato dos outros planos: tarefas na ordem, cada uma com o que fazer, como verificar e quando está pronta. Nada do jogo vai para o git (`CLAUDE.md`, "Legal"): extratores e conversores entram, arquivos tirados do WAD ficam fora. O modelo, as texturas e as animações do Kleber são do usuário e podem entrar.

## 1. Em qual corpo o Kleber entra

A troca é de visual: o Kleber usa o esqueleto, a tabela de golpes e a entrada no WAD de um lutador que já existe. Na ordem do usuário:

| Ordem | Corpo | Número | O que ele tem hoje | Bom | Ruim |
|---|---|---|---|---|---|
| 1ª | **Homem de Terno** | 6 | 1 animação própria; usa os golpes do Kung Lao, mas no corpo dele ficam de braços abertos (as animações do Kung Lao não tocam nesse esqueleto); nome no HUD "MAN IN SUIT" | ninguém sente falta dele; humano, do tamanho de um lutador | sem golpes que acertem: o Kleber só luta depois das animações novas (§4 e §5) |
| 2ª | **Goro (outro)** | 57 | golpes e especiais próprios (`0x5E8..0x607`), dano 1,5× na história, fica parado de braços abertos | luta desde o primeiro dia: só o visual muda | esqueleto de 4 braços e ocupa 2 vagas de modelo (não cabe em salas como a Warrior Shrine); um Kleber de 2 braços nesse esqueleto precisa de pesos que ignorem os braços de baixo |
| 3ª | **Kabal** | 73 | 2 animações próprias; usa os golpes do Kung Lao e zera a história (100%) | esqueleto humano em que as animações do Kung Lao tocam: luta desde o primeiro dia com os golpes dele | o Kabal some da lista (ou vira o Kleber) |

**Decisão de partida:** seguir a ordem do usuário (Homem de Terno). A K0 confere se o esqueleto dele aceita o modelo do Kleber; se não, passa para o Goro (outro) e depois para o Kabal, sem refazer o que já valeu (WAD, texturas, conversor).

**Mudança pedida (14/12): "as animações todas do Liu Kang nele".** Animação de um lutador só toca num corpo com o mesmo esqueleto (os golpes do Kung Lao deixam a Shiva e o Homem de Terno de braços abertos), então o Kleber precisa do **esqueleto do Liu Kang**. Dois caminhos:
1. **Kleber no lugar do visual do Liu Kang** (modelo e textura dentro do pacote dele, como mod que liga e desliga): todos os golpes, especiais, combos, fatalities, loja e história funcionam de uma vez. O mais simples e completo; com o mod ligado, o Liu Kang vira o Kleber.
2. **Kleber como lutador à parte** (no lugar do Homem de Terno) com o esqueleto do Liu Kang e as animações dele carregadas junto (como os doadores escondidos): bem mais trabalho e risco.
**Atualizado (14/12): o Kleber vai num número novo** (`PLANO_LUTADORES_NOVOS.md`, L7), não no lugar do Homem de Terno: o usuário quer 200+ lutadores, e "colocar por cima não resolve". O Homem de Terno fica só como corpo de testes da conversão. **Decidido antes pelo usuário (14/12): o 2**, o Kleber como lutador à parte (no lugar do Homem de Terno, que continua sendo o corpo do jogo que ele ocupa), com o esqueleto do Liu Kang e as animações dele carregadas junto. O Liu Kang continua existindo. **Regra (usuário, 14/12): o Liu Kang não pode sair do jogo nem mudar.** Nada do pacote dele no WAD é trocado (modelo, texturas, animações): o Kleber só usa uma cópia das animações dele, carregada à parte (como os doadores escondidos), e as entradas trocadas são as do Homem de Terno. Teste obrigatório antes de publicar: o Liu Kang jogando sozinho, no Ko-op e na mesma partida que o Kleber, igual a antes (golpes, fatalities, loja, história). Nos dois, a K1 passa a mapear o pacote do Liu Kang e a K3 o modelo dele.

## 2. O que já se sabe

- **Pacotes:** cada lutador é um conjunto de entradas do `GAMEDATA.WAD` (7 pedaços de 400 MB, formato "PWF ", entradas comprimidas em EWDF; `MODDING.md` §8). A fase pede o pacote com `func_3195F8` (`PLANO_PERSONAGENS.md`, "Banco e carga").
- **Animações:** cada lutador tem uma faixa contígua na tabela de animações (`0x62EEA8 + n×0x370`); registro de `0x70` bytes em `rd32(0x6B3008) + anim×4`, índice no banco em `0x6C8A28`, quadros em `rd32(0x6B3004) + posição×8` (`PLANO_PERSONAGENS.md`, "Registrar animação de outro lutador").
- **Golpes:** nó de `0x38` bytes: `+0x00` animação, `+0x08` condições, `+0x14` botão, `+0x24` próximo nó; já enxertamos nós em listas (Jade, os sem golpes).
- **Acerto do golpe (12/12, Shiva):** o acerto vem dos **eventos da animação** (comandos por quadro no interpretador `func_345B10`): definição do golpe, `0x6F` e `0xAB`/`0xAC` acendendo e apagando os membros que batem em `+0x248` do controle do lutador. As animações da Shiva não têm esses eventos; o runtime os injeta nos quadros certos (`golpesShiva`, `mksm_rpg.cpp`), e ela acerta. É a receita dos ataques do Kleber (K6, K8): animação nova + eventos injetados (ou gravados no banco, quando a K7 decifrar o formato).
- **Nome no HUD:** texto do jogo `0x67c + número do lutador`, já trocável pelo sistema de idiomas (`ARQUITETURA.md`, "Idioma"): "KLEBER" no lugar de "MAN IN SUIT" é uma linha.
- **Desenho:** o personagem é desenhado pela VU1 a partir de pacotes do VIF (vértices, pesos e matrizes dos ossos); o runtime já passa por esse caminho (`ps2_vu1_jit.cpp`, `gs_*`).

## 3. O que o usuário entrega

- **Modelo:** de preferência GLB (glTF binário); FBX ou OBJ também servem para a malha. **O Kleber não tem esqueleto nem pesos (12/12)**, e não precisa ter: a K3b encaixa nele o esqueleto do próprio corpo do jogo e calcula os pesos. O usuário só entrega a malha, de preferência em pé, em pose de T ou A, olhando para a frente, em escala de metro. Tamanho de PS2: ~3.000 a 5.000 triângulos (o conversor reduz se passar).
- **Texturas:** PNG; vão virar 256×256 ou menores, com paleta de 16 ou 256 cores (formato do GS).
- **Depois (§4):** animações no mesmo esqueleto (Blender: uma ação por golpe) e, para cada golpe, quais quadros acertam e com que parte do corpo.

## 3b. Receber o modelo (pronto em 14/12)

O usuário põe os arquivos em `kleber/` (instruções em `kleber/LEIA.md`) e roda `python3 scripts/kleber_avaliar.py kleber/<arquivo>`: lê GLB, glTF e OBJ (só numpy e Pillow; FBX passa pelo Blender), mostra triângulos, tamanho, eixo de cima, esqueleto, pesos, animações e texturas, compara com o alvo (~5.000 triângulos, atlas de 512×256) e grava as texturas e uma prévia de frente e de lado para conferir a pose. Testado com um GLB montado (boneco em T, textura embutida) e um OBJ.

**Avaliação do modelo recebido (14/12, `balacomak.fbx`, na raiz do projeto, fora do git):** FBX binário 7700, feito no Maya. O Kleber é **uma bala com pés, mãos e um AK** (nomes `Bala01_cabeca/corpo/maos/olhos/pes` e as peças `AK_LP_08_04_...`), não um humano.

| | Kleber | Alvo (Homem de Terno) |
|---|---|---|
| Malhas | 70 peças soltas | uma malha |
| Triângulos | 108.766 | ~3.000–5.000 |
| Esqueleto e pesos | nenhum (uma animação "Take 001") | o do corpo do jogo |
| Texturas | 28 de cor (`BaseColor`) + normal, rugosidade, metal e AO (PBR); **não vieram junto** | um atlas de 512×256, 256 cores |
| Tamanho no arquivo | 3,9 cm de altura | **tamanho de um humano** (pedido do usuário, 14/12): o conversor escala para a altura do corpo do Homem de Terno no jogo |

**Consequências para o plano:**
- **Esqueleto (K3b) fica mais simples:** sem pesos suaves. Cada peça segue um osso inteira (o corpo e a cabeça no tronco, cada pé num pé, cada mão numa mão, o AK numa mão), como um personagem de membros soltos. As animações humanas do corpo do jogo movem pés e mãos, e o corpo da bala acompanha o tronco.
- **Redução de triângulos (20 vezes menos):** o cilindro do corpo e o AK têm a maior parte; precisa de um redutor de malha (o Decimate do Blender, `sudo pacman -S blender`, ou um próprio no conversor).
- **Texturas:** do PS2 só se usa a cor (`BaseColor`); as 28 entram num atlas de 512×256 (o conversor reposiciona os UVs). **Falta o usuário mandar a pasta das texturas.**
- **Formato do modelo do jogo (K3)** continua o passo que falta para tudo isso entrar.
- **Preparação feita (14/12, `scripts/kleber_blender.py`, Blender 5.3 sem tela):** `blender -b --python scripts/kleber_blender.py -- kleber/balacomak.fbx kleber/kleber_ps2.glb [pasta das texturas]` junta as 70 peças em 6 partes por osso (tronco = corpo + cabeça + olhos; pé e mão de cada lado; arma), reduz de 108.766 para 5.000 triângulos (**sem o AK**, pedido do usuário em 14/12, para sobrar definição: tronco 3.700, mãos 350, pés 300; `--com-arma` põe de volta, com tronco 2.600 e arma 1.100), escala para 1,80 m com os pés no chão (×46) e exporta `kleber/kleber_ps2.glb` com prévias de frente e de lado. Sem as texturas, cores provisórias por parte. O rosto olha para −Y. **Metal (14/12, pedido do usuário: "o metallic shader", "o corpo tem que parecer de uma bala"):** o PS2 não calcula metal nem reflexo, então o Cycles **assa** luz, brilho e reflexo (céu em degradê + sol) num atlas único de 512×256 (`kleber/kleber_ps2_atlas.png`): estojo de latão (metal 1, rugosidade 0,32), ponta de cobre (0,28); com as texturas `*_Metallic`/`*_Roughness` do usuário, elas entram no lugar. O brilho fica parado no corpo. **Metal gasto (14/12, pedido do usuário: mais escuro, gasto, "tinta metálica", marcas, reflexos, contraste):** `metal_gasto` no script (procedural, assado no atlas): rugosidade desigual, riscos (ruído esticado), manchas de sujeira, fendas escuras (oclusão), quinas polidas (pointiness), latão e cobre mais escuros, céu mais contrastado e contraste ×1,35 no atlas. Mãos no mesmo latão gasto e olhos em preto metálico (14/12, usuário). **Punhos (14/12, usuário: "fechada, pra dar soco", "perfeitos pra usar os golpes do Kung Lao", "sem definir os dedos, igual no original"):** as mãos do modelo saem e entram punhos lisos, estilo luva (`punho`, 28 cm, um volume liso só, sem polegar, a pedido do usuário), **montados no osso da mão do esqueleto do jogo**: centro na posição de `l_hand`/`r_hand` (convertida: (x, y, z) Blender = (x, z, −y) jogo × 1,80/873; esquerda = +X, frente = −Y) e virados na direção do osso (mão → ponta da mão), com a palma para baixo e o polegar para a frente. Na pose em T ficam flutuando a ~0,65 m de cada lado, a 1,50 m de altura; nos golpes, a frente do punho é o que bate. `--mao-aberta` usa as mãos do modelo. **Braços abaixados (14/12, usuário: "os ombros dele são embaixo, ao lado dos olhos, ele tem que dar soco por ali"):** o script mede a altura dos olhos (0,56 m) e desce os punhos para lá: 0,94 m abaixo do ombro do esqueleto do jogo (454 unidades). O conversor (K4) grava no esqueleto do modelo do Kleber a corrente de cada braço (clavícula até a ponta da mão) 454 unidades mais baixa, com o mesmo comprimento; como as animações giram os ossos, os golpes saem dessa altura (a conferir no jogo). Margem das ilhas de UV 0,02 (com 0,004 a cor das mãos e dos olhos vazava em pontinhos no corpo). Falta: as texturas (o script já as usa, pelo nome do material), o atlas de 512×256 e a altura exata do corpo do jogo (K3).

## 4. Tarefas

- [x] **K0 Ferramenta do WAD** (14/12): `scripts/wad.py list|extract|replace`; o EWDF é DEFLATE puro (`zlib`), e a troca vai numa pasta `extraido_mod/` (links + cópias só do `.WAD` e do pedaço), no lugar da entrada, com o tamanho novo no índice (bits 22–40; sem ele o jogo trava no boot). O `WADCRC.BIN` não é conferido. **Prova:** a paleta da fonte do menu (entrada 31, `.P2N`) pintada de vermelho deixou o "PRESS START" vermelho. **Limite:** o dado novo tem de caber no espaço da entrada original (até a próxima) e no buffer de saída do índice; maior que isso pede mexer no layout (`MODDING.md` §8). Formato `.P2N` no `MODDING.md` §8. Tarefa original: (`scripts/wad.py`, já prevista em `MODDING.md` §8): `list` (tabela), `extract ID` (com a descompressão EWDF, reimplementando `0x466690`/`0x4667F8`) e `replace ID arquivo` (acrescenta no fim e regrava a entrada). Conferir se o jogo checa o `WADCRC.BIN` (`FreeWadCRCBuffer`) e, se checar, atualizar ou desligar no runtime.
  - *Verificar:* extrair e reinserir uma entrada sem mudar nada → o jogo abre igual; trocar uma textura de menu por outra visível.
  - *Pronta quando:* uma entrada trocada aparece no jogo, sem travar, nos dois sistemas.
- [x] **K1 Achar as entradas do corpo escolhido** (14/12): leituras do CD na sala do tutorial (`MKSM_SALA=0x61`) com cada corpo, convertidas em entradas do WAD e comparadas com as do Liu Kang. Cada corpo é um bloco de entradas seguidas:

  | Corpo | Entradas | `…LES.WAD` | `…ES.WAD` (texturas) | `…PS2.bin` (modelo) | tabelas | `…nim.rtt` (animações) | extras |
  |---|---|---|---|---|---|---|---|
  | Homem de Terno (6) | 5977–5984 | 5977 (15 KB, WAD interno de 22 arquivos) | 5980 (144 KB) | 5981 (206 KB) | 5982 (544 B), 5983 (1736 B) | 5984 (44 KB) | — |
  | Kabal (73) | 6647–6654 | 6647 (sem compressão, 2560 B) | 6650 (156 KB) | 6651 (307 KB) | 6652, 6653 | 6654 (22 KB) | — |
  | Goro 2º (57) | 6487–6496 | 6487 (9,6 KB) | 6490 (167 KB) | 6491 (338 KB) | — | 6494 (805 KB) | `…ERG.DT2` 6492, `…ERG.DAT` 6493, `bin` 6495, `oro_sf.dat` 6496, e 6919 (sem compressão, 240 KB) |

  O `…ES.WAD` do Homem de Terno é um WAD interno (mesmo cabeçalho "PWF ", setor `0x80`, entradas simples) com 2 texturas P2N: o atlas do corpo, 512×256 (paletó, mãos, rosto, cabelo, óculos), e uma de 128×64. O modelo (`…PS2.bin`) começa com `"2EMP"` e tem floats (K3).
  Tarefa original: **K1 Achar as entradas do corpo escolhido:** logar os pedidos do `Async_DataLoad`/`func_3195F8` ao carregar o Homem de Terno (6) como jogador (`MKSM_SALA=0x61 MKSM_LUTADOR=6`): quais arquivos são o modelo, as texturas e as animações. Repetir com o Goro 57 e o Kabal 73 para ter as três opções mapeadas.
  - *Pronta quando:* a lista de entradas de cada um, com tamanho e tipo, está anotada aqui.
- [x] **K2 Formato da textura** (14/12, com textura de teste): `scripts/p2n.py png|p2n` converte P2N ↔ PNG (paleta CSM1, alfa 0–`0x80`; o PNG é reduzido a 256 cores). **Prova:** o atlas do Homem de Terno trocado por um xadrez colorido (WAD interno 5980 remontado e regravado com o `wad.py`) apareceu no corpo dele, andando e lutando. **Falta, do usuário:** a textura do Kleber. Como a malha dele é outra, a textura dele só serve junto com o modelo (K4); para ver o Kleber com o corpo do Homem de Terno antes disso, seria preciso pintar a textura no mapeamento do atlas do terno (`textura_terno_original.png`). Comando:

  ```
  python3 scripts/wad.py extract extraido_full 5980 terno.wad    # e separar as texturas do WAD interno
  python3 scripts/p2n.py png textura.p2n textura.png
  python3 scripts/p2n.py p2n nova.png textura.p2n nova.p2n
  ```
  Tarefa original: **K2 Formato da textura:** decodificar as texturas do pacote (formatos do GS: PSMT8/PSMT4 com CLUT, tamanhos) e escrever o conversor PNG → textura do jogo.
  - *Verificar:* trocar a textura do Homem de Terno por uma de teste (xadrez colorido) e ver no jogo.
  - *Pronta quando:* **o Homem de Terno aparece com a textura do Kleber** (primeiro marco pedido pelo usuário).
- [ ] **K3 Formato do modelo** (começado em 14/12). **Já se sabe** do `…PS2.bin` do Homem de Terno (entrada 5981, 206.000 bytes):
  - Começa com `"2EMP"`; em `0xD4`, **o esqueleto**: 30 registros de `0x4C` bytes (`+0` offset do próximo, `+4` = `0x0A`, `+8` índice do pai, −1 = raiz, `+0xC` nome de 32 bytes, `+0x2C` posição em floats, depois `0`, `-0`, `-0`, `0xBC`, `0`). Ossos: `pelvis`, `abdomen`, `chest`, `neck`, `head`, `head_end`, e de cada lado `clavicle`, `shoulder`, `bicep`, `forearm`, `wrist`, `hand`, `hand_end`, `thigh`, `calf`, `foot`, `toe`, `toe_end`. Posições em unidades do jogo, Y negativo para cima: pés em 0, bacia em −510, topo da cabeça em −873. **Tamanho de um humano = 873 unidades** (para o Kleber).
  - Em `0x9BC`, um cabeçalho de malha (433 = `0x1B1`, provável número de vértices) e, de `0x9F0`, registros de vértice de 64 bytes (433 × 64 = `0x6C40`): inteiros de 16 bits (posição, talvez normal e UV), índices de osso (o 1º vértice no osso 25, `r_hand`, e os outros −1) e o que parecem pesos. **Falta:** escala e referência das posições (parecem relativas ao osso), UV, as outras malhas do arquivo e onde entra a textura.
  - O arquivo do Kabal (6651) tem outro arranjo de cabeçalho (o esqueleto não está em `0xD4`).
  - **Malha decifrada (14/12, `scripts/modelo_ps2.py`):** depois do esqueleto, blocos ligados, um por osso (cabeçalho de `0x34`: próximo bloco, `0x0B`, 2, nº de índices, nº de vértices, 1, até 4 ossos, `0xBC`, início dos vértices, início das faixas). Vértice de 64 bytes em inteiros de 16 bits: 0–2 posição em relação ao centro do modelo (= posição do jogo + (0, 465, 22)), 3–5 normal ÷ 4096, 7–8 UV ÷ 4096, 9 peso ÷ 4096, 15–17 posição relativa ao osso. Faixas de triângulos: cabeçalho de `0x14` (0, `0x10`, nº de faixas, nº de índices, ponteiro) e índices de 16 bits, com o bit `0x8000` começando uma faixa. **Prova:** o Homem de Terno inteiro exportado para OBJ (30 ossos, 61 blocos, 2.914 vértices, 4.094 triângulos) e renderizado no Blender com a textura dele, certo de frente e de costas. **"Sai e volta" (14/12):** `modelo_ps2.py --ida-e-volta` lê e grava o arquivo de novo, e o Homem de Terno sai idêntico byte a byte (206.000 bytes). Achado no caminho: o campo `+0xC` do bloco é o número de triângulos (índices − 2 × faixas) e o `+0x14` é quantos ossos o bloco usa (há blocos com 2 ossos e pesos divididos). Cabeçalho do arquivo: `+0xC4` nº de ossos, `+0xC8` nº de blocos, `+0xCC` = `0xD4` (início do esqueleto), `+0xD0` desconhecido (`0x2A5B4`), `0x80..0xBC` parece lixo da ferramenta. **Falta:** os campos 13–14 do vértice e o modelo do Liu Kang (caminho 2).
  Tarefa original: **K3 Formato do modelo:** decodificar a malha (pacotes do VIF para a VU1: posições, normais, UVs, pesos e índices dos ossos, divisão em lotes) e o esqueleto (quantos ossos, hierarquia, pose de referência).
  - *Verificar:* exportar o modelo original do Homem de Terno para OBJ/GLB e abrir no Blender com o esqueleto certo.
  - *Pronta quando:* o original sai e volta (reimportado no formato do jogo) sem mudar o desenho.
- [ ] **K3b Esqueleto e pesos do Kleber (ele não tem):** usar **o esqueleto do corpo escolhido**, tirado na K3 (mesmos ossos, mesma hierarquia, mesma pose de referência), para que as animações do jogo e as novas sirvam sem conversão de esqueleto.
  1. **Encaixe:** pôr a malha do Kleber na pose de referência do corpo (escala pela altura, centro no quadril, frente no mesmo eixo). Pose diferente (T contra A) se acerta girando os ombros do esqueleto do jogo, ou o usuário posa o Kleber no Blender.
  2. **Pesos automáticos:** o Blender sem tela (`blender -b --python`, script em `scripts/kleber_rig.py`) faz "pesos automáticos" (difusão de calor, a mesma do "Ctrl+P → With Automatic Weights") com o esqueleto do jogo e exporta GLB com esqueleto e pesos. O Blender não está instalado (12/12; no Arch, `sudo pacman -S blender`, o usuário instala). **Sem Blender:** o conversor dá a cada vértice os dois ossos mais próximos (distância ao segmento do osso, peso pela distância), pior nos ombros e no quadril, mas sem depender de nada.
  3. **Limites da VU1:** no máximo os ossos por vértice e por lote que o formato do jogo aceita (medidos na K3); o conversor corta os pesos menores e renormaliza.
  - *Verificar:* o GLB com esqueleto e pesos aberto no Blender, mexendo os ossos à mão: braços e pernas acompanham sem rasgar; e, no jogo (K4), o Kleber andando com as animações do corpo.
  - *Pronta quando:* o Kleber deforma bem nas animações de andar, apanhar e um golpe do corpo; ajustes finos (pintar pesos) ficam com o usuário no Blender, se ele quiser.
- [ ] **K4 Conversor do Kleber** (começado em 14/12): `scripts/kleber_ps2.py <preparado.glb> <modelo_base.ps2bin> <saida.ps2bin>` grava o modelo no formato do jogo sobre o esqueleto do modelo de base (tronco no `pelvis`, punhos em `l_hand`/`r_hand`, pés em `l_foot`/`r_foot`), com a corrente de cada braço 454 unidades mais baixa. Campo 13 do vértice = osso − 256 (deduzido: −231, −232, −234, −250 nos ossos 25, 24, 22, 6), 14 = −1. **Conferido:** o Kleber convertido e lido de volta pelo `modelo_ps2.py` aparece certo, com a textura, de frente e de costas (22 blocos, 5.000 triângulos, 7.741 vértices). **Tamanho:** 529 KB contra 206 KB do modelo do Homem de Terno (64 bytes por vértice; as costuras da textura duplicam vértices): no lugar do Homem de Terno só cabe com ~1.700 triângulos; maior, pela pasta de mod (L1). Falta: testar no jogo e o esqueleto do Liu Kang. Tarefa original: GLB/FBX do usuário → formato do jogo, casando os ossos do Kleber com os do corpo escolhido (tabela de nomes), reduzindo triângulos e pesos ao limite da VU1 e gerando as texturas da K2.
  - *Verificar:* o Kleber no jogo, andando e apanhando com as animações do corpo; sem pedaços esticados.
  - *Pronta quando:* **o Kleber joga a sala do tutorial e uma fase inteira** sem travar; se o esqueleto do Homem de Terno não servir, refazer a K1–K4 no Goro (outro) ou no Kabal (§1).
- [ ] **K5 Nome e lista:** "KLEBER" no HUD (linha `0x67c + número` nas tabelas de idioma) e no painel de escolha (`kFighters`, `ps2_runtime.cpp`), com a região da árvore do RPG.
  - *Pronta quando:* o painel e o HUD mostram Kleber nas três línguas.
- [ ] **K6 Ataques com o que já existe:** enquanto as animações novas não chegam, ligar aos botões do Kleber animações que toquem no esqueleto dele, com os dados de acerto escritos no registro (receita da Shiva, §2: eventos injetados como em `golpesShiva`).
  - *Verificar:* contar no `hookDamage` os acertos no Oni da sala do tutorial (defender antes com L2: lá ninguém acerta sem defender).
  - *Pronta quando:* quadrado, triângulo e bola acertam.
- [ ] **K7 Formato da animação:** decodificar o banco de quadros (rotação/posição por osso e por quadro, compressão) e exportar uma animação original para o Blender.
  - *Pronta quando:* uma animação sai e volta sem mudar o movimento no jogo.
- [ ] **K8 Animações novas do Kleber:** conversor das ações do Blender → banco do jogo, **substituindo** animações que o corpo já tem (mesmo número; os nós de golpe e a memória do pacote não mudam). Só depois, se precisar, acrescentar números novos (faixa da tabela, registros de `0x70` e espaço no pacote).
  - *Verificar:* cada animação nova toca no botão dela, com o tempo certo.
  - *Pronta quando:* **o Kleber tem os golpes dele**, acertando (dados de acerto da K6) e sem animação quebrada.
- [ ] **K9 Especiais e efeitos** (projétil, fogo, agarrão próprio): depois de tudo, um por vez, a partir dos especiais que o corpo já tem.

## 5. Riscos

- **Formato sem documentação:** o modelo e as animações são do motor da Paradox/Midway; a K3 e a K7 são engenharia reversa sem garantia de prazo.
- **Esqueleto e pesos criados por nós:** como o Kleber não tem esqueleto, ele ganha o do corpo do jogo (K3b). Proporções muito diferentes das do corpo (braços bem mais longos, cabeça enorme) deformam nas animações do jogo; nesse caso, ajustar a malha ou, na K8, fazer animações próprias nesse mesmo esqueleto.
- **Memória:** o pacote novo não pode passar do tamanho do original sem mexer na área de memória do jogador (`ARQUITETURA.md`, tabela de áreas em `0x64E998`).
- **Distribuição:** o conversor entra no git; o pacote convertido do Kleber depende de arquivos do jogo e é montado na máquina de cada um, como o resto (o zip compila a partir da ISO do usuário).
