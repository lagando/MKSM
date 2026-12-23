# Guia: pôr um personagem 3D novo no jogo

Receita geral, montada com o Kleber (`PLANO_KLEBER.md` é o histórico dele). **Estado em 15/12:** funciona de ponta a ponta. O Kleber é o lutador 92, com o corpo, os golpes, os especiais e a fatality do Liu Kang, joga junto com o Liu Kang no co-op, é lembrado no save e vai nas pastas portáteis. Atualize este guia quando um passo novo funcionar.

## Caminho rápido (personagem novo chegando)

1. **Avaliar** o arquivo que o usuário mandou (passo 1): triângulos, partes, texturas, esqueleto.
2. **Preparar no Blender**, com uma configuração JSON por personagem (`scripts/personagens/<nome>.json`; exemplo: `seu_siriguejo.json`):

```bash
blender -b --python scripts/preparar_blender.py -- <modelo.fbx> modelos/<nome>/<nome>.glb scripts/personagens/<nome>.json
```

   A configuração diz: altura (1,80 m), **qual osso cada peça do modelo segue** (`"Left_hand": "l_hand"`; ossos do Liu Kang: `pelvis`, `head`, `l_bicep`, `l_forearm`, `l_hand`, `l_foot`…), a **cor de cada material** quando as texturas do modelo não vieram (pelo nome do PNG que o material pedia: Skin, Shirt, Pants…), a pupila (opcional) e os triângulos (~2.800 no Liu Kang, ~2.400 no Kung Lao). Sai o GLB, o atlas 512×256 e as prévias. Confira a prévia antes de instalar. O `kleber_blender.py` é o do Kleber (feito à mão para ele).

3. **Instalar** (um comando; passos 3–10 feitos pelo script):

```bash
python3 scripts/lutador_novo.py --nome NOME --numero 93 --corpo 0 --glb <pasta>/saida.glb --atlas <pasta>/saida_atlas.png
```

   `--numero`: 92 em diante, um por personagem (o Kleber é o 92, o Seu Siriguejo o 93). `--ajustar-bracos`: mede onde estão as mãos do modelo e desce/estica a corrente do braço do esqueleto até lá (personagem de braços baixos ou compridos; o Seu Siriguejo desceu 322 e esticou 1,5×). `--brilho`: reflexo (60 no metal do Kleber, 30 no Seu Siriguejo). `--corpo`: o lutador do jogo de quem ele herda corpo e golpes (0 Liu Kang, o mais limpo; 1 Kung Lao: o chapéu dele aparece na cabeça do personagem, ainda sem solução). O script acha os IDs do corpo, o material da textura e uma vaga cortada livre para os arquivos (`arquivos=`), e grava `mods/lutadores/<nome>.txt` e `mods/lutadores/<nome>/`. Se disser "não cabe", volte ao passo 2 com menos triângulos.
4. **Testar:** `MKSM_MODS=$PWD/mods MKSM_SALA=0x62 MKSM_LUTADOR=93` (sala com três Onis longe) e comparar com o lutador do corpo (passo 8, "Como conferir os golpes"). Fatality: passo 8.
5. **Pastas portáteis:** `scripts/empacotar_linux.sh` e `scripts/build_windows.sh` (copiam o `mods/`).
6. **Documentar** o que for novo aqui e no `PLANO_LUTADORES_NOVOS.md`.

**Emendas (15/12):** cada peça segue um osso inteiro, e na animação as peças se afastavam nas juntas (o Seu Siriguejo "soltando"). O conversor dá a cada peça um 2º osso, o da peça vizinha mais perto da raiz no esqueleto (antebraço → bíceps → corpo, olhos → corpo, pés → corpo): o que encosta na vizinha segue o osso dela e o peso cai com a distância, então as pontas ficam coladas e a peça estica. Ligado de fábrica; `--sem-colar` desliga.

