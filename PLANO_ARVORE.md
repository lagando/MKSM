# Plano: árvore de passivas do RPG (refeito em 11/12)

Pedido do usuário:
- **06/12:** trocar os pontos diretos (Força, Defesa…) por uma árvore em que cada escolha libera as seguintes, com habilidades únicas; inimigos mais fortes depois de certo ponto do jogo.
- **11/12:** "vai ser árvore de passivas mesmo, inspirada no Path of Exile". Todo o progresso do RPG passa pela árvore.

Formato dos outros planos: tarefas na ordem, cada uma com o que fazer, como verificar e quando está pronta. Com o modo RPG desligado, o jogo não muda (`PLANO_RPG.md`, regra 1). **Inspirada, não copiada:** a ideia (mapa grande, caminhos, nós pequenos, notáveis e chaves com custo) é a do Path of Exile; nomes, números, desenho e arte são nossos.

## 1. O que muda e o que fica

| | Hoje | Com a árvore |
|---|---|---|
| XP, nível, curva, nível máximo 100 | `PLANO_RPG.md` §3.1–3.2 | igual |
| Pontos | 1 por nível | 1 por nível **+ 1 por chefe derrotado na história** (§2) |
| Onde se gastam | 6 atributos na aba RPG | nós da árvore, na aba **Árvore** (a aba RPG continua com nível, XP e o resumo dos efeitos) |
| Efeitos | Força, Defesa, Vida, Roubo, Regeneração, Sabedoria | os mesmos viram efeitos de nós pequenos, mais habilidades únicas em notáveis e chaves |
| Indicador "Nv 7+2", aviso de nível, tag no load, Ko-op | §3.5–3.9 | igual (cada jogador tem a própria árvore) |
| Velocidade, golpes, economia do jogo (XP que compra golpes, moedas) | não mexe | **continua sem mexer**: a árvore não libera golpes nem muda animação (regras 5 e 6 do `PLANO_RPG.md`) |

## 2. Quantos pontos uma campanha dá (e o tamanho da árvore)

- **Medido (perfis do usuário em `portatil/MKSM-linux/rpg_mc0_slot*.ini`):** a campanha inteira com o Johnny Cage no modo RPG (o save mais avançado do usuário, zerado; slot 5, 03/12) terminou no **nível 20 com 76.888 de XP ganho**. Uma campanha dá ~19 pontos pela curva de hoje.
- **No Path of Exile** se pega ~10% da árvore; aqui, com 19 pontos, uma árvore de 70 nós deixaria pegar ~27%, mas as chaves nas pontas ficariam a 8–10 nós do início: daria para chegar a uma só, no fim do jogo.
- **Proposta:** além do nível, **+1 ponto por chefe derrotado** na história (como as recompensas de missão do Path of Exile): Goro, Kintaro, Baraka, Mileena, Scorpion, Reptile, Kitana, Sub-Zero, Shang Tsung, Shao Kahn… (~10, lista exata na T5). Com isso, ~30 pontos por campanha, e a árvore fica com **~90 nós**: dá para fechar uma região inteira e chegar a 2–3 chaves, ou espalhar.
- **Ajustável sem recompilar:** `RPG_PONTOS_POR_NIVEL` (já existe) e `RPG_PONTOS_POR_CHEFE=1` (nova). O arquivo da árvore pode crescer depois (Novo Jogo+, T9) sem mexer no código.

- **Árvore grande e XP mais fácil (usuário, 12/12):** "aumenta bem a árvore pra que cada ramo sempre dê caminho para 2 ramos". A padrão virou uma árvore binária: em cada região, tronco de 3 pequenos até um notável que se divide em 2 ramos; cada ramo, 3 pequenos até outro notável que se divide de novo; três divisões, 8 pontas por região (4 chaves e 4 notáveis grandes). 248 nós (61 por região e 4 do centro), 16 nós da entrada até uma ponta. As chaves novas (Fio da Navalha, Sede Eterna, Coração de Pedra, Fortaleza, Mente Aberta, Ascese, Berserker, Arte Perfeita) são só "mais/menos" e não pediram código. Limite de nós subiu para 512 (`kMaxNos`). Curva de XP mais barata: 400, 480, 560… (`RPG_XP_PRIMEIRO=400`, `RPG_XP_AUMENTO=80`, sem aceleração nem acréscimos); a campanha do Johnny (76.888 de XP) passa do nível 20 para o 40, uns 39 pontos mais os chefes. O gerador da árvore fica fora do repositório: o texto em `mksm_arvore.inc` é a fonte.

