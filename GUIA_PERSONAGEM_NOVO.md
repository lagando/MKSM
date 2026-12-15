# Guia: pôr um personagem 3D novo no jogo

Receita geral, montada com o Kleber (`PLANO_KLEBER.md` é o histórico dele). Cada passo diz o comando, o que conferir e as armadilhas já encontradas. **Estado em 14/12:** os passos 1 a 6 funcionam; o 7 (gravar o modelo no formato do jogo) e o 8 (animações de outro lutador) estão em andamento. Atualize este guia quando um passo novo funcionar.

## Regras

- **Nada do jogo vai para o git** (`CLAUDE.md`, "Legal"): extratores, conversores e o modelo do usuário entram; arquivos tirados do WAD, não.
- **Vaga segura (pergunta do usuário, 14/12):** trocar os arquivos de um número de lutador troca tudo que usa esse número. Use só vagas que a história nunca carrega. Pelo teste de 17/11 (`PLANO_PERSONAGENS.md`), o Homem de Terno (6), a Shiva (23) e os cortados ("NULL") só aparecem pelo nosso painel; **falta confirmar na história inteira**: um registro opcional de cada lutador carregado por sala (no carregador do jogador, `hookLoadChar`, e no dos inimigos, a fila do `modelstream`), rodado fase por fase a partir dos saves do cartão, dá a lista dos números que a história usa. Vaga fora dessa lista = segura.
- **Não mexer em lutador que já funciona:** o personagem novo ocupa o lugar de um corpo que ninguém usa (o Homem de Terno, lutador 6). O Liu Kang e os outros não podem mudar.
- **A pasta do jogo nunca é alterada:** as trocas vão para `extraido_mod/` (links para o jogo + cópias só do que muda).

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

## 8. Corpo e golpes de outro lutador (o Kleber com os do Liu Kang)

Animação só toca num corpo com o mesmo esqueleto. Para usar as animações e os golpes de um lutador do jogo sem mexer nele:

1. **Registro com `corpo=<n>`** (passo 10): enquanto a vaga estiver emprestada, ela recebe as linhas do lutador n nas duas tabelas de pacote (arquivos, animações, efeitos); modelo e texturas continuam nas entradas da própria vaga, onde vão os arquivos do personagem. O lutador n não muda.
2. **Modelo sobre o do lutador n** (o mesmo conversor; ele reconhece um modelo de vários objetos):

```bash
python3 scripts/wad.py extract extraido_full 5917 liu.ps2bin            # modelo do Liu Kang
python3 scripts/kleber_ps2.py saida.glb liu.ps2bin kleber_liu.ps2bin --max-vertices=250
```

   O conversor abaixa os braços em todas as cópias do esqueleto (com os dedos), some com os outros objetos (tiras de pano, dragão: vértices no osso) e grava os blocos no lugar dos do corpo. Se avisar "não cabe", refaça no Blender com menos triângulos (`--triangulos=2800` no Liu Kang).
3. **Texturas:** o campo 6 do vértice é o **material** (registros no começo do modelo: `+0xC` número, `+0x10` textura; no Liu Kang o material 1, "pants", usa a textura 0). O conversor usa o material 1 (`--textura=` muda); o atlas vai na textura dele:

```bash
python3 scripts/p2n.py pacote 5980.wad atlas.png terno_tex.wad --brilho=60      # gera o P2N 512×256 com o brilho no alfa
python3 scripts/wad.py extract extraido_full 5916 liu_es.wad
python3 scripts/p2n.py troca liu_es.wad 0 atlas.p2n kleber_liu_es.wad            # (atlas.p2n tirado do terno_tex.wad)
```

**Armadilhas (15/12):**
- O jogo acha o 1º bloco de cada objeto logo depois da cópia do esqueleto (o `+0x14` do descritor não vale).
- O último bloco do corpo aponta para uma lista de caixas de colisão que não pode mudar de lugar, nem 256 bytes.
- No 1º vértice de cada bloco, o campo 30 = triângulos × 3 (o conversor grava).
- Nos índices das faixas, `0xC000` também começa faixa: o índice é `& 0x3FFF`.

Para testar sem o jogo inteiro, `MKSM_LUTADOR=<número>` com o registro e a captura do HUD (a barra verde só aparece se carregou).

## 9. Golpes que acertam