**Pele com pesos automáticos (15/12, Po, Caranguejo, Formiga):** para modelo de uma peça só em pose T (braços abertos), `"pele": true` na configuração do `preparar_blender.py` junta tudo numa malha "pele", e o conversor dá a cada vértice os 2 ossos do Liu mais perto (distância ao segmento de cada osso até o filho; um osso do lado esquerdo não pega o lado direito) com o peso pela distância. Não precisa de esqueleto nem de pesos no arquivo. Regras que o jogo cobra (cada uma travou a carga): até 2 ossos por bloco, os do bloco em corrente (filho e ancestral), o peso k do osso k da lista, até ~120 vértices por bloco de 2 ossos e até 95% do espaço do corpo (por isso ~2.200 triângulos na pele, contra 2.800 em peças rígidas). Exemplos: `scripts/personagens/po.json`, `caranguejo.json`, `formiga.json`. Ajustes da pele que o Po pediu (15/12): o tronco inteiro (quadril ao pescoço) segue a pelve; a perna só pega vértices abaixo do quadril e o braço só os de fora do ombro (numa barriga larga a frente da calça ficava mais perto da coxa, e a coxa dobrada da postura a puxava por cima da barriga); o 2º osso só numa faixa estreita da junta (sem a "capa" na axila). Textura: `"regioes"` mantém os UVs do autor, cada material numa região do atlas (o recorte automático borrava o rosto); a cabeça inteira (do pescoço para cima) segue só o osso da cabeça (com o pescoço pegando a parte de baixo do rosto a animação dobrava a cara); `"protege": ["eyes"]` deixa os olhos fora da redução de triângulos; braços e ombros: o conversor acha onde o tronco acaba no modelo (onde o corte vertical cai para a grossura do braço; `onde_comeca_o_braco`), põe o pivô do braço (bíceps) ali e estica o resto para a mão ficar no lugar (com o pivô fora do corpo o braço puxava a pele das costas numa "capa"), passa do tronco para o braço aos poucos nessa linha e, perto do corpo, o braço só pega a altura do braço (a lateral da barriga embaixo fica no tronco); a perna do esqueleto não pega nada fora da largura do corpo. **Outro lutador como base** (15/12, Lulu com o Sub-Zero): `--corpo 88` no `lutador_novo.py` (ou `"corpo": 88` no `personagem.json`) e o personagem fica com os golpes, especiais e fatality do Sub-Zero; o esqueleto dele tem os mesmos nomes de osso do Liu Kang. O espaço do corpo dele é menor (~1.000 triângulos de pele), mas o **arquivo cresce** quando não cabe (abaixo). **Arquivo maior (L9, 15/12):** quando os blocos não cabem no espaço do corpo e o corpo é o último objeto do arquivo (Liu Kang, Sub-Zero), o corpo cresce e a cauda (dois registros de 0x70 bytes, caixas de colisão) vai para o fim; os ponteiros **de dentro** da cauda (+0 próximo registro, +0x40, +0x60) andam junto. Era isso que travava a carga antes (só o "próximo" do último bloco era corrigido). Lulu com 2.000 triângulos num arquivo de 445 KB (o original do Sub-Zero tem 273 KB) carrega e luta. Com outro objeto depois do corpo (Kung Lao) o limite antigo continua. **Pesos do Blender** (`--pesos-blender` ou `"pesos_blender": true`): a pele ganha os pesos pela difusão de calor do Blender (`scripts/pesos_blender.py`; vértices unidos por posição antes, ossos = os segmentos do conversor), com as mesmas regras de máscara; juntas e mangas dobram macio (Lulu). Sem o Blender instalado, volta para a distância. **Cores:** o atlas vira 256 cores pela libimagequant quando o Pillow tem (o FASTOCTREE fazia faixas e contorno quebrado no rosto). **Modelo pesado (15/12, 18 e Lagando):** `"assar_do_original": true` pinta o atlas a partir da malha antes da redução (raio a raio), `"uv_pedacos": [89, 0.006]` recorta o atlas em pedaços grandes (com o padrão, um modelo de 63 mil triângulos virava centenas de losangos e a estampa borrava), `"cabeca": {"fracao": 0.13, "triangulos": 1100, "uv_escala": 2}` guarda triângulos e pixels para o rosto (duas passadas de redução) e `"girar": -90` endireita modelo que veio de lado. **Limite no corpo do Liu Kang:** com blocos de 2 ossos, crescer o arquivo travou a carga (Lagando com 3.500 triângulos, como o Po perto do fim do espaço); no Sub-Zero cresceu sem problema; no Liu, fique dentro do espaço (~2.600 triângulos). **Kintaro** (quatro braços) e **Shao Kahn** (elmo e ombreiras vêm de outro arquivo e aparecem por cima) não servem de base por enquanto. **Textura 512×512 (15/12, teste):** `"atlas_tamanho": [512, 512]` no preparo e o `p2n.py` refaz o cabeçalho (o jogo tira o resto da largura e da altura). No corpo do Liu Kang o pacote de texturas vai a 275 KB (o original tem 150 KB) e a carga trava, como o Kleber com 265 KB: há um teto de memória de texturas por lutador. Para textura mais nítida, falta achar onde o jogo reserva essa memória. Fica 512×256. **Costuras soldadas (15/12):** o importador separa a malha nas costuras da textura e a redução abria buracos em todas elas (dava para ver através dos braços na corrida); o preparo agora solda os vértices na mesma posição antes de reduzir (1.671 arestas abertas no Lagando caíram para 0; as que sobram nos outros são peças soltas de verdade: olhos, mechas, enfeites). Malha soldada também ocupa menos (Lagando: 297 → 234 KB com os mesmos triângulos). **Limite do corpo do Liu Kang:** com 2 ossos por bloco, passar de ~305 KB de blocos trava a carga mesmo crescendo o arquivo (Lagando com 3.500 triângulos antes da solda, 392 KB; e com 5.000 soldados, 427 KB); o Lagando ficou em 3.300 (298 KB). Para mais, a base tem que ser outra (no Sub-Zero o arquivo cresceu até 618 KB). **Pernas (15/12):** o y do jogo é negativo para cima; a regra "perna só abaixo do quadril" estava com o sinal trocado e as pernas da pele ficavam presas no tronco (não mexiam na corrida: Lagando, e também Po, Caranguejo, Formiga, Galinha, Lulu e 18, todos reinstalados). **Cotovelo no lugar (15/12):** no ajuste do braço, o osso que vai para o ombro do modelo é o `shoulder` (Liu Kang: clavícula 11, ombro 107, bíceps 175 no meio do braço, cotovelo 234, punho 359); antes era o `bicep`, e o cotovelo caía a 30% do braço (Lagando dobrava perto do ombro). **Gola larga:** `--ombro-mais N` (ou `"ombro_mais"`) começa o braço N unidades além do ombro só nos pesos: a gola de pele da Lulu ficava no braço e esticava em "asas". **Pose A** (15/12, Lulu: braços inclinados para baixo): `--pose-a` (ou `"pose_a": true`) levanta os braços para a pose T antes dos pesos (`endireitar_bracos`: reta do braço pelo meio de cada fatia, girada em volta de onde encontra o tronco; a saia embaixo não gira). Sem isso o pivô do braço ia para a altura das mãos e a manga virava uma "tábua" na animação. **Montar todos de uma vez** (15/12): `python3 scripts/montar_mods.py` refaz o `mods/` com os lutadores de `scripts/personagens/*.json` (cada um com `"fonte"` = modelo original em `personagens/`, fora do git, ou `"pronto"`, e `"instalar"` = os argumentos do `lutador_novo.py`), em ordem de número; refeitos assim, Seu Siriguejo, Caranguejo, Formiga e Galinha saem idênticos byte a byte. Os `modelo.bin`/`texturas.bin` prontos têm o modelo e as texturas do Liu Kang do ISO: não vão para o git (vão nos zips do release). **Modelo sem braços** (15/12, Galinha: asas coladas no corpo): `--sem-bracos` no `lutador_novo.py`, nada segue o braço (sem isso o conversor achava "mãos" nas laterais do corpo e a guarda do Liu puxava o tronco numa "barraca"). **Arquivo `.blend`** abre direto; `"remover"` tira objetos que não são do personagem, `"texturas"` liga uma imagem ao material (o material é refeito: o da Galinha tinha uma 2ª saída de cor lisa ativa) e `"uv"` escolhe a camada de UV quando há várias. **Mudar a forma** (15/12, Caranguejo): `"alargar_tronco"`, `"aumentar_pontas"` e `"pernas_laterais"` no `preparar_blender.py` (casco largo, garras grandes, patinhas acrescentadas; peça fina acrescentada vai no `"protege"` para a redução não achatar); para ver o modelo como o jogo lê, exporte os blocos do `modelo.bin` para OBJ e renderize com descarte da face de trás.

