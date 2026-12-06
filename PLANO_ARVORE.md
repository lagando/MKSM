# Plano: árvore de passivas do RPG e dificuldade que cresce (06/12)

Pedido do usuário: trocar os pontos diretos (Força, Defesa…) por uma árvore de passivas em que cada escolha libera as seguintes, com habilidades únicas nos nós; e inimigos mais fortes (dano e vida) depois de certo ponto do jogo. Formato dos outros planos: tarefas na ordem, cada uma com o que fazer, como verificar e quando está pronta. Com o modo RPG desligado, o jogo não muda.

## 1. Como fica para o jogador

- Cada nível dá 1 ponto (como hoje). Na pausa, R3/F1 → aba **Árvore**.
- O mapa tem um **nó de início** no centro e quatro **regiões**. Só se pega um nó ligado a outro que você já tem; cada escolha abre caminhos e afasta dos outros lados.
- Tipos de nó:
  - **pequeno** (a maioria): +3% de dano, +4% de vida…
  - **notável** (fim de um grupo): mais forte ou com efeito extra.
  - **chave** (poucos, nas pontas): habilidade única que muda o jeito de jogar, quase sempre com um custo.
- Controle: direcional pula para o nó vizinho mais próximo na direção; X pega; Quadrado mostra a descrição; L1/R1 zoom; analógico arrasta. Mouse: clique pega, roda dá zoom, arrastar move.
- **Refazer:** devolver um nó (só se não deixar outro solto) custa 1 "orbe de arrependimento", ganho a cada 5 níveis; refazer tudo, de graça uma vez por slot.

### Regiões (~70 nós na primeira versão)

| Região | Tema | Nós pequenos típicos |
|---|---|---|
| **Sangue** (vermelho) | ataque, roubo de vida | +dano, +roubo de vida, +dano com vida baixa |
| **Pedra** (cinza) | defesa | -dano recebido, +vida, menos tempo atordoado |
| **Espírito** (azul) | regeneração, XP, barra de fatality | +regeneração, +XP, +barra por acerto |
| **Fúria** (dourado) | combos e especiais | +dano a partir do 5º acerto, +dano de especial (R1 + botão) |

## 2. Habilidades únicas (nós chave e notáveis)

Classificadas pelo que já existe no código. **Fácil:** usa as contas que o RPG já faz (dano causado/recebido, vida, cura, XP). **Médio:** precisa de um gancho novo, mas o ponto já é conhecido (acerto `func_2FEDB8`, barra `func_1757D0`, morte do inimigo, objeto do jogador). **Investigar:** não se sabe ainda se dá.

### Chave (uma de cada região, nas pontas)

| Nome | Efeito | Custo | Nível |
|---|---|---|---|
| **Pacto de Sangue** | roubo de vida triplica | regeneração não funciona | fácil |
| **Pele de Pedra** | -40% de dano recebido | -25% de dano causado | fácil |
| **Último Suspiro** | abaixo de 25% de vida, +60% de dano | acima de 75% de vida, -20% de dano | fácil |
| **Monge Iluminado** | +50% de XP e regeneração dobrada | -20% de vida máxima | fácil |
| **Imortal (uma vez)** | um golpe que mataria deixa com 1 de vida; recarrega a cada sala | — | médio (detectar o golpe fatal no `hookDamage`) |
| **Fúria Sem Fim** | cada acerto do combo +2% de dano (até +40%), zera se apanhar | dano recebido +15% | médio (contador de combo `func_175878`) |
| **Carniceiro** | a barra de fatality enche o dobro; fatality cura 30% | sem roubo de vida | médio |
| **Elo de Irmãos** (Ko-op) | metade da cura de um vai para o parceiro | -10% de vida própria | fácil (vida do jogador 2 já é lida) |

### Notáveis (exemplos)

| Nome | Efeito | Nível |
|---|---|---|
| **Sede** | matar um inimigo cura 5% da vida | médio (morte do inimigo: vida chega a 0 no `hookDamage`) |
| **Muralha** | -50% de dano dos chefes | médio (inimigo é chefe: bloco na lista de chefes) |
| **Caçador de Demônios** | +25% de dano em Onis, Tarkatas e demônios | médio (bloco do inimigo) |
| **Golpe Final** | +50% de dano em inimigo com menos de 20% de vida | fácil |
| **Adrenalina** | depois de apanhar, +20% de dano por 3 s | médio (temporizador no `hookFrame`) |
| **Sopro do Dragão** | os especiais (R1 + botão) +30% de dano | médio (golpe atual é especial: nó do casador com R1) |
| **Pele Fechada** | regeneração +200% fora de luta (5 s sem apanhar) | fácil |
| **Sábio** | +1 ponto da árvore a cada 10 níveis | fácil |
| **Ladrão de Almas** | inimigos dão +30% de XP; chefes, +100% | fácil |