- **Ramos ligados e mais longos (usuário, 12/12):** "faz a árvore se conectar os ramos todos e aumenta o tamanho dos ramos". Cada trecho tem 5 pequenos (eram 3) e a árvore vai até o raio 1900 (era 1420). Pontes de pequenos ligam, pelo arco, os notáveis vizinhos da 1ª divisão (3 nós) e da 2ª (2 nós) e as pontas vizinhas (1 nó); um anel de fora liga a última ponta de cada região à primeira da seguinte (2 nós). Virou uma teia: dá para ir de um ramo a outro e de uma região à vizinha pela borda. 440 nós (cabem nos 512). O notável Meditação do Espírito virou Contemplação (o nome ficou com a habilidade).
- **Cores e caminho (12/12):** os nós pequenos ganharam a cor do atributo (`TreeNode::stat`) com legenda; escolher um nó fora de alcance mostra o caminho mais curto a partir dos nós pegos (busca em largura que não passa por entradas, que não se pegam) e o custo; o X pega o caminho inteiro se os pontos dão.
- **Dois caminhos em cada trecho (usuário, 12/12):** "eles vão em linha reta, eu quero dar opção, então tem que sair 2 opções de cada ponto". Cada trecho, inclusive o tronco que sai da entrada, virou dois caminhos de 5 pequenos que saem do mesmo ponto, se curvam para lados opostos e se juntam no notável seguinte; cada caminho dá um atributo da região (Sangue: Força ou Sanguessuga; Pedra: Vigor ou Couraça; Espírito: Estudo ou Respiração; Fúria: Ritmo ou Técnica; no tronco, o atributo dele e o outro da região). De cada notável saem 4 caminhos. A força de um caminho até a ponta não mudou (20 pequenos), só a escolha. 744 nós, raio 2150 (era 1900); limite subiu para 1024 (`kMaxNos`; o save state de depuração antigo não serve mais). Ids: o primeiro caminho manteve os ids de antes (`sat1`, `saa3`…) e o segundo ganhou um `d` (`satd1`, `saad3`…), então saves com a árvore anterior continuam ligados. Zoom mínimo 0,26 para caber a árvore inteira.

## 3. Como fica para o jogador

- **Aba Árvore** na janela do F1/R3 (abre nela quando há pontos livres). O mapa tem quatro **regiões** em volta de um centro.
- **Início pelo lutador** (como as classes do Path of Exile): cada lutador começa num ponto de entrada da região que combina com ele, e de lá pode ir para qualquer lado; o caminho até as outras regiões só custa mais pontos. Tabela no arquivo da árvore, com um padrão:

| Região | Tema | Lutadores (padrão; o usuário ajusta) |
|---|---|---|
| **Sangue** (vermelho) | ataque, roubo de vida | Liu Kang, Scorpion, Baraka, Mileena, Tarkatas |
| **Pedra** (cinza) | defesa, vida | Jax, Goro, Kintaro, Shao Kahn, Onis |
| **Espírito** (azul) | regeneração, XP, barra de fatality | Kung Lao, Raiden, Ermac, Noob Saibot, Smoke, Sub-Zero |
| **Fúria** (dourado) | combos e especiais | Kitana, Jade, Johnny Cage, Sonya, Reptile |