**Armadilhas da preparação (15/12, Seu Siriguejo):** o FBX trazia uma animação ("Take 001") que o exportador do glTF reaplicava por cima das transformações (as peças saíam em lugares absurdos; agora a preparação apaga as animações); peças filhas de outras peças (a preparação tira a hierarquia guardando a posição); texturas que o modelo pede e não vieram (a preparação pinta pela cor da configuração). Arquivos do personagem (FBX, GLB, atlas) ficam em `modelos/` na raiz, fora do git.
- Shape keys (expressões, na Formiga) impedem aplicar modificadores: o preparo as apaga (fica a forma básica).
- Malha sem material (cílios da Formiga): ganha um material cinza escuro; material sem textura e sem cor na configuração fica com a cor que já tem; material cuja textura veio (embutida no GLB) é assado com ela.
- Arquivo `.max` (3ds Max) o Blender não abre: pedir o modelo em FBX, OBJ ou GLB.

## 1. Receber e avaliar o modelo

Arquivos em `kleber/` (ou numa pasta nova do personagem), instruções em `kleber/LEIA.md`.

```bash
python3 scripts/kleber_avaliar.py <pasta>/modelo.fbx
```

Lê FBX binário, GLB, glTF e OBJ (só numpy e Pillow). Mostra peças, triângulos, tamanho, esqueleto, pesos, animações e texturas, e grava uma prévia de frente e de lado. **Armadilhas:** FBX costuma vir sem as texturas (o arquivo só cita os PNG: peça a pasta); OBJ às vezes vem sem o `.mtl`; o tamanho no arquivo pode ser qualquer um (o Kleber tinha 3,9 cm).

## 2. Preparar no Blender (sem tela)

```bash
blender -b --python scripts/kleber_blender.py -- <pasta>/modelo.fbx <pasta>/saida.glb [pasta das texturas] [--com-arma] [--mao-aberta]
```

