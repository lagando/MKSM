# Instruções para IAs neste projeto

**ShaolinMonks RPG:** recompilação estática do Mortal Kombat: Shaolin Monks (PS2, SLUS_210.87) com PS2Recomp, com modo RPG e lutadores extras.

## Leia antes de mexer

0. **[`ROTEIRO.md`](ROTEIRO.md):** as prioridades de todos os planos, em ordem (o que fazer agora e o que depende do usuário).
1. **[`ARQUITETURA.md`](ARQUITETURA.md):** threads, locks, fluxo de um quadro, tempo/vsync, armadilhas do jogo, como testar sem bootar o jogo. Comece por aqui; não redescubra o que já está escrito.
2. **[`PLANO_DESEMPENHO.md`](PLANO_DESEMPENHO.md):** o plano de execução. Leia as seções 1 a 4 (regras, mapa, rotinas com comandos prontos, armadilhas) e faça as tarefas da seção 6 **na ordem, uma por vez**, seguindo o formato de cada uma (o que fazer, como verificar, quando está pronta). Marque `[x]` e anote os números medidos na tarefa ao terminar.
3. **[`PLANO_RPG.md`](PLANO_RPG.md):** o plano do modo RPG opcional (mesmo formato: tarefas na ordem; com o modo desligado, o jogo não pode mudar).
4. **[`PLANO_PERSONAGENS.md`](PLANO_PERSONAGENS.md):** lutadores do Versus (todos liberados) e o plano para jogá-los na história.
5. **[`PLANO_AJUSTES.md`](PLANO_AJUSTES.md):** o que os testes do usuário de 03/12 pediram (Raiden, golpes no ar, largar arma, golpes do Jax na Sonya, golpe à distância, fatality no Goro e no Shao Kahn, sala da fatality, Multality do Johnny Cage, estátuas da Warrior Shrine), mesmo formato. Quase todo feito (`ROTEIRO.md`, item A).
6. **[`PLANO_CORRECOES.md`](PLANO_CORRECOES.md):** save state de depuração, trava da Wu Shi, HUD, escurecimento e a luta lenta contra o Sub-Zero (resolvidos); sobra a textura parada, que espera um save do usuário (mesmo formato).
7. **[`PLANO.md`](PLANO.md):** histórico encerrado em 13/11, com a evidência de cada correção (seção 5A = fase 3D, GS, bloom). Consulte; não é mais o plano.
8. **[`MODDING.md`](MODDING.md):** endereços e formatos do jogo.
9. **[`PLANO_JOGADOR3.md`](PLANO_JOGADOR3.md):** jogador 3 de verdade (Kung Lao escondido para o agarrão; base para 3º e 4º jogador).
11. **[`PLANO_ONLINE.md`](PLANO_ONLINE.md):** Ko-op pela internet: lockstep P2P (os dois rodam o jogo e trocam só os botões), começando por medir o determinismo (O1).
12. **[`PLANO_ARVORE.md`](PLANO_ARVORE.md):** árvore de passivas do RPG inspirada no Path of Exile (substitui os 6 atributos), habilidades únicas e dificuldade que cresce.
13. **[`PLANO_WINDOWS.md`](PLANO_WINDOWS.md):** desempenho do Windows: o que já foi feito, medidas e tarefas W1–W9 (as lutas ainda ~20% atrás do Linux).
14. **[`PLANO_KLEBER.md`](PLANO_KLEBER.md):** o Kleber, personagem 3D do usuário: primeiro o visual no corpo do Homem de Terno (ou Goro 2º, ou Kabal), depois animações e ataques novos.
15. **[`GUIA_PERSONAGEM_NOVO.md`](GUIA_PERSONAGEM_NOVO.md):** receita geral para pôr um personagem 3D novo no jogo (avaliar, preparar no Blender, WAD, texturas, modelo, animações), com comandos e armadilhas. Atualize quando um passo novo funcionar.
16. **[`PLANO_LUTADORES_NOVOS.md`](PLANO_LUTADORES_NOVOS.md):** lutadores novos em números novos (92 em diante, o objetivo é 200+), sem trocar nenhum do jogo: camada de mod do WAD e tabelas realocadas. O Kleber é o primeiro.
17. **[`PLANO_WINDOWS_ONLINE.md`](PLANO_WINDOWS_ONLINE.md):** RPG funcionando no online, conexão com um código só, firewall do Windows e o jogo liso em PC fraco. Publicado na 2.2 (28/12), medido nos dois sistemas; falta testar com um amigo (M12; `ROTEIRO.md`, item M).
10. **[`ESTADO.md`](ESTADO.md):** resumo do estado, o mais novo no topo. Notas da próxima versão em [`notas/`](notas/).

