# Plano: ajustes dos testes de 03/12 (lutadores, golpes finais e estátuas da Warrior Shrine)

Origem: os testes do usuário em 03/12 (arquivo `testes.docx`, fora do repositório), feitos depois de **zerar o jogo com o Johnny Cage, 100%**, com a **Warrior Shrine 100%**. Este plano junta o que falhou, o que o usuário pediu e o que ficou para depois. O formato é o dos outros planos: tarefas na ordem, cada uma com o que fazer, como verificar e quando está pronta. Ao terminar uma tarefa, marque `[x]` aqui e no `ROTEIRO.md` (item A) e anote o que mediu.

## 1. Regras (as de sempre para lutadores)

- Os golpes só mudam para quem é de fora do Versus (`foraVersus`). A exceção é a A8, que mexe nos lutadores do Versus sem Multality.
- L1, L2 e R1 + R2 ficam livres (a exceção é o R1 + R2 do Kintaro 81). R1 sozinho também fica livre. X é o pulo.
- Os inimigos não mudam. O casador também roda para eles, então os enxertos são negados a quem não é jogador (`isGraft`, `ownTwin`).
- Fatality, Multality e Brutality só depois da moeda de cada uma, como no jogo.
- Lista sem laço: a guarda `listCycleEdge` continua. Toda lógica nova de lista ganha autoteste no `selfTest` do `mksm_rpg.cpp`.
- Diagnóstico temporário sai antes do commit. `ARQUITETURA.md` e `MODDING.md` são atualizados no mesmo commit quando o caminho muda ou aparece um endereço novo.

## 2. Resultado dos testes (03/12)

| # | Teste | Resultado do usuário | Vai para |
|---|---|---|---|
| 1 | Sonya com golpes do Jax | Os golpes aparecem, mas não acertam os inimigos. Faltam golpes no ar. Pedido: golpe do Jax no R1 + quadrado e o especial do Kung Lao de volta no R1 + bola | A4, A2 |
| 2 | Trocas pelo `mksm.ini` | Fica para depois | §6 |
| 3 | Ko-op Sonya + Raiden | Fica para depois | §6 |
| 4 | Fatality do jogador 2 | Fica para depois | §6 |
| 5 | Fatality sozinho (Sonya, Raiden, Noob) | O Raiden não começa o jogo (aparece outro Raiden no mapa). R1 + bola ruim no Noob Saibot. Faltam golpes no ar. Não chegou à fatality com eles | A1, A5, A2 |
| 6 | Barra enchendo | **Ok**, e a fatality saiu ("muito bom"). A arma pega com o R2 não sai da mão. A sala da fatality não precisa mais abrir sozinha | A3, A7 |
| 7 | Multality | Com o Johnny Cage as setas dão "golpe errado", porque ele não tem Multality | A8 |
| 8 | Especiais do Kung Lao nos sem golpes | O R1 + bola fica ruim em alguns. Faltam golpes no ar | A5, A2 |
| 9 | Sala que pede fatality, no Ko-op | Não precisa mais abrir sozinha | A7 |
| 10 | Partida longa com a Sonya | Trocar os golpes do Jax e manter um golpe à distância (R1 + bola do Kung Lao ou R1 + quadrado do Liu Kang) | A4, A5 |
| 11 | Fatality no Goro e no Shao Kahn | Não testado | A6 |
| 12 | Agarrão nos grandes (Kintaro e Shao Kahn) | **Ok**. Largar a arma não funciona (save `savestateshaokhansegurandoarma.bin`) | A3 |
| 13 | Agarrão que espera nos chefes | **Ok** | — |
| 14 | R1 + botão nos chefes e inimigos | **Ok**, "dá para melhorar" | A10 |
| 15 | L1 sozinho fora do FINISH HIM | **Ok** | — |
| 16 | Merc contra Mercs | Aceito sem teste | §6 |
| 17 | Agarrão correndo | **Ok** | — |
| 18 | Shao Kahn no portão do arremesso e mira do item | **Ok** | — |
| 19 | Ko-op Kintaro 81 + Kung Lao | Fica para depois | §6 |

O usuário também pediu duas coisas:
- **Pulo + bola em todos:** todos de fora do Versus que não têm golpe no ar devem ganhar o pulo + bola do Kung Lao ou do Liu Kang, porque ele passa alguns bloqueios (A2).
- **Lutas nas estátuas da Warrior Shrine (A9).**

## 3. Tarefas (na ordem)

### [x] A1 Raiden não começa o jogo

- **Feito (03/12, tarde; falta o usuário confirmar):**
  - **Causa medida:** o roteiro da cena acha o Raiden pelo bloco 72 e pega o objeto do jogador. O Raiden da história (objeto 3) nunca roda a parte dele (`+0x3224` fica −1) e fica de pé na sala.
  - **Comparação:** no jogo com o Liu Kang, o Raiden da história termina escondido (`+0x70` = 1) e na origem.
  - **Correção:** com um jogador de Raiden, o `hookFrame` deixa os outros objetos de bloco 72 assim, escondidos e na origem.
  - **Medido:** o jogo novo com o Raiden passa da cutscene e anda pela fase, sem o segundo Raiden; no Ko-op Sonya + Raiden também.