- **Regra de ligação:** só se pega um nó vizinho de um que você já tem (ou o ponto de entrada).
- **Tipos de nó:**
  - **pequeno** (a maioria): efeito modesto, ex.: +4% de dano, +5% de vida;
  - **notável** (fim de um grupo de 3–5 pequenos): mais forte, às vezes com efeito novo;
  - **chave** (uma ou duas por região, nas pontas): muda o jeito de jogar e quase sempre tem um custo.
- **Controle:** direcional pula para o nó vizinho mais próximo na direção; X pega; Quadrado mostra a descrição; L1/R1 zoom; analógico arrasta. Mouse: clique pega, roda dá zoom, arrastar move.
- **Refazer (usuário, 11/12):** refazer a árvore inteira (todos os pontos voltam livres) **só 1 vez por save**, e ganha **mais 1 ao abrir a sala final**. Fora disso, nó pego fica pego. (`RPG_REFAZER_LIVRE=1` no `mksm.ini` deixa livre, para testes.)

## 4. A conta dos efeitos

Duas famílias, como no Path of Exile, para o poder crescer sem explodir:

- **"aumentado"** (nós pequenos e a maioria dos notáveis): somam entre si. Dez nós de +4% de dano = +40%.
- **"mais/menos"** (chaves e poucos notáveis): multiplicam. Uma chave com 40% mais de dano em cima dos +40% dá 1,4 × 1,4 = 1,96×.

Ordem do dano causado: base × (1 + soma dos "aumentado") × produto dos "mais/menos" ÷ (1 + vida extra dos inimigos). Roubo de vida cura sobre o resultado. Tetos que continuam: dano recebido nunca abaixo de 10% (Defesa), regeneração até 10%/s, Sabedoria até +15% (pedido do usuário em 17/11). Arredondamento e mínimo de 1 de dano como hoje.

## 5. Conteúdo da primeira versão

Classificação pelo que já existe no código. **Fácil:** usa as contas que o RPG já faz (dano causado/recebido, vida, cura, XP). **Médio:** gancho novo num ponto conhecido (acerto `func_2FEDB8`, barra `func_1757D0`, morte do inimigo no `hookDamage`, objeto do jogador). **Investigar:** fora da primeira versão.

### Nós pequenos (efeitos de hoje, agora espalhados)

| Efeito | Valor por nó | Região |
|---|---|---|
| dano causado | +4% | Sangue, Fúria |
| roubo de vida | +0,6% do dano | Sangue |
| dano recebido | −3% | Pedra |
| vida máxima | +5% | Pedra |
| regeneração | +0,1%/s | Espírito |
| XP para o nível (Sabedoria) | +3% | Espírito (teto +15%) |
| dano com combo (a partir do 5º acerto) | +6% | Fúria (médio) |
| dano dos especiais (R1 + botão) | +6% | Fúria (médio) |
| barra de fatality por acerto | +8% | Espírito (médio) |

### Chaves (nas pontas)

| Nome | Efeito | Custo | Nível |
|---|---|---|---|
| **Pacto de Sangue** | roubo de vida 3× | regeneração não funciona | fácil |
| **Pele de Pedra** | 40% menos dano recebido | 25% menos dano causado | fácil |
| **Último Suspiro** | abaixo de 25% de vida, 60% mais dano | acima de 75% de vida, 20% menos dano | fácil |
| **Monge Iluminado** | +50% de XP para o nível e regeneração 2× | 20% menos vida máxima | fácil |
| **Imortal** | um golpe que mataria deixa com 1 de vida; volta a cada sala | — | médio |
| **Fúria Sem Fim** | cada acerto do combo +2% de dano (até +40%), zera ao apanhar | 15% mais dano recebido | médio (contador de combo `func_175878`) |
| **Carniceiro** | barra de fatality enche 2×; fatality cura 30% | roubo de vida não funciona | médio |
| **Elo de Irmãos** (Ko-op) | metade da cura de um vai para o parceiro | 10% menos vida própria | fácil |

### Notáveis (exemplos)

