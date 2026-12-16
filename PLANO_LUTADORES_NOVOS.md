# Plano: lutadores novos além dos números do jogo

Pedido do usuário (14/12): "no futuro vou adicionar mais de 200 lutadores, ficar colocando por cima não resolve". Lutador novo ganha **um número novo** (92, 93, …), sem trocar nenhum que o jogo usa; a história fica idêntica. O primeiro é o Kleber (`PLANO_KLEBER.md`); a receita de converter cada personagem fica no `GUIA_PERSONAGEM_NOVO.md`.

Formato dos outros planos: tarefas na ordem, cada uma com o que fazer, como verificar e quando está pronta. Nada do jogo vai para o git; os pacotes dos lutadores novos são montados na máquina de cada um a partir do ISO (como o resto) ou vêm dos arquivos dos autores (modelos, texturas).

## 1. O que o jogo tem por número de lutador (o que precisa crescer)

| Tabela | Onde | Tamanho por lutador | Situação |
|---|---|---|---|
| Arquivos do pacote (IDs do WAD) | executável, `0x4D6988` | `0x30` (+ variante × `0x24`, `func_1CE6E8`) | o `0x4D6908` + 32 do `MODDING.md` era leitura com o passo errado; tamanho a medir |
| Animações por ação | RAM, `0x62EEA8` | `0x370` | montada na carga da fase; tamanho do bloco a medir |
| Listas de golpes | RAM, `0x5CCF88` | `0x6C` | o runtime já supõe até 256 (`donorList`); tamanho real a medir |
| Faixa de animações (registro) | RAM, `0x6B3008` + anim×4 | — | números de animação globais (0xBC2 hoje): os novos lutadores precisam de números novos também |
| Nome no HUD | textos do jogo, `0x67C + n` | 1 texto | o texto `0x67C + 92` em diante já é outro texto: os nomes novos precisam de IDs livres |
| Espera (parada) | RAM, `0x4E8388 + jogador×4` | por jogador | não depende do número |
| Objeto de luta | `+0x1E0E` (16 bits) | — | cabe; mas pode haver campos de 8 bits pelo caminho (limite 255) |

**Medido na L0 (14/12, código gerado):** o número do lutador no objeto (`+0x1E0E`) é sempre lido e gravado em 16 bits (402 leituras `lh/lhu`, 12 escritas `sh`, nenhum acesso de um byte só): o campo aguenta mais de 255. Funções que leem as tabelas (endereço montado por `lui`+`addiu`/carga): animações por ação (`0x62EEA8`) 53, espera (`0x4E8388`) 11, listas de golpes (`0x5CCF88`) 9. Realocar as tabelas exigiria redirecionar ~75 pontos.

## 1b. Desenho escolhido: vagas virtuais (14/12)

O jogo carrega poucos lutadores por sala (jogadores, escondidos e inimigos: menos de ~8). Então lutadores ilimitados não precisam de tabelas maiores:
- **Por fora:** cada lutador novo tem o seu número (92, 93, … 300+), os seus arquivos (pasta de mod) e o seu registro (`lutadores/<nome>.txt`). O save e a tela guardam esse número.
- **Por dentro:** quando um lutador novo entra numa sala, o runtime pega emprestada uma **vaga física** que a história nunca carrega (as ~26 cortadas, "NULL", conferidas pela história inteira) e aponta a linha dela na tabela de pacotes (`0x4D6988`) para as entradas de mod do lutador novo; o nome no HUD e a região da árvore vêm do registro. Ao sair da sala (ou trocar de lutador), a linha volta ao original.
- **Por quê:** nenhuma das ~75 leituras das tabelas muda (risco quase zero de esquecer uma), o limite de 8 bits não aparece (o jogo só vê números abaixo de 92), cada lutador tem os próprios arquivos e nada do jogo é trocado de vez. 26 vagas para no máximo ~8 por sala sobram.
- **O que pede:** a camada de mod do WAD (L1), a lista das vagas que a história nunca usa (L0b), e o empréstimo/devolução da vaga na troca de sala (L2).

## 2. Peças do runtime

