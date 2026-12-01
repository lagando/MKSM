# Roteiro geral: o que falta e em que ordem (01/12/2026)

Este arquivo junta as prioridades de todos os planos. Os detalhes de cada tarefa ficam no plano citado; aqui fica **a ordem** e o que cada frente precisa para andar. Formato das tarefas, como nos outros planos: o que fazer, como verificar, quando está pronta. Ao terminar, marque `[x]` aqui e no plano de origem.

**Pronto de verdade** (critério do usuário, `PLANO_DESEMPENHO.md` §9, mais o que veio depois):
1. a história inteira, do começo ao Ending, sem travar, com os 4 monges e os 4 do Versus;
2. os outros lutadores zeram ao menos no Ko-op com um dos 8, e os chefes também sozinhos;
3. 60 quadros/s estáveis na máquina do usuário (i7-7700HQ + GTX 1050), no Linux e no Windows;
4. RPG balanceado pelo usuário;
5. instalação do zero pelos zips do release, sem internet, nos dois sistemas.

## 1. Agora (próxima versão, 1.5)

- [ ] **R1 Agarrão no Ko-op sem o Kung Lao jogando** — **01/12, noite:** no Ko-op com o mesmo lutador fora do Versus nos dois jogadores, a lista (uma por bloco) fechava um laço a cada quadro; corrigido (o jogador 2 usa os enxertos do 1). **01/12, tarde: corrigido no Kintaro 81 (falta o teste do usuário):** a reserva funciona; a tentativa do Kung Lao é que não acerta no corpo do 81. Ele agora usa a tentativa do golpe de segurar dele (`0x7BA`) com o arremesso em par do Kung Lao (`PLANO_JOGADOR3.md` §1b). O J0 deixa de ser necessário para o 81; o plano do jogador 3 fica para o 3º/4º jogador de verdade. (`PLANO_JOGADOR3.md`, J0–J4). O que se sabe (01/12): com o Kung Lao só na reserva, a tentativa `0x1C2` toca mas o arremesso `0x1C6` não começa. Diferença achada entre o Kung Lao de jogador 2 e o da reserva: a vaga `0x6FB148 + índice×8` (registro da primeira animação do lutador, raiz da lista) fica com o primeiro valor zerado no índice 2 (`hookRegAnims` devolve a vaga depois do registro). Preencher a vaga (`0x21E9794`, registro da `0x177` do Kung Lao na reserva) fez a tentativa durar mais, mas o arremesso ainda não começou. Rastreio de 01/12 (`PLANO_JOGADOR3.md` §1b): o arremesso depende da chave `0x18AE` ("alvo agarrado"), que só passa depois de um acerto da tentativa (`func_2FEDB8`); a `0x1C2` do Kung Lao nunca acerta no corpo do Kintaro, com ou sem a vaga. Próximo: J0 com um save do Kintaro 81 + Kung Lao jogador 2 encostado num inimigo comum (o jogo novo automático chega só à cena do Raiden, sem inimigos).
  - *Pronto quando:* o usuário agarra com o Kintaro no Ko-op de dois Kintaros e na Mileena + Jade.
- [ ] **R2 Shao Kahn no portão do arremesso** (README): conferir se o agarrão emprestado já passa o portão (no single o Kung Lao é jogador 2 de verdade). **01/12:** no corpo do Shao Kahn a tentativa do Kung Lao acerta e o arremesso em par sai (`fatality_shaokahn_inimigo.bin`, `PLANO_JOGADOR3.md` §1b); falta o usuário passar no portão. Save state no portão, se travar.
- [ ] **R3 Força do arremesso do item** (`PLANO_PERSONAGENS.md`, "Força do arremesso"): achar a física de verdade da cabeça (o objeto em `+0x40`/`+0x60` é só a cópia de desenho). Ponto de partida: `0xCA341C` e `0x77F6B0`/`0x77F6C0` apontam para o objeto; comparar com o Liu Kang (`savestateluikangjogandocabecaeminimigo.bin`) logo depois de soltar.
- [ ] **R4 The Foundry até o Ending** (usuário joga; `PLANO_DESEMPENHO.md` N14). A cada defeito: F9 (cena), F10 (captura) e F5 (save state), com o nome do arquivo na issue.
- [ ] **R5 Testes pendentes do usuário:** L1 de finalizar num chefe tonto com um lutador de fora do Versus (o nó nunca entrava até 01/12 à noite; save com o Kung Lao carregado); agarrão e item nos lutadores que ganharam isso em 01/12 à noite (Jax, Scorpion Boss, Kano, um inimigo como o Shadow Priest; Ermac chefe e Johnny Cage Boss pegando item); agarrão do Kintaro 81 (tentativa dele, arremesso do Kung Lao: encostar num inimigo e R2); agarrão correndo (correr ~1 s na direção do inimigo e R2) em qualquer lutador de fora do Versus; Shao Kahn no portão do arremesso; L1 de finalizar chefe; mira do item no Shao Kahn; R1+R2 do Kintaro 81 (golpe antigo); Mileena e Jade com o agarrão.

## 2. Logo depois