| Nome | Efeito | Nível |
|---|---|---|
| **Golpe Final** | +50% de dano em inimigo com menos de 20% de vida | fácil |
| **Pele Fechada** | regeneração +200% depois de 5 s sem apanhar | fácil |
| **Sábio** | +1 ponto da árvore a cada 10 níveis | fácil |
| **Ladrão de Almas** | inimigos +30% de XP; chefes +100% | fácil |
| **Sede** | matar um inimigo cura 5% da vida | médio |
| **Muralha** | 50% menos dano dos chefes | médio |
| **Caçador de Demônios** | +25% de dano em Onis, Tarkatas e demônios | médio (bloco do inimigo) |
| **Adrenalina** | depois de apanhar, +20% de dano por 3 s | médio (temporizador no `hookFrame`) |

### Para investigar (fora da primeira versão)
Velocidade de ataque ou de movimento (fere a regra 5 hoje), acerto crítico com efeito visual, empurrão maior, dano em área, e algo como as "ascensões" do Path of Exile (uma mini-árvore por lutador liberada num ponto da história).

## 6. Dificuldade que cresce (sem mudança desde 06/12)

Com a árvore o jogador fica bem mais forte no fim; os inimigos acompanham, somando quatro parcelas no dano e na vida deles: a **base** de hoje (+30%); **progresso na história** (a partir da 10ª fase, +5% por fase, até +100%; `RPG_INIMIGO_DESDE_FASE`, `RPG_INIMIGO_POR_FASE`); **moedas do jogo** que liberam habilidade (+4% cada; `RPG_INIMIGO_POR_MOEDA`, bits no save a mapear); e, opcional, **nível acima do esperado** para a fase (`RPG_INIMIGO_POR_NIVEL`). Chefes à parte (`RPG_CHEFE_VIDA`, +50%). Uma linha na aba RPG mostra o bônus atual dos inimigos.

## 7. Dados e código

- **Arquivo da árvore** `arvore_rpg.txt` ao lado do `mksm.ini` (vem um padrão no pacote; o usuário pode editar e balancear sem recompilar):
  - uma linha por nó: `id x y tipo região nome | efeitos | ligações` (ex.: `s12 340 -120 pequeno furia Fúria Menor | dano_combo=6 | s11 s13`);
  - uma seção de entradas: `entrada sangue s1` e lutadores: `lutador 90 furia` (bloco do Johnny Cage);
  - validação ao carregar (fronteira de confiança): ids únicos, ligações nos dois sentidos, tudo alcançável das entradas, efeitos conhecidos; erro no log e volta à árvore padrão embutida. Nunca trava o jogo.
- **Efeitos** viram uma tabela `efeito → valor` (aumentado somado, mais/menos multiplicado), refeita só quando a árvore muda; o `effect()`, o `dealtDamage` e o `takenDamage` de hoje passam a ler dela.
- **Save:** o `rpg_mc0_slot<n>.ini` ganha `ARVORE=s1,s4,s12,…`, `ARVORE_J2=…`, `REFAZER=` (quantos restam; o da sala final é dado uma vez, marcado em `REFAZER_FINAL=1`) e `CHEFES=` (bits dos chefes que já deram ponto). Save antigo, com atributos: os pontos voltam livres e um aviso diz para montar a árvore.
- **Tela:** ImGui com `ImDrawList`, desenhada só com a janela aberta (custo zero no jogo). Visual no espírito do pedido de 06/12, com arte nossa:
  - fundo escuro com textura sutil e vinheta; cada região no seu tom;
  - nó apagado em cinza; **nó pego acende** com brilho em camadas e pulso leve;
  - **ligações acendem** do nó pego ao vizinho; as que levam a nós já alcançáveis ficam meio acesas, para mostrar o caminho;
  - ao pegar, um estouro curto de luz correndo pela ligação;
  - notáveis maiores com moldura; chaves grandes com anel ornamentado e o ícone da região;
  - descrição em caixa, nome na cor do tipo, custo em vermelho;
  - zoom interpolado e arrasto com inércia.
- **Onde:** `mksm_arvore.inc` (árvore, efeitos, tela) e `mksm_dificuldade.inc`, incluídos no `mksm_rpg.cpp` como os outros `.inc` (sem tocar no `ps2_runtime.h`).