O que faz, e onde mudar para outro personagem (constantes no começo do script):
- **Partes por osso** (`classificar`, pelo nome do material): cada parte segue um osso inteira, sem pesos suaves; serve para personagem de membros soltos. Humano com pele contínua precisaria de pesos (K3b do `PLANO_KLEBER.md`).
- **Triângulos** (`COTAS`, `--triangulos=N`): padrão ~5.000 no total, o tamanho de um lutador do PS2 (o Homem de Terno tem 4.094); `--triangulos=0` mantém o modelo inteiro. O runtime aguenta mais (tarefa L9 do `PLANO_LUTADORES_NOVOS.md`, com medida de desempenho).
- **Altura** (`ALTURA`): a de um humano do jogo, 873 unidades = 1,80 m.
- **Mãos** (`punho`, `TAMANHO_PUNHO`): punhos montados no osso da mão do esqueleto do jogo, virados para bater; `OSSOS_JOGO` tem as posições.
- **Braços** (`DESCE_BRACO`): se os "ombros" do personagem não estão na altura humana, os braços do esqueleto descem até lá (o script mede pelos olhos).
- **Material e metal** (`PROVISORIAS`, `METAL`, `metal_gasto`): o PS2 não calcula metal nem reflexo; o Cycles **assa** luz, brilho, riscos e sujeira num atlas único de 512×256 (`ATLAS`). Com as texturas do usuário (`*_BaseColor`, `*_Metallic`, `*_Roughness`), elas entram no lugar das cores provisórias.

**Armadilhas:** as peças precisam de transformações aplicadas antes de mexer (o FBX traz escala por peça); peça nova criada com `primitive_*_add` precisa de `transform_apply(location=True)`, senão a escala final a joga para a origem; a prévia (Workbench) usa a cor de tela do material, não a do shader; margem das ilhas de UV de 0,02 (com menos, a cor de uma parte vaza na outra); câmera de render longe precisa de `clip_end` grande.

## 3. Achar os arquivos do corpo no WAD

Cada lutador é um bloco de entradas seguidas no `GAMEDATA.WAD`: `…LES.WAD`, `…ES.WAD` (texturas), `…PS2.bin` (modelo), duas tabelas pequenas e `…nim.rtt` (animações). Já mapeados: Homem de Terno 5977–5984, Kabal 6647–6654, Goro 2º 6487–6496 (`MODDING.md` §8).

Para outro corpo: logar as leituras do CD ao carregar a sala do tutorial com ele e comparar com outro lutador (procedimento na K1 do `PLANO_KLEBER.md`; o log é um diagnóstico temporário no `sceCdRead`, `Kernel/Stubs/CD.cpp`).

```bash
python3 scripts/wad.py list extraido_full ES.WAD       # lista as entradas (filtro opcional)
python3 scripts/wad.py extract extraido_full 5981 modelo.ps2bin
```

## 4. Trocar uma entrada (sem mexer no jogo)

```bash
python3 scripts/wad.py replace extraido_full extraido_mod <ID> <arquivo>
```

**Melhor: a pasta de mod** (`PLANO_LUTADORES_NOVOS.md` L1, sem tocar em arquivo do jogo e sem limite de tamanho):

```bash
python3 scripts/wad.py mod extraido_full mods <ID> <arquivo>     # grava mods/wad/<ID>.bin (EWDF como o original)
MKSM_MODS=$PWD/mods MKSM_SALA=0x61 MKSM_LUTADOR=6 ...             # o runtime serve a entrada nova no lugar da original
```

O runtime reserva setores depois de cada pedaço do WAD e aponta a entrada do índice para lá (`mksm_mods.cpp`). Por enquanto só troca entradas que existem (IDs novos além do índice: falta).

Troca no lugar (antiga): rode o jogo com `extraido_mod/SLUS_210.87`. **Armadilhas:** o dado novo tem de caber no lugar do original (até a próxima entrada) e no buffer de saída do índice; acrescentar no fim de um pedaço do WAD não funciona (cai no arquivo seguinte da ISO); o tamanho comprimido no índice tem de ser o novo, senão o jogo trava no boot (o `wad.py` já grava).

## 5. Texturas

O `…ES.WAD` é um WAD interno com as texturas P2N (8 bits, 256 cores). O atlas do Homem de Terno é 512×256 (mais uma de 128×64).

```bash
python3 scripts/p2n.py png textura.p2n textura.png          # ver
python3 scripts/p2n.py p2n nova.png textura.p2n nova.p2n    # trocar (mesmo tamanho)
```

Prova feita: o xadrez colorido no Homem de Terno, no jogo.

**Pacote de texturas de um personagem novo (use este):**

```bash
python3 scripts/wad.py extract extraido_full <ID_texturas> texturas_orig.wad
python3 scripts/p2n.py pacote texturas_orig.wad atlas.png texturas.wad --brilho=60
python3 scripts/wad.py mod extraido_full mods <ID_texturas> texturas.wad
```

**Armadilha (15/12):** o jogo desenha o lutador em passadas, e a 2ª soma a **própria textura** como mapa de reflexo (UV tirado das normais), pesada pelo **alfa** da textura. O Homem de Terno tem alfa cheio mas é escuro, então quase não aparece; o atlas claro do Kleber virava manchas e listras ("camuflagem"). O `pacote` grava o brilho no alfa (`--brilho=0–255` igual em tudo, ou um PNG cinza no mapeamento do atlas; 60 ficou bom no Kleber). Alfa abaixo de 4 no GS reprova o teste de alfa e o pixel some (o script nunca grava menos). A textura 1 (128×64) fica a original. Detalhe das passadas: `ARQUITETURA.md` §5.