- **Camada de mod do WAD:** entradas novas (IDs acima de 7.168 = 30 + 7.138) servidas de arquivos do PC; o índice do WAD é estendido na RAM depois que o jogo o lê. Também tira o limite de "caber no lugar" das trocas.
- **Vagas virtuais** (§1b): empréstimo de vaga física e troca da linha da tabela de pacotes. (Alternativa descartada: realocar as tabelas, ~75 pontos de código.)
- **Registro de lutadores novos:** um arquivo de texto por lutador (nome, número, IDs do pacote, de quem usa esqueleto e golpes, região da árvore), lido pelo runtime; o painel de escolha (`kFighters`) passa a incluir os lutadores registrados.

## 3. Tarefas

- [ ] **L0b Vagas que a história nunca usa:** registro opcional de cada lutador carregado por sala (jogador e inimigos), rodado fase por fase a partir dos saves do cartão; as vagas fora da lista são as físicas da §1b.
- [x] **L0 Limites** (14/12, ver "Medido na L0" acima; falta medir o tamanho das tabelas na RAM, que com as vagas virtuais deixa de importar): achar onde o jogo guarda o número do lutador em 8 bits (limite 255) e o tamanho real de cada tabela do §1. Método: seguir quem lê `+0x1E0E` e quem indexa cada tabela no código gerado (`lb`/`lbu`/`sb` com o número); medir as tabelas na RAM (onde começa o que vem depois).
  - *Pronta quando:* a lista de tabelas e campos a mudar está aqui, com o limite de cada um.
- [ ] **L1 Camada de mod do WAD** (`Kernel/Stubs/CD.cpp` e a leitura do índice): entradas por ID em `mods/wad/<ID>.bin`; entradas novas além do índice original.
  - **Troca feita (15/12):** `mksm_mods.cpp` (pasta em `MKSM_MODS`, padrão `mods`). Na abertura, planeja um lugar para cada mod depois de um pedaço do WAD (o pedaço da entrada original, senão o de maior sobra), reserva setores ali no disco virtual (`registerCdFile` em `Support.h`, que também informa o tamanho aumentado: o jogo confere o deslocamento contra o tamanho do arquivo), serve esses setores (`readCdSectors`) e, quando o jogo lê o índice do WAD (`sceCdRead` no setor base), reescreve as entradas com mod: EWDF vira entrada comprimida (bits 63, 41–62 saída, 22–40 tamanho + 8, 0–21 setor), o resto entrada simples. **Provas:** a fonte do menu (31) vermelha só pela pasta; o Kleber (modelo 5981 com 529 KB, 2,5× o original, e texturas 5980) no jogo. **Falta:** IDs novos além do índice (o buffer do índice tem tamanho fixo; ver o `0x4D6988` na L2).
  - *Verificar:* a fonte do menu trocada pela pasta de mod (como na K0, mas sem `extraido_mod/`), e uma entrada nova lida pelo jogo.
  - *Pronta quando:* trocar e acrescentar entradas não precisa mais mexer em arquivo do jogo.