### Para investigar antes de prometer
Velocidade de ataque ou de movimento (precisa achar o multiplicador de animação do objeto), acerto crítico com efeito visual, empurrão maior, dano em área. Ficam fora da primeira versão.

## 3. Dificuldade que cresce

Hoje: `RPG_INIMIGO_DANO=30`, `RPG_INIMIGO_VIDA=30` (fixos) e `RPG_INIMIGO_POR_NIVEL=0`. O problema: com a árvore, o jogador fica bem mais forte no fim e a história fica fácil.

**Proposta:** quatro parcelas somadas, aplicadas no dano dos inimigos e na vida deles (o `hookDamage` e a vida no aparecimento já são usados pelo RPG):

1. **Base** (como hoje): +30% dano e vida.
2. **Progresso na história:** a partir de uma fase (padrão: a 10ª), +5% por fase passada, até +100% na última. A fase vem do save (fases concluídas) ou da sala atual (`0x6427B0`) numa tabela sala → fase. Chaves: `RPG_INIMIGO_DESDE_FASE=10`, `RPG_INIMIGO_POR_FASE=5`.
3. **Moedas do jogo** (pedido do usuário, 06/12): cada moeda que libera habilidade (bloqueio, pulo duplo, golpes de corrida, Fatality, Multality, Brutality…) soma +X% em dano e vida dos inimigos (padrão +4% por moeda; `RPG_INIMIGO_POR_MOEDA=4`). Assim o jogo endurece junto com o que o jogador aprende, não só com a fase. As moedas ficam em bits no save (já conhecidos: `save+0x4BE4`, bits da Fatality/Multality/Brutality, `MODDING.md`); falta mapear os bits das outras (bloqueio, pulo duplo etc.): pegar uma moeda num save e comparar o bloco antes e depois. A conta é o número de bits ligados, então moeda nova mapeada entra sozinha.
4. **Nível do jogador** (opcional, já existe a chave): +X% por nível acima do nível esperado da fase. Assim quem sobe muito não passeia, e quem está atrás não é esmagado.

- **Chefes** à parte: `RPG_CHEFE_VIDA` (padrão +50%), porque um chefe que morre em 10 s com a árvore cheia perde a graça.
- **Novo Jogo+** (depois): terminar a história no RPG libera recomeçar com a árvore e +50% em tudo.
- No menu RPG, uma linha mostra o bônus atual dos inimigos ("Inimigos: +65% dano, +65% vida").

## 4. Dados e código

- **Arquivo da árvore** `arvore_rpg.txt` ao lado do `mksm.ini` (vem um padrão no pacote; o usuário pode editar): uma linha por nó, `id x y tipo nome | efeitos | ligações`. Ex.: `s12 340 -120 pequeno Fúria Menor | dano_combo=3 | s11 s13`. Validação ao carregar: ids únicos, ligações nos dois sentidos, tudo alcançável do início; erro no log e volta à árvore padrão embutida.
- **Efeitos** viram uma tabela `efeito → valor` somada de todos os nós pegos; o código atual (`effect()`, `dealtDamage`, `takenDamage`) passa a ler dessa tabela. Os atributos de hoje ficam como efeitos (`dano`, `defesa`, `vida`, `roubo`, `regen`, `xp`).
- **Save:** `rpg_mc0_slot<n>.ini` ganha `ARVORE=s1,s4,s12,…`. Save antigo (atributos): os pontos voltam livres e o jogador monta a árvore (aviso na primeira vez).
- **Tela:** ImGui, desenhada com `ImDrawList`; só desenha com o menu aberto (zero custo no jogo). **O visual tem de ser bonito**, no espírito do da imagem que o usuário mostrou (desenho nosso, sem copiar arte de outro jogo):
  - fundo escuro com textura sutil (pedra/pergaminho) e vinheta; regiões com tom próprio (vermelho, cinza, azul, dourado);
  - nós apagados em cinza com contorno fino; **nó pego acende**: brilho em camadas (círculos com transparência crescente para fora), cor da região, pulso leve;
  - **ligações acendem** do nó pego até o vizinho, como um fio de luz; ligações para nós que já podem ser pegos ficam meio acesas, para mostrar o caminho; as outras, apagadas;
  - ao pegar um nó, um "estouro" curto de luz e partículas, e o brilho correndo pela ligação até ele;
  - notáveis maiores, com moldura; chaves grandes, com um anel ornamentado e o ícone da região;
  - descrição em caixa com moldura, nome colorido pelo tipo e o custo em vermelho;
  - zoom suave (interpolado) e arrasto com inércia;
  - ícones e molduras desenhados por nós (vetor no código ou PNG próprio no pacote), no estilo do logo do projeto (sangue, dragão, pedra).