**Mantenha o `ARQUITETURA.md` atualizado:** se você mudar threads, locks, o caminho de um quadro, interfaces ou descobrir uma armadilha nova, atualize a seção certa no mesmo commit.

## Regras

- **Commits e PRs:** só o usuário é autor. Nunca adicione `Co-Authored-By`, "Generated with Claude Code" ou qualquer atribuição a IA.
- **Push:** só quando o usuário pedir, e direto no `main` (`git push origin HEAD:main`), sem pull request; o branch de trabalho acompanha.
- **Legal:** nunca envie ao git o ISO, o ELF, `extraido*/`, `output/` (C++ gerado), binários, logs ou `gsrec/` (gravações com dados do jogo). Exceção autorizada pelo usuário (26/11): tabelas pequenas de dados de golpes tiradas da RAM (ex.: `patches/mksm_itens.inc`), que só servem junto com o jogo. Outra (17/12): os lutadores novos prontos (`mods/lutadores`, com restos do modelo do Liu Kang) vão nos zips do release, para instalar sem Python nem Blender.
- **`PS2Recomp/` não é commitado diretamente:**
  - Rode `scripts/atualizar_patches.sh`: regenera `patches/runtime_atual.diff` e copia os arquivos novos listados em `patches/arquivos.txt`.
  - Arquivo novo entra em `patches/arquivos.txt` (o script avisa os que faltam).
  - Nunca rode `git checkout`/`git restore` em arquivos do `PS2Recomp`: o trabalho só existe na árvore e no patch.
- **Headers incluídos por `ps2xRuntime/include/ps2_runtime.h`** forçam recompilar o código gerado (13 mil arquivos, demora). Prefira `.cpp` e headers que só o runtime usa.
- **Diagnósticos temporários** (logs, contadores) saem antes do commit.
- **Texto novo nas telas do runtime** (menu R3, árvore, HUD): em português, passando por `tr()`, com a linha inglesa no `mksm_idioma_en.inc` (`ARQUITETURA.md` §3, "Idioma").
- **Shell:** o padrão é zsh/fish e não divide variáveis em palavras. Use `bash -c '...'` para laços com listas.

## Comandos

```bash
cmake --build PS2Recomp/out/build --target ps2EntryRunner
```

```bash
PS2Recomp/out/build/ps2xTest/ps2x_tests gs
```

```bash
PS2Recomp/out/build/ps2xTest/ps2x_gs_replay gsrec/menu.gsr --repeat 2
```

```bash
cd PS2Recomp && MKSM_SKIP_INTRO=1 MKSM_AUTO_PAD=xs ./out/build/ps2xRuntime/ps2EntryRunner ../extraido_full/SLUS_210.87
```

- `ps2x_tests` sem argumentos roda todas as suítes (de dentro de `PS2Recomp/`: 463 passam, 3 falhas conhecidas, ver R3 no `PLANO_DESEMPENHO.md`; da raiz, o teste de macros da VU0 não acha o `instructions.h` e falha também); com nomes, só essas suítes.
- `ps2x_gs_replay` reproduz quadros gravados sem o jogo; ver `ARQUITETURA.md` §6.
- Save state de depuração: F5 (salva) e F6 (carrega), ligado em todo build (`MKSM_SAVESTATE=0` desliga), em `savestate.bin`; `scripts/teste_savestate.sh menu` testa sem teclado (`ARQUITETURA.md` §9).
- Testar lutadores perto de inimigos: `MKSM_SALA=0x61 MKSM_LUTADOR=n` começa o jogo novo na sala do tutorial de defesa (um Oni); fatality a partir de um save: `scripts/teste_fatality.sh` (`ARQUITETURA.md` §6). Com a tela apagada (economia de energia), a janela do jogo não abre: `kscreen-doctor --dpms on`.
- Testar controles sem nenhum ligado: `scripts/teste_controles_linux.py` (no Windows, `scripts/teste_controles.py`), sem outro jogo aberto (`ARQUITETURA.md` §6).
- Para rodar o jogo, a sessão gráfica precisa estar desbloqueada: com a tela travada, a janela não abre.
- Montar os zips do release: siga o roteiro "Publicar uma versão" do `ESTADO.md` (rodar do worktree com `MKSM_RAIZ`, patches em dia, perfil do PGO do Windows refeito se o código quente mudou).