- [x] **L2 Vagas virtuais** (15/12, primeira versão): ao entrar numa sala com lutador novo, a linha de uma vaga física livre em `0x4D6988` passa a apontar para as entradas de mod dele; na saída, volta. O número lógico fica no runtime (e no save, pelo perfil do RPG, como o nível).
  - **Feito assim:** a linha da tabela de pacotes não muda; o que muda são as **entradas do índice do WAD na RAM** que ela cita. Cada linha (`0x30` bytes, 91 linhas, 0–90) tem `+0xC` = ID do modelo e `+0x10` = ID do `…ES.WAD` (texturas), `+0x1C` = o `…LES.WAD` (as variantes dos lutadores com roupa extra em `+0x14..`). Os arquivos de cada lutador novo são planejados na abertura como os outros mods (setores depois de um pedaço do WAD), mas ficam fora do índice; o `hookRoom` (`mksm_rpg.cpp`), quando o escolhido é um número registrado, chama `mksm_mods::aplica`, que guarda as entradas originais do modelo e das texturas da vaga e as aponta para os arquivos do lutador novo, e grava a vaga física no save (`+0xCC`/`+0xD0`). Escolher outro devolve as originais; se o jogo reler o índice, as trocas são refeitas (`corrige`). Animações, golpes e o resto do pacote são os da vaga.
  - **Provado (15/12):** com a mesma pasta de mod, `MKSM_LUTADOR=92` dá o Kleber (HUD "KLEBER") e `MKSM_LUTADOR=6` dá o Homem de Terno original; o Liu Kang (0) igual.
  - **Falta:** a lista das vagas que a história nunca usa (L0b; hoje a vaga vem do registro); trocar os outros arquivos do pacote (animações, `…LES.WAD`) quando o lutador novo trouxer os dele; dois lutadores novos na mesma vaga no Ko-op (cada um precisa de uma vaga diferente).
  - *Verificar:* os lutadores de hoje carregam igual (sala do tutorial e uma fase de cada grupo do README); um lutador novo de teste (o pacote do Homem de Terno copiado como mod) aparece no lugar de uma vaga física sem que ela mude fora da sala.
- [x] **L3 Animações e golpes** (15/12): seguem o pacote, não o número. Com `corpo=0` (as linhas do Liu Kang nas tabelas `0x4D6988` e `0x4D5E2C` copiadas para a vaga 6), o lutador da vaga 6 fica na guarda do Liu Kang e luta com as animações dele. Segunda tabela do pacote: `0x4D5E2C + lutador × 0x20` = [`.rtt` animações, `.DAT`, `.DT2`, `.bin`, `_sf.dat`, extra, sinal, −1]. Tarefa original: com as vagas virtuais, a vaga física herda a faixa de animações do pacote carregado (a tabela de `0x62EEA8` é montada na carga da fase a partir do pacote); conferir que a montagem segue o pacote e não o número.
  - *Verificar:* lutador novo com o pacote do Homem de Terno, parado, andando e apanhando.
- [x] **L4 Lutador com esqueleto e golpes de outro** (15/12): o caminho 2 do Kleber (esqueleto e animações do Liu Kang, carregados à parte; o Liu Kang não muda).
  - **Feito:** registro com `corpo=0`; o modelo do Kleber gravado sobre o do Liu Kang (`kleber_ps2.py` com base de vários objetos) e o atlas na textura 0 do `…ES.WAD` dele (`p2n.py troca`); tudo nas entradas da vaga 6. O Liu Kang (0) continua igual na mesma pasta de mod. Prova: `capturas/kleber_liu_no_jogo.png` (fora do git).
  - **Mudou (15/12, sugestão do usuário: "uma cópia do Liu Kang"):** com a vaga 6 e o pacote do Liu Kang os golpes **não** funcionavam (a lista de golpes aponta para a faixa de animações do dono do pacote, e o pacote é registrado na faixa da vaga; `ARQUITETURA.md` §5). Agora o Kleber usa **a vaga 0** (o número do Liu Kang) e só o modelo e as texturas trocam enquanto ele está escolhido: golpes, especiais, ar, agarrão e regras do runtime são os do Liu Kang (prints lado a lado iguais na sala `0x62`). No co-op com o Liu Kang (pedido do usuário, 15/12): os dois no número 0, cada um com os seus arquivos (`arquivos=6`: só na carga do jogador do Kleber a linha da vaga 0 aponta para as entradas da vaga 6, onde estão os dele). Testado: os dois carregam e lutam juntos. Texturas: teto por lutador (as outras encolhidas, `p2n.py troca --encolher-outras`).
  - **Limites achados:** o modelo do Liu Kang tem quatro objetos (tiras de pano, tiras, dragão, corpo) e depois do corpo uma lista de caixas de colisão que **não pode mudar de lugar** (256 bytes adiante, a carga trava): o personagem cabe no espaço dos blocos do corpo (~2.900 triângulos no Liu Kang; o Kleber foi com 2.800). Tirar esse limite = descobrir como o jogo acha a lista (L9).
  - **Fatality (15/12):** com a vaga 0 o gerente de golpes finais é o do Liu Kang; `teste_fatality.sh` com `dlurq` num save na sala `0x62`: barra zerada e +550 de EXP em 2 de 2 rodadas sem prints (com prints o jogo fica lento e as setas caem fora da janela). O dragão fica no modelo (`--manter=dragon`); o jogo só o mostra na fatality. Conferida na tela pelo usuário (15/12): "funcionou certinho".
  - **RPG e save (15/12):** a árvore é a do Liu Kang (o Kleber é ele por dentro). O save do jogo guarda só a vaga (0); o número do lutador novo vai em `lutadores_mc<n>_slot<k>.ini`, ao lado do perfil do RPG (gravado quando o jogo grava o slot; apagado se ninguém novo está jogando). Ao carregar o save, ele volta na sala seguinte (`g_logico` no `hookRoom`); um save sem o arquivo desfaz um empréstimo que tenha sobrado. **Falta:** teste de ponta a ponta (gravar num ponto de save e carregar).
  - *Verificar:* o lutador novo usa os golpes do Liu Kang, que continua igual sozinho, no Ko-op e na mesma partida.