**Como achar um problema de textura no jogo:** (1) textura de gradiente (vermelho = u, verde = v): se o rosto aparece no lugar, os UVs estão certos; (2) xadrez fino comparado com o Blender; (3) se os dois divergem, um log temporário no `GS::buildDrawBatch` (`gs_frontend.cpp`) com TEX0/ALPHA/S/T/Q dos triângulos da textura (filtrar por `tbp`) e redesenhar o quadro em Python a partir do log diz se o erro está no que o jogo manda ou no renderizador.

## 6. Ler o modelo do jogo

```bash
python3 scripts/modelo_ps2.py modelo.ps2bin modelo.obj [textura.png]
```

Esqueleto (ossos com nome, pai e posição) e malha (um bloco por osso, vértices de 64 bytes, faixas de triângulos). Formato completo no começo do script e na K3 do `PLANO_KLEBER.md`. Prova: o Homem de Terno inteiro, com a textura, aberto no Blender. Gravar: `python3 scripts/modelo_ps2.py --ida-e-volta modelo.ps2bin` confere que ler e gravar dá o mesmo arquivo (passou no Homem de Terno).

## 7. Gravar o personagem no formato do jogo

```bash
python3 scripts/kleber_ps2.py <pasta>/saida.glb modelo_base.ps2bin personagem.ps2bin
python3 scripts/modelo_ps2.py personagem.ps2bin conferir.obj atlas.png     # ver no Blender
```

O modelo de base dá o esqueleto (o corpo cujas animações o personagem vai usar). Cada parte do GLB vira blocos presos a um osso (`PARTES` no script); os braços do esqueleto descem `--desce-braco` unidades (o mesmo que o passo 2 mediu). **Tamanho:** 64 bytes por vértice; um personagem de 5.000 triângulos dá ~530 KB, mais que o modelo do Homem de Terno (206 KB). **Não dá para trocar no lugar** (passo 4): nem o modelo original recomprimido pelo zlib cabe no espaço dele (o compressor do jogo era melhor). Entra pela pasta de mod (passo 4).

**Prova (15/12):** o Kleber (22 blocos, 5.000 triângulos) no corpo do Homem de Terno, na sala do tutorial, parado, andando e lutando, com a textura certa (`capturas/kleber_no_jogo.png`, fora do git):

```bash
python3 scripts/kleber_ps2.py kleber/kleber_ps2.glb terno.ps2bin kleber.ps2bin
python3 scripts/wad.py mod extraido_full mods 5981 kleber.ps2bin
python3 scripts/p2n.py pacote 5980.wad kleber/kleber_ps2_atlas.png texturas.wad --brilho=60
python3 scripts/wad.py mod extraido_full mods 5980 texturas.wad
cd PS2Recomp && MKSM_MODS=<pasta>/mods MKSM_SALA=0x61 MKSM_LUTADOR=6 MKSM_SKIP_INTRO=1 ./out/build/ps2xRuntime/ps2EntryRunner ../extraido_full/SLUS_210.87
```

O Homem de Terno é só corpo de teste: o Kleber de verdade vai num número novo (`PLANO_LUTADORES_NOVOS.md` L7). **Armadilhas:** a ordem dos vértices do triângulo é a inversa da do glTF (o script já grava assim; ao contrário aparece o lado de dentro); os campos 18–26 do vértice são as posições relativas ao 2º, 3º e 4º osso (zero com um osso só).

## 8. Personagem com o corpo e os golpes de um lutador do jogo ("cópia do Liu Kang")

**Caminho certo (15/12):** o personagem novo usa **o número do lutador do jogo** (o Kleber usa o 0, do Liu Kang); só o modelo e as texturas são trocados, e só enquanto ele está escolhido. Para o jogo é o Liu Kang: golpes, especiais, golpes no ar, agarrão, fatality, regras do runtime, tudo igual. Escolhendo o Liu Kang, as entradas voltam e ele é o original.

**Por que não outra vaga com o pacote dele (tentado em 15/12, não serve):** o jogo registra as animações de um pacote na **faixa de números da vaga** (`0x4E8388 + n×4` = começo da faixa do lutador n; a do Homem de Terno é só `0x271`), mas a lista de golpes do pacote aponta para a faixa do dono (`0x141`… do Liu Kang). Numa vaga emprestada os golpes caem nas animações do Liu Kang da reserva e não tocam; registrar na faixa do corpo deixa a vaga sem a animação de começo, e o lutador trava ("voando"). A tabela de golpes (`0x5CCF88`) e a de animações por ação (`0x62EEA8`) são montadas na carga, a partir do pacote e do número.

Passos (Kleber sobre o Liu Kang; para outro corpo, troque os IDs pelos da linha dele em `0x4D6988`):