- **Onde:** `mksm_arvore.inc` (árvore, efeitos, tela) e `mksm_dificuldade.inc`, incluídos no `mksm_rpg.cpp` como os outros.
- **Desempenho:** a soma dos efeitos só é refeita quando a árvore muda; no golpe é uma leitura de tabela.

## 5. Tarefas, na ordem

### [ ] T0 Barra amarela da regeneração (defeito de hoje, vale para a árvore também)
- **Sintoma (usuário, 06/12):** com 3 ou mais pontos de Regeneração, toda a vida que falta fica amarela na barra, como se o jogador tivesse pegado um item de cura na hora.
- **Causa provável:** a regeneração grava a vida atual (`+0x398` da estrutura em `obj+0x210`) direto. A barra do jogo tem uma segunda medida, a "vida a recuperar" (a parte amarela, que normalmente aparece quando se pega cura e vai enchendo aos poucos), e ela não acompanha: ou o jogo a recalcula como "até a vida máxima" quando a vida sobe sem passar pela função de cura, ou um campo de alvo fica com o valor máximo.
- **Fazer:** num save com o jogador ferido, comparar a estrutura da vida antes e depois de pegar um item de cura do próprio jogo (o campo da parte amarela e o caminho da cura). Depois, ou (a) a regeneração passa pela cura do jogo em passos pequenos, ou (b) a cada passo de regeneração o campo amarelo recebe o mesmo valor da vida atual.
- **Verificar:** com Regeneração alta (e com o nó Monge Iluminado), a barra mostra só a vida subindo devagar, sem faixa amarela; pegar um item de cura do jogo continua mostrando o amarelo normal.
- **Pronto quando:** o usuário confere com 3, 10 e 20 pontos.

### [ ] T1 Efeitos em tabela (sem mudar nada para o jogador)
- **Fazer:** os 6 atributos de hoje viram efeitos somados numa tabela; `effect()`/`dealtDamage`/`takenDamage` leem dela.
- **Verificar:** autoteste do RPG com os mesmos números de antes; um save RPG dá o mesmo dano antes e depois.
- **Pronto quando:** comportamento idêntico.

### [ ] T2 Árvore em arquivo + validação + save
- **Fazer:** leitor do `arvore_rpg.txt`, árvore padrão embutida (~70 nós, só efeitos fáceis), regra de ligação, `ARVORE=` no save, conversão do save antigo.
- **Verificar:** autoteste: nó solto recusado, nó sem ligação recusado, devolver nó que deixaria outro solto recusado; save grava e lê.

### [ ] T3 Tela da árvore
- **Fazer:** aba Árvore com mapa, zoom, arrasto, navegação por controle, descrição, pontos livres, refazer, com o visual da §4 (nós e ligações que acendem, brilho, animação ao pegar).
- **Verificar:** abrir no menu, pegar 5 nós só com o controle, salvar, carregar; quadros por segundo iguais com o menu fechado.
- **Pronto quando:** o usuário monta uma build sem ajuda e aprova o visual (capturas antes, para ele opinar).

### [ ] T4 Chaves e notáveis fáceis
- Pacto de Sangue, Pele de Pedra, Último Suspiro, Monge Iluminado, Elo de Irmãos, Golpe Final, Pele Fechada, Sábio, Ladrão de Almas. Autoteste por efeito.

### [ ] T5 Dificuldade por fase e por moedas
- **Fazer:** mapa dos bits das moedas no save (comparar antes e depois de pegar cada uma), tabela sala → fase, parcelas da §3, chaves no `mksm.ini`, linha no menu.
- **Verificar:** um save antes e depois de pegar uma moeda: o bônus sobe o valor da moeda; save no começo e no fim da história: o bônus mostrado e o dano real batem com a conta.

### [ ] T6 Chaves e notáveis médios
- Imortal, Fúria Sem Fim, Carniceiro, Sede, Muralha, Caçador de Demônios, Adrenalina, Sopro do Dragão. Um de cada vez, cada um com teste num save com inimigo (`MKSM_SALA=0x61`).

### [ ] T7 Balanceamento com o usuário
- O usuário joga um RPG do começo; os números da árvore e da dificuldade são ajustados pelo arquivo, sem recompilar.

### [ ] T8 (depois) Novo Jogo+ e efeitos "para investigar"

## 6. Para o usuário decidir
1. As 4 regiões e os nomes servem? Quer algum tema a mais (por exemplo, um por lutador)?
2. Das habilidades da §2, quais entram e quais saem? Ideias suas?
3. A partir de qual fase a dificuldade começa a subir, quanto cada moeda soma e quanto no máximo?
4. Refazer com orbes (como proposto) ou livre?