- [ ] **L1 Estátuas da moeda** (`PLANO_PERSONAGENS.md`): save do usuário no lugar; comparar o golpe de bola que quebra (Versus) com o que não quebra.
- [ ] **L2 Agarrão correndo e chefes fora do agarrão** (`PLANO_PERSONAGENS.md`). **01/12:** agarrão correndo feito no código (agarrão correndo do Kung Lao, `0x1CD`); falta o teste do usuário. Chefes fora do agarrão: não feito.
- [ ] **L3 Lutadores sem golpes** (Noob Saibot, Smoke, Raiden, Kabal, Sonya…): as tentativas de golpes emprestados de 25/11 falharam (pacote sem a lista; trocar o bloco quebra o modelo). Próxima ideia: enxertar nós com as animações do doador, como no agarrão, em vez de trocar o pacote.
- [ ] **L4 Textura parada e escurecimento** (`PLANO_CORRECOES.md` fases 4 e 5): precisam da descrição e de um save state do usuário.
- [ ] **L6 Golpes "R2 + botão" dos chefes** (`PLANO_PERSONAGENS.md`, último capítulo): com o agarrão no R2, o conjunto de especiais com R2 segurado (Goros, Kano, Shang Tsung, Inferno Scorpion, Kintaro 58, Scorpion Boss, Sub-Zero Boss) só sai para os inimigos. O usuário escolhe: (a) fica assim; (b) esses chefes sem o agarrão parado (só correndo); (c) o conjunto em "R1 + R2 + botão".
- [ ] **L5 Balanceamento do RPG** (`PLANO_RPG.md` D3): o usuário joga um RPG do começo e ajusta pelas chaves `RPG_*`.

## 3. Desempenho

- [ ] **D1 Luta contra o Sub-Zero** (`PLANO_CORRECOES.md` §6, ~35–45 quadros/s): blocos maiores no JIT da VU1 (6.2) e a decodificação do GS (6.3). Medir com `capturas/savestates/luta_subzero.bin` e `PS2X_PERF=1`.
- [ ] **D2 Windows** (`PLANO_DESEMPENHO.md` N22): engasgos com muitos inimigos (~40 quadros/s); medida com o `Jogar-medindo.bat` do usuário.
- [ ] **D3 PGO do Windows a cada versão:** o perfil do zip é de 20/11 (funciona, mas não otimiza o que mudou). `scripts/build_windows.sh` + `scripts/pgo_windows.sh` antes de montar o zip (horas, por causa do código gerado).

## 4. Distribuição e qualidade

- [ ] **Q1 Teste de instalação a cada versão:** descompactar o zip do Linux numa pasta nova, ISO em `coloque_o_jogo_aqui`, `scripts/instalar.sh` sem internet (2–4 h), `scripts/empacotar_linux.sh` e abrir o jogo. **1.4: passou em 01/12** (seção 6); falta o zip do Windows (precisa de um Windows) e repetir na 1.5.
- [ ] **Q2 Publicar sem a página do GitHub:** instalar o `gh` e o usuário faz `gh auth login` uma vez; aí o release sai com um comando (roteiro no `ESTADO.md`, "Publicar uma versão").
- [ ] **Q3 Autoteste dos enxertos de golpes:** **01/12, noite:** `scripts/levantamento_enxertos.sh` roda um jogo novo por lutador e confere na RAM laço, item, agarrão, agarrão correndo, L1 de finalizar e listas (~75 min os 59; achou o L1 de finalizar que nunca entrava e o Ermac chefe sem nada). **01/12, em parte:** guarda contra laço na lista em pé a cada quadro (`listCycleEdge`, corta e avisa) com autoteste no `selfTest`; falta o teste dos enxertos em si (não duplicar nós, respeitar vaga ocupada). um teste no `selfTest` do `mksm_rpg.cpp` (ou no `ps2x_tests`) que monta listas falsas numa RAM de mentira e confere que os enxertos não criam laço (já aconteceu: a lista da Jade, 26/11), não duplicam nós a cada quadro e respeitam a vaga ocupada.
- [ ] **Q4 Separar o `mksm_rpg.cpp`** (~1.300 linhas): os enxertos de golpes e a reserva num `mksm_lutadores.cpp`, o RPG no `mksm_rpg.cpp`. Sem mudar comportamento; os testes e um save state por lutador conferem.
- [x] **Q5 Notas da versão em inglês** no repositório: `notas/release_1.4.md` igual ao texto publicado (01/12).

## 5. Futuro (só com pedido do usuário)

- **3º e 4º jogador controláveis** (`PLANO_JOGADOR3.md` J6): multitap, câmera, HUD e vida para mais de dois.
- **Fatality para quem não tem** (só monges e Versus têm animação de fatality nos dados).
- **Inimigos mais fortes por nível no RPG** (`PLANO_RPG.md` D3, se o fim ficar fácil).

## 6. Diário deste roteiro

- **01/12 (noite):** teste de instalação do zip do Linux 1.4 numa pasta nova (`/run/media/valk/linux_arquivos/teste_release_1.4`, ISO por link simbólico, `JOBS=2`, `nice`): extraiu, usou o PS2Recomp do pacote sem internet, compilou os 13.787 passos (~3 h 40), `empacotar_linux.sh` montou `portatil/MKSM-linux` (3,6 GB) e o `jogar.sh` abriu o jogo no menu a 60 quadros/s. O LEIA-ME dos pacotes ainda dizia que fora do Versus não há defesa: corrigido nos dois scripts.
- **01/12 (tarde):** rastreio do agarrão (`PLANO_JOGADOR3.md` §1b) e da força do arremesso (`PLANO_PERSONAGENS.md`); tentativas de chegar sozinho aos Onis com o Kintaro + Kung Lao jogador 2 falharam (o roteiro do Goro's Lair só serve para o Liu Kang, `ARQUITETURA.md` §6). O save do J0 fica com o usuário.
- **01/12:** roteiro criado. Release 1.4 publicado pelo usuário (links do README entregam a 1.4). Teste de instalação do zero do zip do Linux iniciado em `/run/media/valk/linux_arquivos/teste_release_1.4` (ISO por link simbólico, `JOBS=2`).