## 8. Tarefas, na ordem

### [x] T0 Barra amarela da regeneração (defeito de hoje)
- **Feito (11/12):** o rastro amarelo do HUD (float em `0x4BBB5C`) só desce depois de 60 quadros seguidos com a vida igual à do quadro anterior (float em `0x4C0F30`, gravado no fim da `func_183978`; no Ko-op, a soma dos dois); a regeneração e o roubo de vida mudavam a vida e zeravam a contagem (`0x4C0EC4`). Agora a cura somada também vai para a vida do quadro anterior (`hudHealed`). Medido com Regeneração 10 na sala `0x61`: antes, toda a vida que falta amarela; depois, rastro curto que vira vermelho, como sem regeneração.
- **Sintoma (usuário, 06/12):** com 3 ou mais pontos de Regeneração, toda a vida que falta fica amarela na barra.
- **Fazer:** num save com o jogador ferido, comparar a estrutura da vida (`obj+0x210`, vida em `+0x398`) antes e depois de pegar uma cura do jogo; achar o campo da parte amarela. Ou a regeneração passa pela cura do jogo em passos pequenos, ou o campo amarelo acompanha a vida a cada passo.
- **Verificar:** com regeneração alta, só a vida sobe, sem faixa amarela; a cura do jogo continua mostrando o amarelo.

### [x] T1 Efeitos em tabela (nada muda para o jogador)
- **Feito (11/12):** `enum Ef` e `struct Efeitos` no `mksm_rpg.cpp` (aumentado soma, mais/menos multiplica; `danoMult`, `recebidoMult`, `vidaMult`, `regenPorSegundo`, `xpMult`); por enquanto montados dos 6 atributos (`efeitosDe`). Autoteste com os números de antes e os novos (regeneração no teto, Sabedoria +15%). Única diferença: no Ko-op, o dano de projétil usa a média dos efeitos dos dois (antes, a média arredondada dos pontos).
- **Fazer:** os 6 atributos de hoje viram efeitos numa tabela (aumentado/mais); `effect()`/`dealtDamage`/`takenDamage` leem dela.
- **Verificar:** autoteste do RPG com os mesmos números de antes; o mesmo save RPG dá o mesmo dano antes e depois.

### [x] T2 Árvore em arquivo, validação e save
- **Feito (11/12):** `mksm_arvore.inc` (árvore padrão embutida de 84 nós: 4 entradas, 4 caminhos do centro, por região tronco de 3 e dois ramos de 4 pequenos, notável, 2 pequenos e chave; leitor do `arvore_rpg.txt`, validação, regra de alcance, conexão com a entrada, efeitos somados). A padrão é gravada em `arvore_rpg_padrao.txt` ao lado do `mksm.ini` como modelo. Save: `ARVORE=`, `REFAZER=`, `REFAZER_FINAL=`, `CHEFES=` (por jogador, `_J2`); save com os atributos antigos devolve os pontos e mostra um aviso. Autoteste: árvore padrão válida, quatro arquivos quebrados recusados, alcance, nó solto derruba, efeitos somados e multiplicados.
- **Fazer:** leitor do `arvore_rpg.txt`, árvore padrão embutida (~90 nós, só efeitos fáceis, entradas por região, tabela lutador → região), regra de ligação, devolver nó, `ARVORE=` no save, conversão do save antigo.
- **Verificar:** autoteste: nó solto recusado, nó sem ligação recusado, devolver nó que deixaria outro solto recusado, arquivo quebrado volta ao padrão; save grava e lê.