Se as animações não tiverem os eventos de acerto (as cortadas não têm), o runtime injeta: `golpesShiva` em `mksm_rpg.cpp` é a receita (`ARQUITETURA.md`, "Acerto vem de eventos da animação"). Animação de um lutador completo já traz os eventos.

## 10. Número novo, nome e lista (lutador novo de verdade)

O personagem entra com um número próprio (92 em diante) sem trocar ninguém do jogo: ele pega emprestada uma **vaga** (um lutador que a história não usa; o corpo, as animações e os golpes vêm dela) e só enquanto estiver escolhido (`PLANO_LUTADORES_NOVOS.md` L2).

```bash
python3 scripts/wad.py mod extraido_full /tmp/x <ID_modelo_da_vaga> personagem.ps2bin     # embrulha em EWDF
python3 scripts/wad.py mod extraido_full /tmp/x <ID_texturas_da_vaga> texturas.wad
mkdir -p mods/lutadores/kleber && cp /tmp/x/wad/<ID_modelo>.bin mods/lutadores/kleber/modelo.bin && cp /tmp/x/wad/<ID_texturas>.bin mods/lutadores/kleber/texturas.bin
cat > mods/lutadores/kleber.txt <<'EOF'
numero=92
nome=KLEBER
vaga=6
corpo=0                 # opcional: pacote (esqueleto, animações, golpes) do Liu Kang (passo 8)
modelo=kleber/modelo.bin
texturas=kleber/texturas.bin
EOF
scripts/jogar.sh                             # usa mods/ na raiz do projeto (MKSM_MODS muda); na tela de dificuldade, L2/R2 escolhe o lutador (os novos vêm depois dos do jogo)
```

Os IDs da vaga estão na tabela de pacotes (`0x4D6988 + vaga × 0x30`: `+0xC` modelo, `+0x10` texturas; vaga 6 = 5981 e 5980). O nome aparece no HUD (o texto da vaga é trocado só enquanto ela está emprestada). Provado com o Kleber: 92 mostra o Kleber, 6 continua o Homem de Terno.

## Futuro: mais personagens e fases (pergunta do usuário, 14/12)

- **Camada de mod no runtime (em vez de mexer no WAD):** quando o jogo pedir uma entrada do WAD que exista em `mods/` (por ID), o runtime entrega o arquivo de lá, de qualquer tamanho, e aceita entradas novas além das 7.139 (acrescentadas ao índice na RAM depois que o jogo o lê). Tira o limite do passo 4 ("tem de caber no lugar") sem refazer os 2,8 GB do WAD nem tocar na ISO do usuário; liga e desliga pela pasta. Onde: o `sceCdRead` do runtime (`Kernel/Stubs/CD.cpp`) e a leitura do índice do WAD.
- **Mais personagens:** primeiro, nos números de lutador que existem e ninguém usa (uns 26 cortados, "NULL", e o Homem de Terno): as tabelas por lutador já têm a vaga. Números novos, além dos do jogo, pedem aumentar e mudar de lugar as tabelas (`0x62EEA8 + n×0x370` animações, `0x5CCF88 + n×0x6C` listas de golpes, `0x4D6908 + n×32` descrições, nomes em `0x67C + n`) e todo código que as indexa: possível pelo runtime, mas grande.
- **Lutador novo sem reaproveitar vaga (pergunta do usuário, 14/12):** possível pelo runtime. Tarefas: (1) a camada de mod acima, para as entradas novas do pacote; (2) copiar para RAM livre as tabelas por número de lutador e redirecionar o código que as lê: a de pacotes no executável (`0x4D6908`, 32 bytes por lutador, termina por volta do 86, onde começa outra tabela: não dá para só acrescentar), as de animações (`0x62EEA8`) e golpes (`0x5CCF88`), nomes (`0x67C + n`); (3) carregador, painel de escolha, HUD e região da árvore; (4) teste com o Kleber como 92 e a história idêntica. O risco é um ponto do código que lê a tabela e ficou sem redirecionar. **Decidido (usuário, 14/12):** é o caminho principal (200+ lutadores), com plano próprio em `PLANO_LUTADORES_NOVOS.md`; o Homem de Terno fica só como corpo de testes da conversão.
- **Fases:** cenário, colisão, câmeras, roteiro, inimigos e gatilhos têm formatos próprios ainda não decifrados. Ordem: trocar o visual de salas existentes (texturas e modelos), depois inimigos e roteiro, e só então uma sala nova.