- [ ] **L5 Nome, painel e árvore:** nomes em IDs de texto livres (ou pelo runtime), painel de escolha com os registrados, região da árvore do RPG.
  - **Feito (15/12):** nome no HUD (texto `0x67C + vaga` trocado por `mksm_idioma::sobrepoe` enquanto a vaga está emprestada) e painel da tela de dificuldade (L2/R2: os registrados vêm depois dos do jogo, com o aviso "lutador novo"). **Falta:** a região da árvore do RPG (hoje é a da vaga) e conferir o painel com controle.
- [x] **L6 Registro por arquivo** (15/12): `mods/lutadores/<nome>.txt` lido na abertura (`mksm_mods::planeja`); acrescentar um lutador não exige recompilar. Formato (`GUIA_PERSONAGEM_NOVO.md` §10): `numero=` (92 em diante), `nome=`, `vaga=` (0–90), `modelo=` e `texturas=` (EWDF do `wad.py mod`, caminho relativo ao `.txt`).
- [x] **L7 Kleber como 92** (15/12): no corpo e nas animações do Homem de Terno (vaga 6). Com o esqueleto e os golpes do Liu Kang, depois da L4.
  - *Pronta quando:* o Kleber joga a história com os golpes do Liu Kang e nada do jogo original mudou (teste dos lutadores de sempre).
- [ ] **L9 Sem limite de triângulos (usuário, 14/12).** **Feito em parte (15/12):** o arquivo do modelo cresce quando o corpo é o último objeto (Liu Kang, Sub-Zero): a cauda de registros de 0x70 bytes vai para o fim com os ponteiros de dentro corrigidos (eram eles que travavam a carga). Lulu com 2.000 triângulos no corpo do Sub-Zero (445 KB) carrega e luta; com o modelo inteiro (2.873 triângulos, 617 KB, maior que o do Liu Kang) também. Falta: medir até onde vai (memória do pacote do lutador, quadros/s) e o caso com objeto depois do corpo (Kung Lao). Medido em 15/12: num corpo de vários objetos (Liu Kang) o limite hoje é o espaço dos blocos do corpo, porque a lista de caixas de colisão depois dele não pode andar (L4); no Homem de Terno (um objeto) 5.000 triângulos e 529 KB funcionaram. os ~5.000 triângulos são do PS2 de verdade, não do runtime. (a) O conversor divide a malha em quantos blocos precisar (o jogo já usa vários por osso: o Homem de Terno tem 61 blocos para 30 ossos; cada bloco cabe numa remessa para a VU1, a medir: o maior visto tem 204 vértices); (b) área do pacote maior para os lutadores novos (RAM extra do runtime); (c) medir quadros/s com 20 mil, 50 mil e 100 mil triângulos num lutador e com dois na tela (`PS2X_PERF=1`, luta do Sub-Zero): o Linux não pode perder desempenho, então o padrão fica no que não pesa e o resto vira opção. O script do Blender já aceita `--triangulos=N` (0 = sem redução).
  - *Pronta quando:* um lutador novo com o modelo inteiro (o Kleber tem 108 mil) roda e o desempenho medido está anotado aqui.