### [ ] T3 Tela da árvore
- **12/12 (pedido do usuário):** direcional ou analógico esquerdo escolhem o nó; analógico direito, L2/R2 ou a roda dão zoom, até a árvore inteira (afastado, a câmera vai para o centro); ao pegar, uma luz corre da entrada até o nó novo e o caminho pego fica aceso, com pontos de luz andando para fora. Nós de habilidade com losango azul.
- **Feito no código (11/12), falta o usuário aprovar o visual:** aba **Árvore** na janela (F1/R3), aberta direto quando há pontos livres; mapa com zoom (L2/R2, roda), arrasto com o mouse, direcional pula para o nó mais próximo na direção, X ou clique de novo pega; nós e ligações acendem na cor da região, estouro de luz ao pegar, notáveis com moldura, chaves com anel ornamentado. A aba **RPG** mostra nível, XP, pontos gastos e de chefes, o resumo dos efeitos e "Refazer a árvore". Testado por roteiro (`MKSM_GFX_SCRIPT`): abre no início da Fúria, pega "Força" e "Caminho", o resumo mostra +4% de dano e +3% de vida.
- **Fazer:** aba Árvore com mapa, zoom, arrasto, navegação por controle e mouse, descrição, pontos livres e refazer (com o contador de refazer restante), com o visual do §7.
- **Verificar:** pegar 5 nós só com o controle, salvar, carregar; quadros por segundo iguais com a janela fechada (`PS2X_PERF=1`).
- **Pronto quando:** o usuário aprova o visual (capturas antes, para opinar) e monta uma build sem ajuda.

### [x] T4 Chaves e notáveis fáceis
- **Feito (11/12):** Pacto de Sangue, Pele de Pedra e Monge Iluminado pela própria conta (mais/menos); Sábio em `pontosTotais`; Ladrão de Almas (+15% de XP); Último Suspiro e Golpe Final em `bonusSituacao` (autoteste); Pele Fechada (o notável regenera 0,3%/s e +200% depois de 5 s sem apanhar, pelo vsync `0x67B79C`); Elo de Irmãos (metade da cura vai para o parceiro, no roubo de vida e na regeneração). Da T7 já entraram Sede (matar cura) e Imortal (um golpe por sala deixa com 1 de vida; volta no `hookRoom`). Medido com o Jax e o caminho até a Pele de Pedra (`MKSM_RPG_TEST_ARVORE`, sala `0x61`): primeiro golpe do Oni 20 → 10, vida máxima 200 → 230.
- Pacto de Sangue, Pele de Pedra, Último Suspiro, Monge Iluminado, Elo de Irmãos, Golpe Final, Pele Fechada, Sábio, Ladrão de Almas. Autoteste por efeito.

### [x] T5 Ponto por chefe derrotado (e refazer da sala final)
- **Feito (11/12):** lista `kChefes` (Goro 47/57, Kintaro 81/58, Shao Kahn 64, versões Boss do Baraka, Scorpion, Reptile, Kitana, Sub-Zero e Johnny Cage, Shang Tsung 62, Mileena 66, Jade 67, Ermac 68, Kano 54, Inferno Scorpion 55, Orochi Hellbeast 30); no `hookDamage`, o golpe que zera a vida de um inimigo da lista marca o bit em `CHEFES` dos dois jogadores (+1 ponto cada, uma vez por chefe). Entrar na sala final (`0x49`, tabela `{nome, sala}` do `MODDING.md`) dá +1 refazer uma vez (`REFAZER_FINAL`). Medido: jogo novo RPG com `MKSM_SALA=0x49`, refazer 1 → 2 nos dois jogadores. Não testado em jogo: derrotar um chefe (só o autoteste do bit e da conta de pontos).
- **Fazer:** lista dos chefes da história (bloco do inimigo e sala), detectar a morte no `hookDamage` (vida chega a 0 com o bloco na lista), marcar o bit em `CHEFES=` e dar o ponto uma vez por save.
- **Verificar:** num save antes do Goro, vencer o Goro dá 1 ponto; recarregar e vencer de novo não dá outro.

