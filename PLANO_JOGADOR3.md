# Plano: jogador 3 de verdade

**Meta:** um terceiro lutador que existe na fase como os jogadores 1 e 2: objeto de luta, lista de golpes, animações, atualizado a cada quadro. Primeiro uso: o Kung Lao escondido e parado, para o agarrão emprestado engatar em qualquer partida (co-op de dois Kintaros, Mileena + Jade...). Depois: base para um 3º e um 4º jogador controláveis.

**Regra:** com o jogador 3 desligado (`MKSM_JOGADOR3=0`), o jogo não pode mudar. Cada tarefa abaixo segue o formato: o que fazer, como verificar, quando está pronta. Uma por vez, na ordem; marque `[x]` e anote o que foi medido.

**Situação (23/12): pausado.** O primeiro uso (agarrão sem o Kung Lao jogando) foi resolvido de outro jeito no Kintaro 81 (`ROTEIRO.md` R1: a tentativa do próprio golpe de segurar dele com o arremesso em par do Kung Lao). O plano fica para o 3º e o 4º jogador de verdade, só com pedido do usuário (`ROTEIRO.md`, Futuro).

## 1. O que já existe (27/11)

- **Carga:** a reserva (`hookLoadChar` em `mksm_rpg.cpp`) chama `func_1CE6E8(3, 1, …, t1 = 0x60)` depois da carga do jogador 2. O pacote e o modelo do Kung Lao entram na área `0x60` (`0x2000000+`), o pedido do pacote vai para a vaga `0xC` (`hookRequest`) e as animações são registradas por `func_3205E0(2, …)` com um objeto emprestado (`hookRegAnims`). Ver `PLANO_PERSONAGENS.md`, "Terceiro lutador carregado na reserva".
- **O jogo carrega um jogador 2 até no single** (sem escolha, o Kung Lao). O agarrão do Kung Lao funciona quando ele é o jogador 2 de verdade (a confirmar com save, tarefa J0).
- **Objetos de personagem:** `0x5E3780 + i*0x33C0`. `i = 1` e `2` são os jogadores (`0x5E6B40`, `0x5E9F00`); de `3` em diante, inimigos (ativos com `+0x230 == 2`). Ponteiros dos objetos dos jogadores: `[0x6826A8]` e `[0x6826AC]`. Bloco de golpes em `objeto+0x1E0E`, índice do objeto em `objeto+0x68` (base 1), alvo em `objeto+0x1E10`.
- **Funções que tratam os jogadores:** `func_3025D0` (objeto de luta do jogador j), chamado por `func_162E20`, `func_163790` e `func_164460`; `func_1CEE00` monta a sala e lê o lutador de cada jogador em `save+0xCC/0xD0`.
- **O que falta no agarrão com o Kung Lao só na reserva** (medido com `savestate_kintaro_perto_inimigo.bin`): a tentativa `0x1C2` toca, a sublista casa, mas a entrada do arremesso (`0x1C6`) nunca chega a `func_1EAB58`/`func_16D710`. O "encosto" da tentativa não acontece.

## 1b. Medido em 01/12 (antes do J0)