- [ ] **L8 Muitos lutadores** (começado em 15/12). **Segundo personagem (15/12): o Seu Siriguejo (93)**, do `Mr_Krabs.fbx` do usuário (sem as texturas: cores por material), com o corpo e os golpes do Liu Kang, preparado pelo `scripts/preparar_blender.py` (configuração `scripts/personagens/seu_siriguejo.json`) e instalado pelo `lutador_novo.py --ajustar-bracos`. Antes: `scripts/lutador_novo.py` instala um personagem a partir do GLB preparado e do atlas (IDs do corpo, material, vaga cortada livre para os arquivos, registro). Conferido: refaz o Kleber idêntico, e o Kleber no corpo do Kung Lao (93) carrega e luta. Por corpo: Liu Kang ~2.900 triângulos e limpo; Kung Lao ~2.460, com o chapéu dele (um objeto à parte, com a mesma textura) na cabeça do personagem. As vagas cortadas para os arquivos (`VAGAS_LIVRES` no script) são 14: dois lutadores novos com a mesma vaga de arquivos não jogam juntos. Falta: 200+ registrados (gerados de teste), memória e tempo de carga medidos; o painel de escolha com rolagem/busca.

## 3b. Fila de personagens (modelos do usuário, na raiz do projeto; fora do git)

| Ordem | Arquivo | Personagem | Situação |
|---|---|---|---|
| 1 | `Mr_Krabs.fbx` | Seu Siriguejo (93) | no jogo (15/12); sem as texturas PNG (cores por material) |
| 2 | `kung-_fu_panda_-_po.glb` | Po (94) | no jogo (15/12); pele com pesos automáticos, texturas do arquivo, 2.200 triângulos |
| 3 | `Crab.glb` | Caranguejo (95) | no jogo (15/12); pele, textura do arquivo, altura 1,30 (é largo) |
| 4 | `Ant_free_2_.fbx` | Formiga (96) | no jogo (15/12); pele; a textura do corpo não veio (pintado de vermelho), o resto com as cores do arquivo |
| 5 | `Sonic.max` | Sonic | de lado (pedido do usuário): abre com a extensão "Import Autodesk MAX" do Blender, mas as texturas (`SonicMap1`, `eye texture2`) não vieram |
| 6 | `chicken.zip` (`chickenV2.blend`, CC0) | Galinha (97) | no jogo (15/12); textura do arquivo, sem braços (`--sem-bracos`) |
| 7 | `low-poly-lulu/` (modelo do usuário) | Lulu (98) | no jogo (15/12); corpo do Sub-Zero, modelo inteiro (2.873 triângulos, arquivo de 618 KB), pose A, pesos do Blender |
| 8 | `18/source/18.glb` (960 mil triângulos) | 18 (99) | no jogo (15/12); corpo do Shao Kahn (no Kintaro os braços viravam lâminas); aparecem o elmo e as ombreiras do Shao Kahn: trocar para Sub-Zero ou Liu Kang |
| 9 | `lagando.glb` (o próprio usuário) | LAGANDO (100) | no jogo (15/12); Liu Kang, 3.300 triângulos (1.446 no rosto), o máximo que o corpo do Liu aceita; golpe novo no R3 a fazer |

## 4. Riscos

- **Um ponto que lê uma tabela sem redirecionar:** trava ou troca dados de lutador. Mitigação: a L0 lista as leituras pelo código gerado, e cada tarefa tem teste com os lutadores de sempre.
- **Campos de 8 bits:** se o número passa por um byte em algum lugar (ex.: rede de golpes, save), o limite é 255 até remendar esse ponto.
- **Save do cartão:** o número do lutador escolhido vai no save; um save com lutador novo não abre num jogo sem o mod (aviso na tela).
- **Memória:** cada pacote ocupa a área do jogador; lutador novo não pode passar do tamanho dela (`ARQUITETURA.md`, tabela de áreas em `0x64E998`).