### [x] T6 Dificuldade por chefes e por moedas
- **Feito (11/12):** o avanço na história é contado pelos chefes derrotados (os mesmos bits do T5), no lugar de uma tabela de fases: +6% de dano e de vida dos inimigos por chefe a partir do 2º (`RPG_INIMIGO_POR_CHEFE`, `RPG_INIMIGO_DESDE_CHEFE`), +4% por moeda (`RPG_INIMIGO_POR_MOEDA`, bits em `save+0x4BE4`: Fatality `0x1`, Multality `0x80`, Brutality `0x800`), até +100% (`RPG_INIMIGO_EXTRA_MAX`); chefes com +50% de vida à parte (`RPG_CHEFE_VIDA`). A aba RPG mostra a linha "Inimigos: +X% de dano e +Y% de vida". Autoteste da conta.
- **Falta:** as moedas de habilidade (defesa, pulo duplo, golpes de corrida) não ficam em `save+0x4BE4`; mapear com saves de antes e depois de pegar cada uma e somar na mesma conta.
- Como em 06/12 (§6): mapa dos bits das moedas (save antes e depois de pegar cada uma), tabela sala → fase, chaves no `mksm.ini`, linha na aba RPG.

### [x] T7 Chaves e notáveis médios
- **Feito (11/12):** Muralha (dano de chefe −50%, pelo bloco do atacante em `kChefes`), Caçador de Demônios (+25% em Onis 15/33/36/37, Tarkatas 14/28 e demônios 10–13), Adrenalina (+20% por 3 s depois de apanhar), Fúria Sem Fim (+2% por acerto do combo até +40%, com o contador próprio por jogador que zera ao apanhar ou 2 s sem acertar), dano de combo (do 5º acerto), dano de especial (a animação atual está num nó com R1 da lista em pé, `animEspecial`), Carniceiro (ganho da barra 2× no gancho da `func_17BB50`, mudando o `$f12` antes da original; a fatality, golpe que tira a vida inteira, cura 30%). Bônus de combate numa função pura com autoteste (`bonusCombate`). Medido: Johnny com o caminho até o Caçador, jab no Oni com ×1,25 a mais.
- Imortal, Fúria Sem Fim, Carniceiro, Sede, Muralha, Caçador de Demônios, Adrenalina, e os pequenos de combo, especial e barra de fatality. Um de cada vez, cada um testado num save com inimigo (`MKSM_SALA=0x61`).

### [ ] T8 Balanceamento com o usuário
- O usuário joga um RPG do começo; números da árvore e da dificuldade ajustados só pelo arquivo e pelo `mksm.ini`.

### [x] T10 Habilidades ativas no L3 e no R3 (usuário, 12/12)
- **Pedido:** "o r3 e l3 não fazem nada no jogo normal né? vamos colocar umas habilidades tipo a do goro la na arvore para ativar com um dos dois".
  - **Pose do Goro (pendente, 12/12):** feita e retirada no mesmo dia: o "Exibir-se" do Goro apertando R1 + quadrado por ele foi um entendimento errado do pedido. Esclarecer com o usuário o que é a pose e onde entra antes de mexer de novo.
- **Feito (12/12):** 8 pontas da árvore (as `aab` e `bba` de cada região) liberam uma habilidade ativa (`ativa=<n>` no arquivo, `kHabilidades` em `mksm_rpg.cpp`), com duração e recarga pelo vsync `0x67B79C`:
  - Sangue: Frenesi de Sangue (8 s, +25% de dano e 10% de roubo), Lâmina Faminta (10 s, Golpe Final +100% e matar cura 5%);
  - Pedra: Pele de Ferro (6 s, 70% menos dano recebido), Segundo Fôlego (cura 30% na hora);
  - Espírito: Meditação (8 s, 3% de vida por segundo), Exibir-se (15 s de XP em dobro);
  - Fúria: Fúria Desperta (8 s, 50% mais dano), Grito de Guerra (10 s, +25% de dano e 20% menos recebido, nos dois jogadores no Ko-op).