Rastreio com `savestate_kintaro_perto_inimigo.bin` (Kintaro 81 + Kintaro, Kung Lao na reserva; o Kintaro posto atrás de um Oni a 150 unidades) e `capturas/savestates/johnny_r2_inimigo.bin` (Johnny, referência que agarra), com ganchos temporários em `func_16B138`, `func_16F1F8`, `func_2E7F30`, `func_2FEDB8`, `func_16AC90`, `func_1EAB58` e `func_16D710`:
- **Caminho do arremesso:** o R2 casa o nó do agarrão e o comparador já põe na fila as 14 entradas da sublista. A cada quadro, `func_16B138` (consumidor da fila) chama `func_16F1F8(objeto, &nó)`, que testa a chave `+0x2C` de cada entrada com `func_2E7F30(objeto, chave)` e fica com a primeira que passa. A entrada que passa começa por `func_16AC90` → `func_1EAB58` → `func_16D710` (par).
- **A chave que importa é a `0x18AE` ("alvo agarrado"):** passa quando `func_3237C8(0x6FB490, objeto)` devolve um alvo (`objeto+0x22FA`), com o alvo em `+0x2308` ≠ 1, `+0x2BB4` = 0 e `+0x3234` = 0. Johnny: passa no quadro 17 da tentativa; Kintaro: nunca.
- **O vínculo nasce no acerto:** Johnny gera `func_2FEDB8(0, 0xB, 2)` (jogador 1 acerta o objeto `0xB`, tipo 2) logo no começo da tentativa `0xB58`. A tentativa `0x1C2` do Kung Lao no Kintaro **não gera nenhum acerto** (só inimigos acertando). Os argumentos da `func_2FEDB8` são índices de objeto, não ponteiros.
- **Vaga `0x6FB148 + índice×8`** (registro da primeira animação do lutador, raiz da lista): o Kung Lao jogador 2 tem os dois valores; o da reserva fica com o primeiro zerado no índice 2 (o `hookRegAnims` devolve a vaga depois do registro). Preencher com o registro da `0x177` do Kung Lao na reserva (`0x21E9794`) não fez a tentativa acertar.
- **Agarrão próprio do Kintaro** (`0x7BA` → `0x7BB`, testado em 26/11): acerta a 150 unidades; o usuário quer o agarrão dos outros. Misturar a tentativa `0x7BA` com o arremesso `0x1C6` do Kung Lao é recusado.
- **Acerto medido sem mover ninguém** (mover o lutador por código, atrás ou na frente do inimigo, estraga o teste de acerto): `capturas/savestates/jade_inimigo_r2.bin` (Jade + Kung Lao jogador 2 de verdade, inimigo a 556): a tentativa `0x1C2` gera `func_2FEDB8(0, 0xF, 2)` e o vínculo nasce (`+0x22FA` = 2), como no Johnny. `savestate_kintaro_perto_inimigo.bin` (Kintaro, Kung Lao na reserva, inimigo a 497): nenhum acerto do jogador 1, nem pondo o Kung Lao da reserva na vaga do jogador 2 (`0x6FB150`, só teste).
- **Resolvido para o Kintaro 81 (01/12, tarde):** com o save da Jade (`jade_inimigo_r2.bin`, Kung Lao jogador 2), a tentativa `0x1C2` acerta e o arremesso `0x1C6` sai mesmo zerando a vaga do jogador 2 (`0x6FB150`) e trocando o bloco do objeto do jogador 2: a reserva não perde nada disso. O problema é o corpo do Kintaro 81 (a `0x1C2` não acerta nele; o "funcionava antes" do usuário era com o Goro e o Kintaro 58, que já tinham o agarrão). **Correção:** no 81, o nó do agarrão usa a tentativa do golpe de segurar dele (`0x7BA`), que acerta, e as entradas continuam as do par: medido sem mover ninguém, `func_2FEDB8(0, 0xE, 2)` grava o vínculo e `func_16D710(…, 0x1C6)` começa o arremesso em par do Kung Lao (2 de 3 tempos de R2; no outro o acerto foi do tipo 4 e não agarrou). Falta o teste do usuário (aparência e ritmo).
- **Outros corpos (01/12, R2 repetido por 20 s, sem mover ninguém):** Shao Kahn com o Kung Lao jogador 2 (`fatality_shaokahn_inimigo.bin`): a `0x1C2` acertou e o arremesso `0x1C6` saiu (o corpo dele serve). Goro 47 (`2111_goro.bin`): nenhum acerto, mas o Oni mais perto ficou a 564 unidades numa tentativa e acima de 750 nas outras (inconclusivo; o usuário relatou que o Goro agarra).
- **Conclusão até aqui:** o que falta é o acerto da animação `0x1C2` no corpo do Kintaro. Se ele acontece com o Kung Lao jogador 2 de verdade (relato do usuário), a diferença está no que o jogo usa para achar os dados de ataque da animação. O J0 continua sendo o passo que decide.
- **Próximos testes:** (1) J0 com o save que falta; (2) comparar, no Johnny, quem chama a `func_2FEDB8` (o `ra`) e de onde vem o dado de ataque da animação (`+0x430`/`+0x444` na pilha, `PLANO_PERSONAGENS.md`); (3) ver se a tentativa `0x1C2` acerta na Mileena com o Kung Lao na reserva (o usuário relatou que agarrava) — se acertar, o problema é o corpo do Kintaro, não a reserva.

## 2. Riscos

- Os espaços de objeto depois do jogador 2 são dos inimigos: tomar um pode tirar um inimigo da sala ou ser sobrescrito pelo jogo.
- O jogo itera "jogadores" com laços fixos de 2 (câmera, HUD, vida dividida no co-op, IA que mira jogadores, salvar). Um jogador 3 visível para esses laços pode quebrar a câmera, a barra de vida ou o save.
- Memória: o pacote já cabe (área `0x60`); o objeto de luta tem `0x33C0` bytes e precisa de um lugar que o jogo não reuse.
- Save state de depuração: struct nova no `mksm_rpg.cpp` precisa entrar no par `save…State`/`load…State`.