```bash
python3 scripts/wad.py extract extraido_full 5917 liu.ps2bin                  # modelo do corpo (linha +0xC)
python3 scripts/wad.py extract extraido_full 5916 liu_es.wad                  # texturas do corpo (linha +0x10)
python3 scripts/kleber_ps2.py saida.glb liu.ps2bin kleber_liu.ps2bin --max-vertices=250 --manter=dragon
python3 scripts/p2n.py pacote 5980.wad atlas.png terno_tex.wad --brilho=60     # atlas 512×256 com o brilho no alfa (tirar o P2N 0 daí)
python3 scripts/p2n.py troca liu_es.wad 0 atlas.p2n kleber_liu_es.wad --encolher-outras
python3 scripts/wad.py mod extraido_full /tmp/x 5917 kleber_liu.ps2bin         # embrulha em EWDF
python3 scripts/wad.py mod extraido_full /tmp/x 5916 kleber_liu_es.wad
```

- **Modelo:** o conversor reconhece o modelo de vários objetos, abaixa os braços em todas as cópias do esqueleto (dedos juntos), some com as tiras de pano e grava os blocos no lugar dos do corpo. `--manter=dragon` deixa o dragão da fatality do Liu Kang (com o número 0 o jogo só o mostra na hora). Se avisar "não cabe", refaça no Blender com menos triângulos (`--triangulos=2800` no Liu Kang).
- **Texturas:** o campo 6 do vértice é o **material** (registros no começo do modelo: `+0xC` número, `+0x10` textura; no Liu Kang o material 1, "pants", usa a textura 0). O conversor usa o material 1 (`--textura=` muda). `--encolher-outras` deixa as outras texturas em 8×8: **a vaga do Liu Kang tem um teto de texturas** (o pacote de 265 KB travava a carga; 144 KB contra os 150 KB do original carrega).
- **Registro** (passo 10): `vaga=0` e `arquivos=6`: os arquivos dele ficam nas entradas da vaga 6 (as do Liu Kang nunca mudam), e só na carga do jogador dele a linha da vaga 0 aponta para elas. Assim o **Liu Kang e o Kleber jogam juntos** no co-op (o Liu Kang como jogador 2 vem com a roupa alternativa, como sempre que o mesmo lutador aparece duas vezes). Com os dois juntos, o HUD mostra o nome do Liu Kang nos dois (o texto é um por número). Os arquivos são embrulhados com os IDs do corpo (`wad.py mod … 5917`/`5916`); a entrada onde são servidos não importa.

**Memória do jogador (16/12, Lagando):** o que trava não é o tamanho do arquivo (o modelo descomprimido é sempre do tamanho do original), é a **área de memória do jogador** (`0x21`/`0x22`, 2,64 MB), onde cabem o modelo, as texturas, o que o jogo monta do modelo na carga e o pacote de animações. Com os lutadores novos ela ficava quase cheia; o Lagando (3.300 triângulos) passava e travava **às vezes** na tela de LOADING (imagem parada, som seguindo, pc `0xE2E2E2E2` no log). O runtime agora carrega os lutadores novos numa área de 4 MB própria (ARQUITETURA, "Área de memória do jogador"), então personagem travando na carga **só às vezes** não é mais o caso esperado. Se voltar: procurar `pc=0xe2e2e2e2` no log e medir quanto da área sobra. **Teste sempre também com a abertura** (`MKSM_SKIP_INTRO=0`): depois do vídeo o jogador 1 carrega noutra área (`0x14`), e foi assim que o Lagando voltou a travar em 16/12 à noite (corrigido: o gancho move a área que vem na carga). Os limites antigos (95% do espaço dos blocos, teto de texturas) vinham disso e podem ser revistos. **Revistos (16/12):** no corpo do Liu Kang, 5.000 triângulos (427 KB de blocos, arquivo crescido) e o atlas 512×512 (275 KB de texturas) carregam juntos; os dois travavam antes. A escolha pelo L2 na tela de dificuldade também passa pela área nova (ela é trocada sempre que a área do jogador ainda está no lugar original). **Tronco na coluna** (`--tronco-coluna`, ou `"tronco_coluna": true` no `"instalar"`): o tronco da pele segue os 3 ossos da coluna do Liu (pelve, abdômen, peito) em vez de só a pelve. Para corpo magro: na guarda do Liu o peito torce em relação ao quadril, e com o tronco todo na pelve a camisa ficava dura como uma caixa e puxava a pele dos ombros (Lagando). Barriga redonda (Po) continua só na pelve. Ainda distorcem no Lagando: braço esticado x1,16 até a mão do Liu (testar `--braco-do-modelo`) e o short entre as pernas na guarda aberta.

**Armadilhas do modelo de vários objetos (15/12):**
- o jogo acha o 1º bloco de cada objeto logo depois da cópia do esqueleto (o `+0x14` do descritor não vale);
- o último bloco do corpo aponta para uma lista de caixas de colisão que **não pode mudar de lugar** (256 bytes adiante, a carga trava);
- no 1º vértice de cada bloco, o campo 30 = triângulos × 3;
- faixas começam com `0x8000` ou `0xC000` (o índice é `& 0x3FFF`).