- Na luta, L3 e R3 (os botões mapeados, de cada controle) usam a habilidade do atalho; a nova vai para o primeiro botão livre ao pegar o nó, e a aba RPG troca ("Habilidade no L3/R3"). O HUD mostra os dois atalhos embaixo da barra de vida (verde pronta, amarelo em uso com os segundos, cinza recarregando) e o nome em destaque ao usar. Os atalhos ficam no perfil (`ATALHOS=`). O efeito entra pela mesma conta dos nós (`aplicaHabilidades` no fim de `efeitosDe`); autoteste da Pele de Ferro.
- **Medido (roteiro `h`/`j` do `MKSM_GFX_SCRIPT`, Johnny na sala `0x61`):** L3 Fúria Desperta e R3 Grito de Guerra disparam; o segundo aperto na recarga não faz nada; a aba RPG troca os botões e aceita "nenhuma".
- **Falta:** a pose do Goro (T9): a Exibir-se hoje só dá XP.

- **27/12 (usuário): poder só no L3.** "O L3 pode manter, o R3 sai [...] por enquanto deixa só o L3. A pessoa vai escolher qual poder ela quer usar no L3, na árvore do RPG." Feito: na árvore, X num poder já pego o põe no L3, e X de novo tira; a aba RPG continua trocando. O primeiro poder pego vai para o L3 vazio. Um save da 2.1.1 com poder no R3 passa o dele para o L3, se está vazio (`kAtalhos` = 1 em `mksm_rpg.h`). A aba da árvore marca o poder que está no L3. A defesa contínua do jogador 2 no direcional para cima saiu junto.

### [ ] T11 (futuro) Poderes no direcional para cima e para baixo (usuário, 27/12)
- **Pedido:** dois poderes a mais, no direcional para cima e no para baixo, "de acordo com o que está sobrando na árvore". Só quando o usuário pedir.
- **Fazer:** `kAtalhos` = 3 e os dois botões ao lado do L3 em `habilidades` (`mksm_online.cpp`, pelos botões do lockstep) e na leitura da janela (`boundPressed`, `ps2_runtime.cpp`); a escolha na árvore passa a perguntar o botão; o HUD desenha três; `ATALHOS=` já guarda uma lista.
- **Conferir antes:** se o direcional faz algo na luta (com o analógico na mão, o MKSM não o usa para andar) e o que ele abre fora dela (o mapa).

### [ ] T9 (depois) Novo Jogo+, "ascensões" e a pose do Goro
- Terminar a história libera recomeçar com a árvore e +50% nos inimigos; mini-árvore por lutador, se o usuário quiser.
- **Pose do Goro (pedido do usuário, 11/12, "se der muito trabalho, deixa pro final"):** um nó que dá a qualquer lutador a pose do Goro de abrir os braços para se exibir, sem dano. A animação é do pacote do Goro, que só está carregado quando ele está na sala; para os outros, teria de ser emprestada como os golpes do Kung Lao (Goro carregado como jogador escondido, `loadHidden`, e um nó de golpe com a animação dele num botão livre). Fica para depois.

## 9. Para o usuário decidir

1. **Pontos:** 1 por nível + 1 por chefe (~30 por campanha, árvore de ~90 nós), como proposto? Ou outro ritmo?
2. **Início por lutador:** a tabela do §3 (quem começa em qual região) serve? Ou todos começam no centro?
3. **Refazer:** com Incenso (como proposto) ou livre, como os atributos de hoje?
4. **Chaves e notáveis do §5:** quais entram, quais saem, ideias suas?
5. **Dificuldade (§6):** a partir de qual fase sobe, quanto cada moeda soma e qual o máximo?

Respondido (11/12): o save do Johnny Cage zerado no modo RPG é o mais avançado do usuário; a conta do §2 vale.

**Respostas do usuário (11/12, "pode fazer tudo"):**
1. **Pontos:** 1 por nível + 1 por chefe derrotado, como proposto.
2. **Início:** cada lutador na região dele; só as 4 regiões.
3. **Refazer:** só 1 vez, e ganha mais 1 ao abrir a sala final (no lugar do Incenso a cada 5 níveis).
4. **Habilidades:** as do §5 e mais, se der. Pedido especial: a pose do Goro de abrir os braços para se exibir (sem dano), como habilidade engraçada; se der muito trabalho, fica para o fim.