## 3. Tarefas

- [ ] **J0 Confirmar a hipótese.** Save do usuário com o Kintaro 81 encostado num inimigo e o Kung Lao como jogador 2 (`MKSM_LUTADOR=81,1`). Rodar R2 automático (como em `savestate_kintaro_perto_inimigo.bin`) e registrar `func_16D710`.
  - *Verificar:* com o Kung Lao jogador 2, `func_16D710(…, 0x1C6)` é chamada e retorna ≠ 0; com ele só na reserva, não.
  - *Pronta quando:* sabemos se o que falta é o Kung Lao existir como jogador (segue o plano) ou outra coisa (o plano para e volta ao `PLANO_PERSONAGENS.md`).

- [ ] **J1 Diferença entre os dois casos.** Com os dois saves (J0), comparar o que a tentativa lê: o objeto do jogador 2 (`0x5E9F00`), `[0x6826AC]`, tabelas por jogador (`0x62EEA8 + n*0x370`, `0x6FB158`, vagas de pedido 3/4/`0xC`), e o que `func_1EAB58`/a função do encosto consultam (contar chamadas com `calls@N`, `ARQUITETURA.md` §9).
  - *Verificar:* uma lista curta de campos que existem só com o Kung Lao jogador 2.
  - *Pronta quando:* sabemos de qual peça do "jogador" o encosto precisa (objeto, ponteiro, tabela por jogador, vaga).

- [ ] **J2 Espaço para o objeto.** Achar onde o jogo cria e zera os objetos de personagem (`0x5E3780 + i*0x33C0`) a cada sala e quantos espaços usa no máximo. Escolher: um espaço livre no fim da tabela, ou um objeto novo nos 32 MB extras (`0x2xxxxxx`) se o jogo aceitar ponteiro fora da tabela.
  - *Verificar:* em várias salas (Goro's Lair, Wu Shi, uma luta cheia), o espaço escolhido nunca é usado pelo jogo.
  - *Pronta quando:* o endereço do objeto do jogador 3 está anotado com a prova.

- [ ] **J3 Criar o objeto.** Na montagem da sala (`hookRoom`/`func_1CEE00`), depois dos jogadores 1 e 2, montar o objeto do jogador 3 com a mesma função que monta os dois (achar qual: ponto de partida `func_3025D0` e quem preenche `+0x1E0E`, `+0x68`, `+0x230`), bloco 1 (Kung Lao), escondido (fora da câmera, sem colisão, sem IA).
  - *Verificar:* o objeto existe (`+0x1E0E = 1`, `+0x230` ativo), o jogo não trava em 3 salas, a câmera, o HUD e a vida do co-op não mudam.
  - *Pronta quando:* o objeto do jogador 3 sobrevive a trocas de sala e a carregar/salvar no cartão.

- [ ] **J4 Atualizar a cada quadro.** Fazer o laço de quadro tratar o jogador 3 como os outros só onde for preciso (animações, lista de golpes), sem entrar na câmera, no HUD, na vida dividida nem no save.
  - *Verificar:* `func_16D710(…, 0x1C6)` passa a ser chamada no agarrão do Kintaro com o Kung Lao só como jogador 3 (mesmo teste do J0).
  - *Pronta quando:* o agarrão do Kung Lao engata no co-op de dois Kintaros e na Mileena + Jade, testado pelo usuário.

- [ ] **J5 Desempenho e regressão.** Medir quadros/s antes e depois (gameplay e cutscene, rotina do `PLANO_DESEMPENHO.md`), rodar `ps2x_tests`, conferir com `MKSM_JOGADOR3=0` que nada muda.
  - *Pronta quando:* sem perda de quadros/s e com os testes como antes.

- [ ] **J6 (futuro) Jogador 3 controlável.** Controle 3 (multitap), câmera para três, HUD e vida. Só depois de J0–J5 e com pedido do usuário. O mesmo caminho serve para o 4º.

## 4. Onde anotar

- Descobertas de memória e funções: neste arquivo, na tarefa.
- Threads, locks ou o caminho do quadro mudaram: `ARQUITETURA.md`, no mesmo commit.
- Endereços estáveis do jogo: `MODDING.md`.