**Como conferir os golpes:** mesma sequência de botões com o lutador do jogo e com o novo, na sala `0x62` (três Onis longe; na `0x61` ninguém acerta antes de defender), prints lado a lado (`MKSM_AUTO_HOLD`: `q` quadrado, `t` triângulo, `o` bola, `x` X, `2` R1, `4` R2, `1` L1, `s` é o **Start**). Fatality: save state na `0x62` e `scripts/teste_fatality.sh` com as setas da 1ª do Liu Kang, `dlurq` (↓←↑→ + quadrado; setas e botão no gerente de golpes finais, `MODDING.md`).

## 9. Golpes que acertam

Se as animações não tiverem os eventos de acerto (as cortadas não têm), o runtime injeta: `golpesShiva` em `mksm_rpg.cpp` é a receita (`ARQUITETURA.md`, "Acerto vem de eventos da animação"). Animação de um lutador completo já traz os eventos.

**Golpe no L3 (16/12, Lagando):** `"golpe_l3": "81_R1O"` no `"instalar"` (ou `--golpe-l3 81_R1O` no `lutador_novo.py`) grava `golpe_l3=` no registro do lutador: o L3 solta o golpe de outro lutador, no formato do `GOLPE_*` (doador_botão; ex.: o R1 + bola do Kintaro). Na sala, o doador é carregado escondido (jogador 4) e o L3 põe o nó dele na fila do jogador (`ARQUITETURA.md`, "Golpe no L3"). Só no L3 (o R3 é a câmera do jogo). No RPG, o L3 vazio é o golpe, e a aba RPG põe no L3 o "Golpe especial" ou uma habilidade. Golpe de lutador de fora do Versus (Kintaro) pode não acertar (`PLANO_AJUSTES.md` A4); o de um lutador do Versus acerta.

**Golpes no L2 + quadrado, triângulo e bola (16/12, Lagando):** `"golpe_l2q"`, `"golpe_l2t"`, `"golpe_l2o"` no `"instalar"` (ou `--golpe-l2q` etc.), mesmo formato, e `R1R2` vale como botão (o especial de R1 + R2). O doador tem de ser o mesmo do L3: só um doador por sala (com dois, a carga trava). Lagando: `81_R1Q`, `81_R1T`, `81_R1R2` (Kintaro). No jogo só existe o L2 + X (a esquiva); com o L2 segurado, o botão casaria o golpe comum, e o `hookMatch` põe o nó do doador na fila no lugar dele. Testado por roteiro na sala `0x62` (`MKSM_LUTADOR=100`, `3@t-t+3,q@...`): os três entram na fila (animações `0x7C3`, `0x7BE`, `0x7B6`). **Doadores:** cada botão pode ter o seu (16/12). O **Kung Lao (1)** é de graça: já está carregado (jogador 2 escondido no single) ou entra como reserva (jogador 3). Dos outros lutadores cabe **um por sala** (vaga de doador escondido, jogador 4), e só quando não há outro escondido: use um só lutador além do Kung Lao entre o L3 e os L2. No co-op, um doador que é o parceiro vem dele, sem carga; com outro parceiro, o Kung Lao entra na reserva e o golpe do outro doador fica sem efeito nessa partida (aviso `[rpg] golpe do lutador novo com o lutador N ignorado` no log), porque o Kintaro escondido junto com o Kung Lao escondido parava a carga (co-op com o Johnny Cage, 16/12). Lagando hoje: L2 = `1_R1Q`, `1_R1T`, `1_R1O` (Kung Lao; o giro não para sozinho, como no jogo) e L3 = `81_R1O` (R1 + bola do Kintaro: sobe e cai com o pisão; a continuação de um golpe emprestado vem da sublista do nó, que o runtime ativa, `ARQUITETURA.md` "Golpe no L3"). Depois de jogar o chapéu (L2 + quadrado), um L3 logo em seguida passa ~3 s pela guarda do Kung Lao antes do golpe (o estado de esperar o chapéu, emprestado junto).

**Teste de todo lutador novo (16/12):** `RAIZ=<raiz> scripts/teste_lutador_novo.sh <número>` roda sozinho, um de cada vez (~6 min, janela do jogo aberta), os três caminhos que já esconderam defeitos: (1) jogo novo **com o vídeo de abertura** (depois dele o jogador 1 carrega noutra área; o Lagando travava no LOADING só assim), (2) parado e L2 + quadrado (pega lutador que pula sozinho com a guarda de outro), (3) **Ko-op com o Kintaro** de parceiro, que carrega o Kung Lao escondido (pega golpe do corpo trocado pelo de outro). Mostra se carregou, a altura (no chão ou pulando) e as animações do jogador 1 com o dono de cada uma (número do lutador; 0 = Liu Kang, 1 = Kung Lao). Os testes por roteiro com `MKSM_SKIP_INTRO=1` sozinhos **não bastam**: foi assim que o travamento depois da abertura passou batido.

## 10. Número novo, nome e lista (lutador novo de verdade)