- **Sintoma (usuário):** com o Raiden escolhido, o jogo não começa e aparece outro Raiden no mapa.
- **Suspeita:** o Raiden da história (o da cutscene do Goro's Lair) é o mesmo lutador do jogador (72). Se ele usa o mesmo bloco, divide com o jogador a lista de golpes (uma por bloco, e os enxertos entram nela) e talvez o pacote. Assim, o roteiro da cena pode ficar esperando um Raiden que agora age como jogador. Nos levantamentos automáticos o Raiden chegou à sala com `MKSM_LUTADOR=72`, então falta descobrir onde trava: pela escolha no menu (L2/R2 na dificuldade), mais adiante, ou só na cutscene.
- **O que fazer:**
  1. Reproduzir com um jogo novo, escolhendo o Raiden pelo menu e também com `MKSM_LUTADOR=72` (o roteiro de teclas do `scripts/levantamento_enxertos.sh`). Tirar capturas (`PS2X_SCREENSHOT_*`) e fazer um save state na cutscene.
  2. Contar quantos objetos têm o bloco 72 (`ler_savestate.py SAVE jogadores` e `inimigos`) e ver se o Raiden da história passa pelo casador com os enxertos.
  3. Corrigir conforme a causa. Se for o casador: enxerto só para o objeto do jogador (o `hookMatch` já nega para quem não é jogador; conferir como o Raiden da história é classificado). Se for a carga: o Raiden da história com outra roupa ou outro número.
- **Como verificar:** um jogo novo com o Raiden passa da cutscene e joga a primeira sala, com um Raiden só. O levantamento dos 59 não piora.
- **Pronto quando:** o usuário começa e joga com o Raiden.

### [x] A2 Golpes no ar (pulo + quadrado, triângulo e bola)

- **Feito (03/12, tarde):**
  - **A lista do ar é a vaga 3 (`+0x0C`), e não a 12:** medido com o casador. O pulo + quadrado, bola e triângulo do Liu Kang saem dessa lista: `0xF4`, `0x108`, `0x13A`.
  - **Fora do Versus** ela é só o nó vazio.
  - **Correção:** nos de fora do Versus com essa vaga vazia, o `hookFrame` aponta a vaga para a lista do ar do Kung Lao (`klAirList`, com autoteste). Ela traz o quadrado `0x1C1`, o triângulo `0x19C`, a bola `0x1A4` e os especiais do ar em R1 + botão. A lista vem da tabela quando o Kung Lao é jogador; na reserva, é a raiz registrada + `0x2CA00`, a mesma distância dentro do pacote (as listas da reserva já têm endereços).
  - **Medido:** no Shao Kahn e no Ko-op Sonya + Raiden (Kung Lao na reserva), o pulo + botão sai com os golpes do ar do Kung Lao e as continuações.
  - **Falta:** o usuário passar um bloqueio com pulo + bola.
- **Pedido:** todos de fora do Versus que não têm golpe no ar ganham pulo + quadrado, pulo + triângulo e pulo + bola. O pulo + bola é o mais importante, porque passa alguns bloqueios; pode ser o do Kung Lao ou o do Liu Kang.
- **Ponto de partida (03/12, lido em save state):** a vaga 12 (`+0x30`) da tabela de listas (`0x5CCF88 + bloco×0x6C`) do Kung Lao tem 5 nós: quadrado `0x1DA`, triângulo `0x1E0`, bola `0x1D8`, R2 `0x1E2` e o nó vazio. No Shao Kahn (bloco 64) essa vaga é 0, como as vagas 4–8, 11, 25 e 26 (mapa no `MODDING.md` §5). Falta confirmar no jogo que é mesmo a lista do ar: um quadrado no meio do pulo do Kung Lao deve tocar a `0x1DA`.
- **O que fazer:**
  1. Confirmar a vaga no jogo, com o executável de diagnóstico e o aviso do casador.
  2. No `hookFrame`, fazer como na lista de correr: para quem é de fora do Versus e tem a vaga 12 vazia, apontar a vaga para cópias rasas da lista do ar do Kung Lao.
     - A fonte é a vaga 12 do bloco 1 quando a tabela está montada. Com ele escondido, a lista é a do pacote dele, achada pela lista em pé registrada (`donorList`).
     - O R2 fica de fora, porque o R2 é do agarrão.
     - As cópias vão numa faixa livre da RAM baixa (mapa no `ARQUITETURA.md` §1: livre depois do `0xDC000`, medido até `0xEF000`). A faixa entra no `isGraft`.
  3. Quem já tem golpe no ar próprio fica como está (levantamento: quem tem a vaga 12).
  4. Testar com o usuário qual pulo + bola passa os bloqueios. O do Liu Kang viria por doador, como jogador 4 ou 5 escondido.
- **Como verificar:**
  - O `ler_savestate.py SAVE enxertos` passa a mostrar a vaga 12.
  - O levantamento dos 59 não mostra laço.
  - No jogo, pulo + quadrado, triângulo e bola tocam as animações do Kung Lao e acertam.
- **Pronto quando:** a Sonya, o Raiden e o Noob (e os outros sem golpe no ar) atacam no ar, e o usuário passa um bloqueio com pulo + bola.

### [x] A3 Largar a arma com o R2

- **Corrigido (03/12, noite; o usuário lembrou que era o Kintaro):**
  - **Causa:** no `savestate_kintaro_espada.bin`, o R2 com a espada na mão casa o nó de arremessar da lista de segurar item do próprio Kintaro 81 (`0x95`). Só que o `hookMatch` negava todo R2 próprio dele, por causa da regra que move o golpe do R2 para R1 + R2. O mesmo valia para o R1/R2 do Ermac chefe, que também tem lista de segurar própria.
  - **Correção:** essa negação agora só vale na lista em pé (`obj+0x24C` = raiz da tabela).
  - **Medido:** pega a espada, arremessa no R2, e o R2 seguinte já pega do chão de novo.
- **Investigado antes (03/12, tarde; Shao Kahn, não reproduzido):**
  - **No save do usuário:** o R2 com o martelo na mão casa o nó de arremessar da lista de segurar item (`0x95`), parado, andando e correndo. O martelo é arremessado e acerta o Oni.
  - **Listas:** as listas de segurar item do Shao Kahn são idênticas às do Liu Kang, com os mesmos botões e as mesmas animações de R2. Não falta nenhum botão de largar.
  - **Suspeita:** pode ser a força do arremesso, porque o item cai perto (`ROTEIRO.md` R3).
  - **Pergunta para o usuário (§5):** o que acontece exatamente ao apertar o R2: nada, agarra, ou a arma cai perto?
- **Sintoma:** os de fora do Versus pegam uma arma do chão com o R2, mas não conseguem largá-la nem arremessá-la como os do Versus. Save do usuário: `portatil/MKSM-linux/savestateshaokhansegurandoarma.bin`, com o Shao Kahn segurando uma arma.
- **Ponto de partida (03/12):** as listas "segurando item" enxertadas (vagas 13 e 15–24) são iguais às do Liu Kang e já têm um nó de R2: animações `0x95`, `0xB2`, `0x9A`, `0xA6` e `0x1A`; na vaga 16 é a animação 0. Então o defeito está em outro lugar. Há três candidatos:
  - a lista que fica ativa com essa arma (`obj+0x24C`);
  - o R2 sendo pego antes por outro nó (o agarrão do R2, o agarrão que espera ou o `hookMatch`);
  - a animação do R2 não estar carregada.
- **O que fazer:**
  1. Carregar o save e apertar o R2 (`MKSM_AUTO_HOLD`). No diagnóstico do casador, ver qual nó vai para a fila.
  2. Comparar com o Liu Kang segurando a mesma arma: fazer um save desses (o `liukang_cabeca_r2.bin` é com a cabeça).
  3. Corrigir o caminho.
- **Como verificar:** no save, o R2 larga ou arremessa a arma, e depois volta a agarrar.
- **Pronto quando:** o usuário larga a arma com o Shao Kahn e com um dos sem golpes.

### [ ] A4 Sonya: golpes do Jax que não acertam e a nova divisão dos botões

- **23/12 (madrugada): os golpes do Jax acertam; feita a divisão pedida.** Medido na sala `0x61` com o jogo novo no **modo determinístico** (`MKSM_DETERMINISTICO=1`, `MKSM_RELOGIO` fixo, roteiro pelo relógio de leituras: o Oni chega igual em todas as rodadas, então só o golpe muda; sem isso cada rodada põe o Oni num lugar e a medida não vale), a Sonya anda 2,5 s para cima e aperta R1 + triângulo a cada 1,6 s:

  | R1 + triângulo | Oni no fim |
  |---|---|
  | triângulo do Jax (`GOLPE_75_R1T=74_T`, doador escondido) | 50/150 (a `0x798` tocou) |
  | triângulo da Jade (`GOLPE_75_R1T=67_T`, doador escondido) | 150/150 (a `0x70E` tocou e não acertou) |
  | o do Kung Lao (de fábrica até agora) | 125/150 |

  - **A pista da carga de modelos não se confirmou nesta sala:** com o diagnóstico nas duas funções que zeram as tabelas por índice (`func_1200A0` e `func_1CC8F0`), nenhuma foi chamada na sala `0x61`.
  - **Por que a Jade não acerta (suspeita, não medida):** os golpes de inimigo não têm tabela de acerto no registro (`+0x2C` = 0 nos dois) e acertam pelos eventos da animação, que acendem os membros que batem; o triângulo da Jade bate com a arma, um osso que o corpo da Sonya não tem, e o do Jax, com braço e perna.
  - **Quadrado na sala do tutorial de defesa:** pelo roteiro, nem o quadrado sozinho nem o R1 + quadrado soltam golpe nenhum ali (nem os do Kung Lao, de fábrica); o R1 + quadrado do Jax fica para conferir noutra sala.
  - **Mudança:** `kTrocasPadrao` da Sonya virou `{75, "R1Q", "74_O"}` e `{75, "R1T", "74_T"}` (a divisão pedida abaixo); o R1 + bola volta a ser o especial do Kung Lao (o Jax ocupa a única vaga de doador escondido da sala, então a bola de fogo do Liu Kang não cabe junto). Conferido: o Jax carrega como jogador 4, a lista em pé tem `0x799` no R1 + quadrado e `0x798` no R1 + triângulo, e o R1 + triângulo tira 100 de vida do Oni.
  - **Falta:** o usuário acertar inimigos com os dois golpes do Jax e aprovar os botões; o jogador 5 (segundo doador) continua travando a carga da sala.
  - **23/12, tarde (teste do usuário com a Sonya):** "o R1 bolinha do Kung Lao tá bugado nela", "os especiais estão dando um pouquinho dano", "os golpes especiais do Jax estão sem som", "os golpes no ar estão dando só o primeiro hit" (e, no Kleber, os golpes do Liu Kang sem som).
    - **R1 + bola = quadrado do Jax** (`{75, "R1O", "74_Q"}`); o L2 + quadrado continua com o mesmo golpe. Medido: tira 30 de cada um dos dois Onis que pega.
    - **Dano:** medido num Oni (150 de vida), um golpe de cada: triângulo do Jax 10, bola 9, quadrado 20 em cada Oni, contra 25 do R1 + triângulo e 15 do R1 + bola do próprio Kung Lao. Os golpes do Jax foram feitos para bater no jogador, como os dos chefes jogáveis; agora todo golpe emprestado de um lutador de fora do Versus (dono da animação, registro +0x11) bate 1,5× na história, com ou sem RPG (`hookDamage`): 15, 14 e 30. Os do Kung Lao e do Liu Kang emprestados ficam como estão (quadrado do Kung Lao na Sonya: 5, igual).
    - **Golpe no ar só com o primeiro acerto: corrigido.** Medido: o Kung Lao, pulando e apertando quadrado perto do Oni, dá 3 golpes no ar (o acerto o joga para cima e, no alto, a janela de combo agenda o próximo); a Sonya dava 1 e caía. Os eventos de cada animação (janelas de combo, efeitos) são lidos na tabela de quem joga (`obj+0x258`), nas posições do dono da animação: com os golpes do Kung Lao ela lia lixo na tabela dela. Agora, durante essas leituras (`func_2E1150` e `func_2E6198`), a tabela é a do dono (`ARQUITETURA.md`, "Eventos de golpe emprestado"). Medido depois: a Sonya dá os 3 golpes no ar, como o Kung Lao; o agarrão do Kintaro 81 (tentativa dele e arremesso do Kung Lao) sai igual ao de antes; Ko-op online de duas Sonyas sem dessincronia.
    - **Som dos especiais do Jax (em aberto):** as animações do Jax não têm evento nenhum (registro +0x2E = 0), então o som dos golpes dele, quando ele joga como inimigo, sai por outro caminho, que não acontece quando o golpe é emprestado. Falta achar esse caminho para tocar o som junto do golpe.
    - **Kleber sem o som dos golpes do Liu Kang (em aberto):** não reproduzido. Na sala `0x62`, jogo novo, o Liu Kang e o Kleber têm a mesma tabela de eventos, os mesmos pedidos de som por quadro e o chip de som começa as mesmas vozes (22 amostras, ~150 vozes em 40 s), com o pacote do Kleber na área extra de memória ou na normal. Falta um save state do usuário onde o som falta.
  - **L2 + quadrado = quadrado do Jax (pedido do usuário, 23/12, manhã: o golpe dele que sobrava):** `{75, "L2Q", "74_Q"}` em `kTrocasPadrao`. O `GOLPE_*` passou a aceitar `L2` no botão de quem recebe; como no `golpe_l2q` do lutador novo, com o L2 segurado o botão casa o golpe comum e o `hookMatch` põe o nó do doador na fila. Medido na sala `0x62` (save state com a Sonya parada; ela corre até os Onis e aperta L2 + quadrado a cada 1,2 s): sai a `0x797`, e dois Onis terminam com 70 e 90 de vida (outra rodada: 70 e 110); sem atacar, os dois ficam em 150. Quadrado, triângulo e bola continuam os do Kung Lao (`0x1A7`, `0x193`, `0x19E`) e os R1 + quadrado/triângulo, os do Jax (`0x799`, `0x798`).
  - **Golpes próprios da Sonya (pergunta do usuário, 23/12, manhã): não existem, e os do Jax ficam.** O arquivo de animações dela (`…nim.rtt`, entrada 6674 do WAD, 14 KB) tem só duas, como a faixa de números dela (`0x79C`–`0x79D`): `0x79C`, de pé (a parada), e `0x79D`, ajoelhada com a mão no chão (100 quadros, pose de cena; vista pondo-a como espera, `0x4E8388`, num save state). O do Jax tem 8 animações (83 KB), e a linha dele em `0x4D5E2C` tem o `.bin` e o `_sf.dat` que a dela não tem. Na tabela por ação (`0x62EEA8 + 75×0x370`) só a `0x79C` aparece. A Sonya não luta em nenhum lugar do jogo original.

- **Pista nova (03/12, noite, 5; achada no carregador de modelos das estátuas, ainda não testada):** ao trocar o modelo da vaga N da lista de modelos da fase, o carregador (`func_30B418`) também chama `func_1200A0(N + 2)` e `func_1CC8F0(N + 2)`, isto é, limpa o **índice de jogador N + 2**. As vagas 0–2 são os índices 2–4, os mesmos dos jogadores escondidos: a reserva do Kung Lao (jogador 3, índice 2) e os doadores do `GOLPE_*` (jogadores 4 e 5, índices 3 e 4). Isso combina com dois defeitos sem causa achada: o jogador 5 que trava a carga da sala (índice 4 = vaga 2) e o golpe de inimigo emprestado que não acerta (o doador fica no índice 3, o da vaga 1, que a sala ocupa com um inimigo dela).
  - **Como testar:** numa sala com inimigos carregados pelo `modelstream`, olhar se o registro do doador (vaga `0x6FB148 + 3×8`, as tabelas por índice) muda quando a sala carrega a vaga 1. A Warrior Shrine serve se houver um save com um lutador de fora do Versus e as estátuas ativas: num jogo novo começado na sala (`MKSM_SALA=0x6C`), a história ainda não ligou as estátuas.

- **Feito em parte (03/12, tarde).** Medido na sala `0x61` (jogo novo com `MKSM_SALA=0x61`, um Oni de 150 de vida):
  - **O que acerta e o que não acerta, na Sonya:**

    | Golpe emprestado | Vida do Oni depois |
    |---|---|
    | Quadrado do Kung Lao | 70 e 59 |
    | Triângulo do Jax | 150 (não acerta) |
    | Triângulo do próprio Oni, carregado do jeito normal | 120 |
    | Triângulo da Jade, carregada como jogador 4 escondido | 150 (não acerta; a Jade jogando acerta) |
    | Bola de fogo do Liu Kang, carregado como jogador 4 | 70 e 105 (acerta) |

  - **Conclusão:** golpe de inimigo (animação com dono que não é do Versus) emprestado de quem foi carregado escondido aparece, mas não acerta. Golpe de lutador do Versus emprestado acerta, porque o registro dele traz os dados de acerto (`+0x2C`, `+0x66`).
  - **Descartado:** não é o byte `+0x4A` (10 no triângulo do Oni, 0 no Jax; gravar 10 não resolveu) nem a primeira palavra da vaga `0x6FB148 + índice×8`.
  - **Mudanças:**
    - A troca de fábrica da Sonya virou R1 + quadrado = bola de fogo do Liu Kang (golpe à distância). R1 + triângulo e R1 + bola voltaram a ser os do Kung Lao.
    - Um doador por sala: com o segundo (jogador 5) a carga da sala trava na tela de LOADING (Jade + Jax e Liu Kang + Jax).
    - As trocas `GOLPE_*` passaram a valer também na Mileena, na Jade, no Ermac chefe e no Kintaro 81. O plano das cópias não passava por eles; agora o `hookMatch` põe o nó do doador na fila (medido: R1 + triângulo da Jade = triângulo do Oni, que acerta).
  - **Pistas de 03/12 (noite):**
    - **Registro (`func_3205E0(índice, pacote)`):** registra os registros das animações do bloco (`func_2B18F8`) e grava a primeira palavra da vaga `0x6FB148 + índice×8` (o primeiro registro). Grava também `obj+0x258` (seção do pacote + 8, que o `hookRegAnims` desfaz ao devolver o objeto do jogador escondido) e `0x6FB1B8 + bloco×4`, e chama a `func_2A4448(índice, outra seção)`.
    - **Leitura (`func_2E1150(obj)`):** usa o `+0x2C` (início) e o `+0x2E` (quantidade) do registro da animação atual como índices na tabela do `obj+0x258` de quem bate (passo `0x12`). No Kung Lao isso é `0x0127` e 22; nas animações de inimigo (Oni, Jax) é 0, então elas acertam por outro caminho, que falta achar.
    - **Próximo passo:** um diagnóstico na `func_2FEDB8` para ver de onde vem o acerto do triângulo do Oni na Sonya.
  - **Falta:** achar o que o carregamento escondido não monta para os golpes de inimigo e liberar o jogador 5. Com isso, o Jax volta a ser possível.
- **Sintoma:** os golpes do Jax tocam no corpo da Sonya, mas não acertam os inimigos. O Jax é o doador, carregado como jogador 4 escondido. Os golpes do Kung Lao acertam: a barra encheu com eles no teste 6.
- **Suspeitas, em ordem:**
  1. O registro das animações de quem é carregado escondido como jogador 4 ou 5 deixa os dados de acerto presos a outro objeto, ou sem eles. O `hookRegAnims` empresta o objeto `0x5E6B40 + índice×0x33C0`, que nos índices 3 e 4 é um objeto de inimigo.
  2. Os eventos de acerto do Jax citam ossos que o corpo da Sonya não tem.
  - **Teste que separa as duas:** no Ko-op Sonya + Raiden, o Kung Lao fica na reserva, também carregado escondido. Se os golpes do Kung Lao não acertarem ali, a causa é a 1.
- **Nova divisão dos botões (pedido do usuário):**
  - R1 + quadrado: golpe do Jax.
  - R1 + triângulo: golpe do Jax.
  - R1 + bola: volta a ser o especial do Kung Lao, um golpe à distância que vai fazer falta mais adiante.
  - Em `kTrocasPadrao` isso fica `{75, "R1Q", "74_O"}` e `{75, "R1T", "74_T"}`; o R1 + bola sai das trocas.
  - Atualizar o README, o `jogar.sh` e o `PLANO_PERSONAGENS.md`.
- **Como verificar:** com um inimigo perto, os golpes do Jax tiram vida. O `MKSM_LUTADOR` não vale num save com inimigos, então é preciso um save da Sonya numa sala com inimigos. O `ler_savestate.py SAVE enxertos` mostra as trocas novas.
- **Pronto quando:** o usuário acerta inimigos com os golpes do Jax e aprova os botões.

### [x] A5 Golpe à distância e o R1 + bola nos corpos em que fica ruim

- **Feito (03/12, noite; sugestão do usuário: "o que for mais fácil"):**
  - **Os 12 sem golpes:** troca de fábrica (`kTrocasPadrao`) que põe no R1 + bola a bola de fogo do Liu Kang, no lugar do giro do Kung Lao. Valem os 12: Noob 53, Smoke 70, Raiden 72, Kabal 73, Sonya 75, Shang Tsung 63, Ermac 85, os dois monges 76 e 77, e os cortados 5, 6 e 23.
  - **R1 + quadrado e R1 + triângulo** continuam os do Kung Lao.
  - **Medido** no Ko-op Sonya + Kung Lao: o primeiro emprestado da Sonya é a `0x141` no R1 + bola. A bola de fogo emprestada acerta o Oni (A4).
  - **Os de golpes próprios sem golpe à distância** podem receber a bola de fogo pelo `mksm.ini` (`GOLPE_<n>_R1Q=0_R1Q`, um doador por sala).
- **Pedido:**
  - O R1 + bola do Kung Lao fica "meio bugado" em alguns corpos, como o do Noob Saibot.
  - Os de fora do Versus precisam de um golpe à distância mais adiante: o R1 + bola do Kung Lao ou o R1 + quadrado do Liu Kang.
- **O que fazer:**
  1. Fazer um levantamento com capturas do R1 + quadrado, triângulo e bola nos 12 sem golpes. O roteiro é o das capturas de 02/12: `MKSM_PAD_CLOCK=reads`, recortando a imagem perto do lutador, porque a câmera da sala fica longe.
  2. Nos que ficarem ruins, trocar de fábrica (`kTrocasPadrao`) pelo R1 + quadrado do Liu Kang, que vem como doador (jogador 4 ou 5). Depende da A4 se o defeito dela for do registro escondido.
  3. Ver quais dos lutadores de fora do Versus com golpes próprios não têm nenhum golpe à distância e dar um numa vaga livre de R1 + botão.
- **Como verificar:** capturas antes e depois; o golpe à distância acerta um inimigo longe.
- **Pronto quando:** o usuário aprova o R1 + bola (ou o substituto) em cada um, e todos de fora do Versus têm um golpe à distância.

### [x] A6 Fatality no Goro, no Shao Kahn e nos grandes

- **Fechada pelo critério do usuário (03/12, noite):** "se eles fizerem a animação do L1 certinho com a barra cheia, já era, tá finalizado".
  - **Shao Kahn:** o L1 é aceito, toca a `0x29`, entra a pose `0x1EF` e aparece o painel de setas (medido em 01/12).
  - **Goro:** o L1 toca a `0x29`.
  - **Portão:** a sala da fatality continua abrindo sozinha para os dois (A7).
  - **Fica para o futuro:** a fatality completa no Goro, com o inimigo encostado.
- **03/12, tarde: ferramentas feitas, teste em aberto.**
  - **Ferramentas:**
    - `scripts/teste_fatality.sh`: copia o save, grava nível, moedas e barra, faz várias tentativas de L1 e setas e mostra barra, EXP e vida dos inimigos.
    - `MKSM_SALA`: jogo novo direto numa sala, junto com o `MKSM_LUTADOR`.
  - **Salas da tentativa:**
    - A `0x61` é o tutorial de defesa: o L1 sai (`0x29`), mas o Oni de tutorial não abre o FINISH HIM, nem com a Sonya.
    - Na `0x62`, os três Onis ficam a mais de 4000 unidades e não chegaram em 50 s.
  - **Próximo passo:** andar até eles com teclas automáticas antes do L1, ou achar uma sala com inimigo perto.
- **Estado:**
  - No Goro 47 o L1 é aceito e toca a `0x29`, mas em seis tentativas a `0x29` não encostou no Oni.
  - No Shao Kahn, os Onis do save o agarravam o tempo todo.
  - No Kintaro 81, as 9 fatalities tocam, mas algumas deixam o Oni caído, e a Multality não mata ninguém.
- **O que fazer:**
  1. Criar `scripts/teste_fatality.sh` no repositório. Ele copia um save e grava nele o nível da fatality, os bits das moedas e a barra (`save+0x4BE0`, `+0x4BE4` e `+0x4BB8`, mais `+0x60` para o jogador 2). Depois roda o jogo com `MKSM_AUTO_HOLD` e capturas e confere a barra, a EXP (`save+0x4BA4`) e os inimigos vivos. A base é o `rodar_fat.sh` de 02/12, que ficou só na pasta temporária.
  2. Pôr o inimigo bem na frente andando até ele com teclas automáticas, sem mover ninguém por código (armadilha do `ARQUITETURA.md` §6: gravar a posição estraga os testes de acerto), e ver se a `0x29` do Goro acerta. Se o problema for a distância do corpo grande, procurar o alcance na checagem do alvo (`func_121B28` e o que a `0x29` usa).
  3. Repetir no Shao Kahn e nos dois Kintaros.
- **Atenção:** os saves com Onis são instáveis. Na maioria das rodadas, um Oni agarra o jogador logo depois de carregar. Repita, ou aperte o L1 várias vezes na mesma rodada: depois de uma fatality a barra zera e o L1 seguinte não abre outra.
- **Como verificar:** FINISH HIM, fatality, inimigo morto e +550 de EXP nos três.
- **Pronto quando:** o Goro e o Shao Kahn fazem fatality. Se não der, fica escrito por quê, com a lista de quem não consegue, que a A7 usa.

### [x] A7 Sala da fatality sem abertura automática

- **Feito (03/12, tarde; falta o usuário passar a sala):** na sala da fatality (categoria `0x4AD58C` até 1), o `semFatality` não responde mais "sim" quando um jogador de fora do Versus consegue fazer a fatality emprestada, depois da moeda dela (`save+0x4BE0` ≥ 1). Continuam abrindo sozinhos os Goros (47, 57) e o Shao Kahn (64), até a A6, e as salas da Multality e da Brutality.
- **Pedido:** como os de fora do Versus já fazem fatality, a sala da história que pede fatality não precisa mais abrir sozinha, nem sozinho nem no Ko-op.
- **Como é hoje:** os comandos de roteiro `isfatalityfull` (`0x128678`), `fatality` (`0x128630`) e `fatalityover` (`0x1285C8`) respondem "sim" quando ninguém na partida é monge nem do Versus (`semFatality` no `mksm_rpg.cpp`).
- **Cuidados:**
  - A abertura automática só pode sair para quem consegue fazer a fatality: quem tem o gerente emprestado (o Kung Lao fora da partida) e cujo corpo acerta. A lista vem da A6; hoje o Goro não chega ao FINISH HIM.
  - No Ko-op de alguém de fora do Versus com o Kung Lao, quem faz é o Kung Lao.
  - As salas da Multality e da Brutality ficam como estão: o usuário não pediu, e o Kintaro não mata com a Multality.
- **O que fazer:**
  - Mudar a condição do `semFatality`, só na sala da fatality (categoria 1), para "ninguém na partida consegue fazer a fatality".
  - Saves da sala: `capturas/savestates/sala_fatality_2111.bin` (Liu Kang + Shao Kahn) e um novo com a Sonya.
- **Como verificar:** na sala, com a Sonya, o portão só abre depois da fatality. Com quem não consegue (o Goro, se a A6 não resolver), ele continua abrindo sozinho.
- **Pronto quando:** o usuário passa a sala fazendo a fatality com um lutador de fora do Versus.

### [x] A8 Multality (e Brutality) para quem é do Versus e não tem

- **Feito (03/12, tarde):**
  - **Quem não tem:** sem tipo 2 nem 3 nos gerentes ficam o Baraka (83), o Reptile (84), a Kitana (89) e o Johnny Cage (90).
  - **Por que a cópia funciona:** nas entradas de Multality e Brutality do Kung Lao, o golpe de quem bate (`+8`: `0x1F4`, `0x1F6`, `0x20D`) é uma animação normal dele, sem a carga sob demanda das fatalities (`+0x18` = 0).
  - **Correção:** o `lendKungLaoFinishers` copia essas três entradas para o fim do gerente desses quatro, enquanto as animações do Kung Lao estiverem registradas, e tira quando não estiverem.
  - **Medido** em `johnny_multality_cheia.bin`, três vezes: L1, ↑→↓←△, a Multality do Kung Lao no corpo do Johnny, "MULTALITY", barra de 800 a 0 e EXP de 3380 a 4380.
- **Sintoma:** com o Johnny Cage, as setas da Multality dão "golpe errado". Ele não tem entrada de Multality: são 14 entradas, 11 fatalities comuns e 3 próprias, nenhuma de categoria 2 (`PLANO_PERSONAGENS.md`, "Multality do Johnny Cage").
- **O que fazer:**
  1. Listar nos 8 gerentes (`0x5BB2B8 + k×0x610`) quem não tem categoria 2 (Multality) ou 3 (Brutality).
  2. Para esses, acrescentar entradas copiadas das do Kung Lao, com as setas e a animação dele: `0x43B`/`0x43C` para a Multality e `0x43D` para a Brutality. O Kung Lao está carregado como jogador 2 escondido no single, e na reserva no Ko-op.
  3. Conferir que o truque da sala da Multality não briga com a entrada nova. O truque é o `multalityLocked`: a primeira fatality vira categoria 2 quando não existe uma.
- **Como verificar:**
  - Johnny Cage, depois da moeda da Multality e com a barra em 800: L1, ↑→↓←△, "MULTALITY" e inimigos mortos.
  - O mesmo com a Brutality, depois da moeda dela.
- **Pronto quando:** o usuário faz a Multality com o Johnny Cage.

### [x] A9 Estátuas da Warrior Shrine (extra pedido pelo usuário)

- **Feito (03/12, noite; pedido do usuário: "de todos que dá; a do Liu Kang solta um Shao Kahn inimigo"):**
  - **Lutas nas estátuas:** falar 3 vezes com uma estátua solta um chefe. Liu Kang → Shao Kahn (64), Goro → Goro (47), Kano → Kano (54), Johnny Cage → Johnny Cage Boss (71). Raiden e Sonya não existem como inimigo (depois, a do Raiden passou a soltar Johnny Cage, Jax e Sub-Zero e a da Sonya três Sub-Zeros: abaixo).
    - O gancho no `messagetext` (`func_180810`) conta as mensagens de cada estátua (texto `0x76`–`0x79`).
    - Na 3ª, o modelo do chefe vai para a fila do `modelstream` (`0x6F8398`) e o lutador da definição de aparecimento 15 (a do Ermac) é trocado.
    - 5 s depois, fora da trava do `hookFrame`, o gatilho 3 (`_d_ermac`, o que o roteiro liga antes do `callspawn 15`) é desligado e ligado de novo, e entra o aparecimento (`func_3272F8(0x6FB570, 15, -1, 0)`).
    - Quando o chefe some, a definição volta ao Ermac.
  - **Estátuas depois da luta do Ermac:** ao entrar na sala, as 12 ações `(d)_d_stat*`/`(d)_d_*r2` passam a ligar em vez de desligar, e os gatilhos delas são ligados de novo. Assim respondem também num save feito depois da luta.
  - **Estado:** na RAM em `0xDD800` ("MKST").
  - **Medido:**
    - No save da estátua do Liu Kang, três interações → o Shao Kahn aparece e luta (1300 de vida).
    - O segredo do Ermac continua igual: o Ermac aparece, a definição 15 fica nele, e os gatilhos das estátuas continuam ligados depois.
    - No save de logo depois da luta do Ermac, as estátuas voltam a responder.
- **Limite:** na mesma visita, logo depois da luta do Ermac, o chefe da estátua não aparece. O Ermac e o Stone Johnny Cage mortos ficam em objetos escondidos e a definição não acha onde pôr o novo; nem o `despchartype` nem o `despawnall` liberam. Saindo e voltando, a sala é montada de novo. O Kano foi testado em jogo (aparece e luta); o Johnny Cage Boss apareceu na estátua do Raiden; o Goro trava (ver "noite, 5").
- **Feito (03/12, noite, 4; pedidos do usuário: "falar 3x com o Raiden: Johnny Cage, Jax e Sub-Zero como inimigos", "trocar a terceira frase que aparece quando libera a luta" e "falar 3x com o Sub-Zero e aparecer 3 Sub-Zero"):**
  - **Raiden → Johnny Cage Boss (71), Jax (74) e Sub-Zero Boss (69) juntos; Sonya → três Sub-Zero Boss.** A Warrior Shrine não tem estátua do Sub-Zero: os três ficaram na da Sonya, a única sem luta.
    - Cada chefe é um ponto de aparecimento da definição 15 (`+0x18 + n×0x78`: `+0` lutador, `+0x18`/`+0x1C`/`+0x20` posição X/Y/Z inteira, Y é a altura; `+0xAB8` = quantos pontos, 16 bits). Os a mais são cópias do 1º, 200 para um lado ou o outro.
    - A fila do `modelstream` (`0x6F8398`) guarda `{vaga, lutador}`. O carregador (`func_30B418`) tira o modelo daquela vaga da lista de modelos da fase (`0x64E958`, `+0x24` → vagas de 20 bytes, `+4` o lutador), some com os objetos do lutador tirado e põe o novo. Com tudo na vaga 0 (como antes), o 2º modelo tirava o 1º: Johnny Cage + Sub-Zero não traziam ninguém; três Sub-Zeros traziam os três.
    - Agora cada lutador diferente vai numa vaga: 0 Ermac, 1 Stone Johnny Cage, 2 Order of Light Monk, que não ficam em campo na sala. Quando os chefes somem, os modelos originais voltam. A luta secreta do Ermac carrega o modelo dele sozinha (`ermac_load`); a volta importa pelas vagas 1 e 2.
    - **Onde falar com a Sonya:** em cima do bloco de pedra ao lado da estátua (Y negativo é para cima: o chão é −1011 e o jogador fica em −1848 em cima da pedra, em (6582, −1848, 34343)). O gatilho dela (objeto do gatilho: centro `+4`/`+8`/`+0xC`, raio `+0x10` = 740; o índice é o 3º valor do `activatetrigger`, `{liga, hash, índice, …}`) fica no alto, como o do Ermac. Do chão, na frente da pedra, não alcança (testado: mudar o gatilho de lugar fazia a estátua parar de responder em cima da pedra, e foi desfeito).
  - **Frase da 3ª conversa:** a mensagem que solta a luta mostra uma frase de luta no lugar do texto da estátua (a do Raiden: "Thunder roars over the shrine! Johnny Cage, Jax and Sub-Zero answer the call!").
    - A tabela de textos é `[0x5E3768]` (`0xC36B00`, um ponteiro por texto; `\n` quebra a linha). A entrada aponta para a frase (RAM `0xDDB00`) até a próxima mensagem de estátua.
    - No `mksm.ini`, `FRASE_LIU`, `FRASE_GORO`, `FRASE_KANO`, `FRASE_CAGE`, `FRASE_RAIDEN` e `FRASE_SONYA` trocam a frase: `\n` escrito quebra a linha, acento sai (a fonte do jogo não tem) e `0` deixa o texto do jogo.
    - **Armadilha:** o jogo chama o `messagetext` toda hora com o texto `0x44`. Devolver o texto original em toda chamada desfazia a troca antes de a caixa aparecer.
  - **Estado:** `0xDD800` agora é "MKS2" (layout no comentário do `mksm_rpg.cpp`). Um save state com o "MKST" antigo recomeça o estado.
  - **Medido (saves da Warrior Shrine, com o jogador levado até a estátua):**
    - Raiden: a 3ª mensagem mostra a frase, e os três aparecem juntos, vão até o jogador e lutam (ele perdeu vida).
    - Sonya (do lugar do gatilho dela, ao lado da estátua): a frase dela e três Sub-Zeros.
    - Com a vida dos chefes zerada por um diagnóstico, a definição 15 volta ao Ermac, as vagas voltam a Ermac, Stone Johnny Cage e monge, e os chefes mortos somem.
- **Feito (03/12, noite, 5; pedidos do usuário: "na Sonya quero 3 Jax em vez de 3 Sub-Zero", "no do Goro coloca 3 Goros", frase do Raiden "Raiden sends Earthrealm warriors for you" e "em todas uma frase mencionando Lagando", menos na do Ermac):**
  - **Sonya → três Jax; Goro → três Shokan** (o 31, guerreiro cortado da raça do Goro, de quatro braços, que funciona como inimigo).
    - **O Goro não cabe na Warrior Shrine:** cada lutador ocupa unidades de modelo (tabela `0x4D698C + lutador×48`, `+0`: os Goros 47 e 57 ocupam 2, os outros 1). A `func_309DE8` procura unidades seguidas livres em passos do tamanho do lutador (para o Goro, as unidades 0–1 ou 2–3). Livre é status `+0x10 & 6 == 4` na unidade (`[0x64E958 + 0x1C] + k×20`; `func_20E9B0`). Na sala só as unidades 0 a 2 servem (Ermac, Stone Johnny Cage, monge; a 3 tem status 0), e o carregador só solta a da vaga pedida: a busca volta "4" (nenhuma) e a carga espera para sempre num sinal (`0x426DF0` → `func_41EE80`). **O jogo travava** na 3ª conversa com a estátua do Goro (já na versão anterior, que punha um Goro só). Agora, um chefe de mais de uma unidade não solta luta (aviso `[rpg] estátua sem luta`).
    - Para caber, seria preciso marcar a unidade do Ermac como livre e arrumar as listas depois (o modelo dele seria sobrescrito); arriscado demais para a luta secreta do Ermac.
    - O Kintaro 58 (uma unidade) aparece, mas o jogo trava logo depois (quadros iguais até o fim). O Oni Warlord (36) também cabe; ficou o Shokan, mais parecido com o Goro.
  - **Frases com Lagando** (a primeira frase de cada uma ficou): "Lagando sends Shao Kahn / three Shokan warriors / Kano / Johnny Cage / three Jax to defend the shrine!" e, no Raiden, "Raiden and Lagando send Earthrealm warriors for you!". As do Ermac não mudam.
  - **Os chefes nascem em volta do jogador** (300 para cada lado e 300 à frente), não no ponto do Ermac: aquele fica no alto, no tablado da estátua dele, do outro lado da sala, e os Shokan não desciam de lá (um ficava parado e outro sumia).
  - **A definição tem de ser a 15:** uma cópia dela na 17 (vazia) não traz ninguém; o roteiro liga o aparecimento da 15 ao gatilho 3.
  - **Medido:** Raiden, Sonya (três Jax, com o jogador em cima da pedra), Goro (três Shokan) e Kano: todos aparecem e lutam; a estátua do Goro com o Goro de verdade travava (agora sem luta, com o aviso). Os três Jax se acertam entre si com os projéteis quando o jogador está fora de alcance (fogo amigo do jogo).
  - **Resolvido (06/12, save do usuário em frente ao Goro):** depois da luta secreta do Ermac (nessa visita ou em qualquer outra), a entrada do gatilho 3 (`[0x525260] + 3×0x110`) guarda em `+0x10` quando ele disparou (`-1` = nunca); ligar de novo não dispara outra vez, e nenhuma estátua soltava inimigo, nem saindo e voltando. Agora o `+0x10` volta a `-1` antes de ligar o gatilho. Medido: três Shokan no save do usuário e o Shao Kahn no save de logo depois da luta do Ermac.
  - **Câmera depois da vitória (06/12, save do usuário com o Shokan quase morto):** a câmera de luta ficava presa perto do jogador. Um segundo depois de não sobrar chefe, o gatilho 3 é desligado e a câmera 0x40 da lista de câmeras (`[0x4B2180]`, `+284` primeiro número, `+28 + i×4` objetos, `+652` = ligada) recebe 0, como a ação `fightcam_off` do roteiro (comando `cameraoffon`, `func_161550`, valores `{0x40, 0}`). Chamar a `func_161550` de fora não serve: ela cede no meio. Medido: a câmera volta à da sala depois de matar o Shokan.
  - **Limite que havia:** logo depois da luta do Ermac, na mesma visita, a frase aparece mas o chefe não (testado de novo em 03/12, noite: os mortos da luta do Ermac seguem nos objetos escondidos); saindo e voltando, funciona.
- **Estátuas mais difíceis (06/12, pedido do usuário):** Liu Kang → três Shao Kahn; Johnny Cage → Johnny Cage Boss (71) e Stone Johnny Cage (86) juntos (o 86 já está na vaga 1 da sala: o carregador acha e não troca; medido, os dois lutam); Kano → três Banshee e três Green Tarkata (até 6 chefes por estátua, 6 pontos de aparecimento em volta do jogador); o Shokan (31) causa 2× de dano no jogador, com ou sem RPG (`hookDamage`: atacante = `obj+0x210` de um objeto de bloco 31). Medido no save do usuário: os 3 Shao Kahn e os 6 da estátua do Kano aparecem e lutam; com o Shokan o jogador perdeu 150 de vida contra 52 sem o bônus no mesmo tempo.
- **Inimigos cortados como chefes de estátua (teste do usuário, 06/12; candidatos para as estátuas):**
  - **Funcionam:** Banshee (2), Ninja Wraith (20), Chan Chan (24, engraçado, ok), Green Tarkata (28), Shokan (31, já na estátua do Goro).
  - **Mais ou menos:** Nagiri Swamp (34): luta, mas a IA tem dificuldade de acertar.
  - **Não servem:** Cannon Demon (3), Armor Lion (5), Ninja (6, de terno), Female Ninja (7, só pula), Plains Snake (21, buga e cai), Shiva (23, parada), Turban Guard (25, bugado), 33 ("Oni de fogo", bugado), 37 ("Oni de chifre"), Spirit Mask Basic (39), Snake Boss Rider (49).
  - **Também não servem:** Tiger Boss (51), Ice Boss (60), Wind Boss (61, nem aparece e trava o jogo: não usar), Tarkata Grunt (87).
- **O "comando secreto" do Ermac:** no roteiro não há código de botão; é só falar três vezes com a estátua dele, fechando a mensagem entre uma e outra. A sequência da luta também chama `spawnunlocknum 16` (um desbloqueio).

- **Barreira achada (03/12, noite):** o Liu Kang (e o Kung Lao) nunca aparecem como inimigo no jogo, então não há IA de inimigo para eles. As versões Boss existem só para o Scorpion, Baraka, Reptile, Kitana, Sub-Zero e Johnny Cage. A luta da estátua do Ermac usa o Ermac de verdade, que tem IA.
  - **Uma luta contra um "Liu Kang forte"** exigiria criar a IA dele, o que está fora de alcance.
  - **Caminho possível:** fazer as estátuas dos lutadores que têm versão Boss (Johnny Cage, Kitana, Scorpion, Sub-Zero, Baraka, Reptile) soltarem essa versão, mais forte. É preciso entender o formato do roteiro (abaixo) e montar a sequência com o modelo e o inimigo dela.
  - **Decisão do usuário (§5):** aceitar outro lutador na estátua do Liu Kang, ou usar só as estátuas que têm versão Boss.
- **Sequência secreta do Ermac (03/12, noite; registrada com diagnóstico no `savestatewarriorshineermac.bin`):** R2 na estátua do Ermac três vezes, fechando a mensagem entre uma e outra.
  1. **1ª interação:** texto `0x7A`; liga o gatilho `0x36` (2º passo).
  2. **2ª interação:** texto `0x7B`; desliga o `0x35`, liga o `0x37` (3º passo) e desliga o `0x36`.
  3. **3ª interação:** texto `0x7C` ("a estátua começa a tremer"). Em seguida, liga o gatilho 3 e chama `callspawn 15`: aparece o Ermac, pela definição 15, cujo `+0x18` é o lutador 68. O modelo do Ermac já vem carregado com a fase. Depois desliga os gatilhos das estátuas (`0x2F`–`0x34`, `0x37`–`0x3D`; o `0x30` é a do Liu Kang, e por isso elas param de responder depois da luta) e liga os da arena.
- **Como o roteiro funciona (para mexer):**
  - **Comandos e funções que executam:**
    | Comando | Função | Descriptor |
    |---|---|---|
    | `messagetext` | `func_180810` | tabela em `0x576C40` |
    | `activatetrigger` | `func_364378` | tabela em `0x591B28` |
    | `modelstream` | `func_30C5D0` | tabela em `0x58C040` |
    | `callspawn` | `func_327DF0` | tabela em `0x58DDF8` |
  - **Registro:** cada comando tem um descritor, gravado com o nome por `func_362CE0`. A tabela de funções fica em descritor`+8`, e a 4ª entrada é a função que executa.
  - **Argumentos:** a função recebe em `a1` um objeto da ação; `a1+8` aponta para os valores na RAM do roteiro.
  - **Formato dos valores:**
    - `messagetext`: o número do texto. Estátuas: Raiden `0x75`, Sonya `0x74`, Liu Kang `0x76`, Goro `0x77`, Kano `0x78`, Johnny Cage `0x79`.
    - `activatetrigger`: liga (1) ou desliga (0), o hash do nome e o índice do gatilho.
    - `modelstream`: a vaga da lista de modelos da fase e o lutador. A fila de cargas fica em `0x6F8398` (índice de escrita, de leitura e 4 posições).
    - `callspawn`: a definição. O gerente fica em `0x6FB570`, com `0xAC0` por definição, e o `+0x18` é o lutador.
  - Na Warrior Shrine, a definição 16 é o lutador 86 (Stone Johnny Cage).
- **Tentado:** a definição 15 com o Shao Kahn (`+0x18` = `0x40`) no save do Ermac. Depois da 3ª interação, a câmera de luta abre, mas nada aparece e ela fica presa numa parede: o aparecimento não carrega o modelo de quem não veio com a fase.
- **Próximo passo:**
  1. Na 3ª interação com a estátua do Liu Kang, pedir a carga do Shao Kahn (`modelstream`, valores `0, 0x40`).
  2. Achar onde a carga dá por terminada e só então trocar a definição 15 e disparar a sequência da 3ª interação do Ermac (a lista de ações do gatilho `0x37`).
  3. Conferir se cabe na memória da fase.
  4. Fazer o mesmo para Johnny Cage Boss (71), Goro (47) e Kano (54).
  5. Para as estátuas continuarem ativas, trocar o "desliga" (0) por "liga" (1) nas ações `(d)_d_stat*` quando a fase carregar.
- **Pedido:**
  - Na estátua do Ermac, falar 3 vezes libera a luta contra o Ermac. O usuário quer o mesmo nas outras estátuas, começando pela do Liu Kang: 3 vezes liberam uma luta contra um Liu Kang forte.
  - Depois da luta com o Ermac, a estátua do Liu Kang não deixa mais interagir, e precisa deixar.
  - Se der certo, as outras estátuas do mapa.
- **Saves do usuário (`portatil/MKSM-linux/`):**
  - `savestatewarriorshineermac.bin`: antes de falar com a estátua do Ermac.
  - `savestatewarriorshineliukang.bin`: na frente da estátua do Liu Kang.
  - `savestatewarriorshineliukangdepois.bin`: depois da luta com o Ermac.
  - `savestatewarriorshinejonnycage.bin`.
- **Ponto de partida achado (03/12, tarde):** o roteiro da fase fica na RAM com nomes legíveis (save `savestatewarriorshineliukang.bin`, ~`0x194F000`–`0x1957000`):
  - os gatilhos `_d_erm01`, `_d_erm02`, `_d_ermac` e `_d_ermsecret` (`activatetrigger`), e `_d_ermac.vailab`/`_d_ermacr2.ilab`;
  - a sequência da luta: `ermac_load` (`modelstream`, carrega o modelo), `ermac_spawn` (`callspawn`), `event_126` (`gameevent`) e `fightcam_30`.

  - **Mais nomes da fase (03/12, noite):** `_d_liukang`, `_d_liur2` e `_d_statliu` (gatilhos da estátua do Liu Kang), `mtxt_liu`/`mtxt_ermac`/`mtxt_secret`/`mtxt_shrine` (textos), `secret_ermac` → `ermac_load` → `ermac_spawn` (a luta secreta), `callspawn_15` a `callspawn_33`, `statue_hide`, `statue_effect`, `act_statue_fx`, `spawnunlocknum` e `despawnall`.

  O caminho é entender esse formato de roteiro (nós com nome, ligações e argumentos; os comandos `isfatalityfull`/`fatalityover` já são enganchados) e repetir a sequência com o Liu Kang na estátua dele, com o gatilho `_d_statliu` contando as interações. É pesquisa para uma sessão inteira.
- **O que fazer (pesquisa primeiro):**
  1. Achar como o jogo conta as 3 interações e dispara a luta do Ermac: comparar a RAM entre os saves e rastrear o roteiro da fase. As variáveis do roteiro são registradas por nome, como a `inbossbattle` (`func_1D9060`, estrutura em `0x5E2980`; `PLANO_PERSONAGENS.md`, "Chefe jogável trava a fatality").
  2. Achar a marca que desliga a estátua do Liu Kang depois da luta do Ermac.
  3. Montar a luta do Liu Kang pelo mesmo caminho da do Ermac.
     - O inimigo precisa do lutador carregado: como o jogo carrega o Ermac, ou como os doadores das trocas (jogador 4 ou 5 escondido).
     - "Forte" significa vida e dano maiores, como nos chefes jogáveis (`kBossTuning`) ou no RPG.
     - Cuidado se o jogador também for o Liu Kang: é o mesmo conflito de bloco da A1.
  4. Generalizar para as outras estátuas com uma tabela (estátua → lutador → força).
- **Como verificar:** no save da estátua do Liu Kang, três interações iniciam a luta. No save "depois", a estátua volta a aceitar.
- **Pronto quando:** o usuário luta contra o Liu Kang forte na Warrior Shrine. Depois vem a tabela das outras estátuas.

### [x] A11 Finalizações para o parceiro no Ko-op com o Kung Lao (pedido do usuário, 03/12, noite)

- **Pedido:** com o Kung Lao jogando no Ko-op, o gerente de golpes finais dele fica com ele, e o parceiro de fora do Versus ficava sem fatality, Multality e Brutality. A ideia do usuário era "outro Kung Lao de reserva". Só que um segundo Kung Lao teria o mesmo bloco e cairia no mesmo gerente.
- **Feito:** o parceiro ganha o 1º gerente (o do Liu Kang, livre num Ko-op de dois com o Kung Lao), com as entradas do Kung Lao e o bloco dele.
  - O original fica guardado na RAM em `0xDD000` ("MKSG") e volta quando o caso acaba.
  - O pedido das setas e o ganho de barra valem para ele também.
- **Medido:**
  - No save do Johnny, com o gerente 0 recebendo as entradas do Kung Lao: FINISH HIM, fatality do Kung Lao, "FATALITY" e +600 de EXP. A carga sob demanda das fatalities não depende de qual gerente as guarda.
  - No Ko-op Sonya + Kung Lao: gerente 0 com o bloco 75 e as 23 entradas do Kung Lao.
- **Falta:** o usuário fazer a fatality com o parceiro num Ko-op com o Kung Lao.

### [ ] A10 R1 + botão nos chefes: o que melhorar

- O usuário achou que "funcionou, dá para melhorar". Perguntar quais golpes e o que mudar (§5). Sem resposta, não mexer.

## 4. Ordem e dependências

- **Primeiro, A1 e A3:** hoje impedem jogar direito com o Raiden e com quem pega uma arma.
- **Em seguida, A2:** o usuário pediu golpe no ar quatro vezes, e ele passa bloqueios.
- **A4 antes da A5** quando a A5 usar doador: se o defeito da A4 for o registro escondido, o Liu Kang doador também não acertaria.
- **A6 antes da A7:** a lista de quem não consegue fazer fatality decide onde o portão continua abrindo sozinho.
- **A8:** independente.
- **A9 por último:** é a maior pesquisa e é extra.
- **A10:** espera o usuário.

## 5. Perguntas para o usuário (não pare por elas)

- **A2 (fechada: a A2 foi feita):** em que fase e sala fica um bloqueio que se passa com pulo + bola, para testar?
- **A3 (fechada: a A3 foi feita):** ao apertar o R2 com a arma na mão, o que acontece: nada, agarra, ou a arma cai perto? No seu save do Shao Kahn, o R2 arremessou o martelo no Oni.
- **A4 (respondida, 23/12):** os golpes do Jax acertam (medido no modo determinístico); a Sonya ficou com os três do Jax, como o usuário pediu.
- **A9 (fechada: a A9 foi feita, 03/12):** o Liu Kang não tem IA de inimigo no jogo. Serve a estátua dele soltar outro lutador? Ou fazemos só as estátuas dos que têm versão Boss (Johnny Cage, Kitana, Scorpion, Sub-Zero, Baraka, Reptile)?
- **A10:** quais golpes de R1 + botão dos chefes melhorar, e como?

## 6. Testes que ficam com o usuário (deixados para depois em 03/12)

- Trocas pelo `mksm.ini` (`GOLPE_*`). Para desligar uma troca de fábrica, use `=0`: o valor vazio só desliga no Linux.
- Ko-op Sonya + Raiden, e fatality do jogador 2 num Ko-op de dois lutadores de fora do Versus.
- Ko-op Kintaro 81 + Kung Lao (agarrão).
- Merc contra Mercs (aceito sem teste).

## 7. Ferramentas para testar sem o usuário

- **Levantamentos e leitura de save:**
  - `scripts/levantamento_enxertos.sh`: os 59 lutadores, jogo novo até a sala.
  - `scripts/levantamento_coop.sh`: pares no Ko-op.
  - `scripts/ler_savestate.py SAVE enxertos | jogadores | inimigos | entrada BLOCO | lista BLOCO VAGA`.
- **Teclas automáticas:** `MKSM_AUTO_HOLD="tecla@início-fim,..."`.
  - Letras: `u d l r` são as direções, `q t o x` os botões, `1` L1, `2` R1, `3` L2, `4` R2, `s` Start.
  - `MKSM_PAD_CLOCK=reads` faz o tempo seguir as leituras do controle, e não o relógio.
  - `MKSM_SAVESTATE_AUTO="load@15,save@40"` carrega e salva save state sozinho.
- **Capturas:** `PS2X_SCREENSHOT_DIR`, `_EVERY`, `_FROM` e `_UNTIL`. Os três últimos contam quadros do jogo. Cada captura atrasa o jogo, mas com `MKSM_PAD_CLOCK=reads` as teclas continuam no mesmo ponto.
- **Executável de diagnóstico:**
  1. Copie o `patches/mksm_rpg.cpp` com os avisos marcados `// DIAG_TEMP` e compile só o `ps2EntryRunner` (cerca de 11 s).
  2. Guarde o executável à parte.
  3. Volte a árvore ao patch e compile de novo; confira com `cmp`.

  Para comparar com uma versão antiga, compile o `mksm_rpg.cpp` de outro commit do mesmo jeito (`git show COMMIT:patches/mksm_rpg.cpp`).