O personagem entra com um número próprio (92 em diante) sem trocar ninguém do jogo: por dentro ele usa uma **vaga** (o número de um lutador do jogo; o corpo, as animações e os golpes vêm dela), e as entradas de modelo e texturas da vaga só apontam para os arquivos dele enquanto ele está escolhido (`PLANO_LUTADORES_NOVOS.md` L2). Para ter os golpes de um lutador, a vaga é o próprio número dele (passo 8); para só a aparência num corpo sem golpes, uma vaga que a história não usa.

```bash
python3 scripts/wad.py mod extraido_full /tmp/x <ID_modelo_da_vaga> personagem.ps2bin     # embrulha em EWDF
python3 scripts/wad.py mod extraido_full /tmp/x <ID_texturas_da_vaga> texturas.wad
mkdir -p mods/lutadores/kleber && cp /tmp/x/wad/<ID_modelo>.bin mods/lutadores/kleber/modelo.bin && cp /tmp/x/wad/<ID_texturas>.bin mods/lutadores/kleber/texturas.bin
cat > mods/lutadores/kleber.txt <<'EOF'
numero=92
nome=KLEBER
vaga=0                  # número do lutador do jogo que ele usa por dentro (passo 8: o corpo e os golpes vêm dele)
arquivos=6              # entradas onde os arquivos dele ficam (outra vaga, para jogar junto com o Liu Kang)
modelo=kleber/modelo.bin
texturas=kleber/texturas.bin
regiao=furia            # opcional: onde ele começa a árvore do RPG (sangue, pedra, espirito ou furia); sem ela, a da vaga
EOF
scripts/jogar.sh                             # usa mods/ na raiz do projeto (MKSM_MODS muda); na tela de dificuldade, L2/R2 escolhe o lutador (os novos vêm depois dos do jogo)
```

**Pastas portáteis:** `scripts/empacotar_linux.sh` e `scripts/build_windows.sh` copiam o `mods/` da raiz para `portatil/MKSM-linux/mods` e `portatil/MKSM-windows/mods`, e o `jogar.sh`/`Jogar.bat` delas usam essa pasta (`MKSM_MODS`). Personagem novo: ponha os arquivos em `mods/` na raiz e rode os dois scripts.

Os IDs da vaga estão na tabela de pacotes (`0x4D6988 + vaga × 0x30`: `+0xC` modelo, `+0x10` texturas; vaga 6 = 5981 e 5980). O nome aparece no HUD (o texto da vaga é trocado só enquanto ela está emprestada). O save do jogo guarda só a vaga; o número dele vai em `lutadores_mc<n>_slot<k>.ini`, ao lado do `mksm.ini` (copie junto com o save). Provado com o Kleber: 92 mostra o Kleber, 6 continua o Homem de Terno.

## Futuro: mais personagens e fases (pergunta do usuário, 14/12)

- **Camada de mod no runtime (em vez de mexer no WAD):** quando o jogo pedir uma entrada do WAD que exista em `mods/` (por ID), o runtime entrega o arquivo de lá, de qualquer tamanho, e aceita entradas novas além das 7.139 (acrescentadas ao índice na RAM depois que o jogo o lê). Tira o limite do passo 4 ("tem de caber no lugar") sem refazer os 2,8 GB do WAD nem tocar na ISO do usuário; liga e desliga pela pasta. Onde: o `sceCdRead` do runtime (`Kernel/Stubs/CD.cpp`) e a leitura do índice do WAD.
- **Mais personagens:** primeiro, nos números de lutador que existem e ninguém usa (uns 26 cortados, "NULL", e o Homem de Terno): as tabelas por lutador já têm a vaga. Números novos, além dos do jogo, pedem aumentar e mudar de lugar as tabelas (`0x62EEA8 + n×0x370` animações, `0x5CCF88 + n×0x6C` listas de golpes, `0x4D6908 + n×32` descrições, nomes em `0x67C + n`) e todo código que as indexa: possível pelo runtime, mas grande.
- **Lutador novo sem reaproveitar vaga (pergunta do usuário, 14/12):** possível pelo runtime. Tarefas: (1) a camada de mod acima, para as entradas novas do pacote; (2) copiar para RAM livre as tabelas por número de lutador e redirecionar o código que as lê: a de pacotes no executável (`0x4D6908`, 32 bytes por lutador, termina por volta do 86, onde começa outra tabela: não dá para só acrescentar), as de animações (`0x62EEA8`) e golpes (`0x5CCF88`), nomes (`0x67C + n`); (3) carregador, painel de escolha, HUD e região da árvore; (4) teste com o Kleber como 92 e a história idêntica. O risco é um ponto do código que lê a tabela e ficou sem redirecionar. **Decidido (usuário, 14/12):** é o caminho principal (200+ lutadores), com plano próprio em `PLANO_LUTADORES_NOVOS.md`; o Homem de Terno fica só como corpo de testes da conversão.
- **Fases:** cenário, colisão, câmeras, roteiro, inimigos e gatilhos têm formatos próprios ainda não decifrados. Ordem: trocar o visual de salas existentes (texturas e modelos), depois inimigos e roteiro, e só então uma sala nova.
