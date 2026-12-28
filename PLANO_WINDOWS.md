# Plano: Windows tão rápido quanto o Linux (08/12)

Pedido do usuário (08/12): "faz um plano para o Windows, anota tudo que já foi feito, plano completo pra gente resolver isso tudo". Formato dos outros planos: tarefas na ordem, cada uma com o que fazer, como verificar e quando está pronta. Este plano substitui a parte do Windows da N22 (`PLANO_DESEMPENHO.md`) e o item D2 do `ROTEIRO.md`.

## 1. Regras

- **O Linux nunca perde desempenho** (usuário, 07/12). Toda mudança no runtime passa pela R5 no Linux antes e depois (`PLANO_DESEMPENHO.md` §3), e só entra se o Linux ficar igual ou melhor. O que for só do Windows fica atrás de `#ifdef _WIN32`.
- **Save state funciona em todas as builds** (usuário, 07/12). Hoje vem ligado por padrão (`MKSM_SAVESTATE=0` desliga).
- Medir sempre do mesmo jeito: a rotina R5 até a primeira luta, `PS2X_PERF=1`, rodadas alternadas (antigo, novo, antigo, novo). No Wine dá para medir aqui mesmo (`ARQUITETURA.md`, "Windows com Clang"); no Windows de verdade, quem mede é o usuário com o `Jogar-medindo.bat`.
- Mudança em header incluído pelo `ps2_runtime.h` recompila o código gerado (horas no Linux e no Windows). Essas mudanças ficam juntas numa única recompilação.

## 2. Onde estamos

**Meta:** 60 quadros/s estáveis na máquina do usuário (i7-7700HQ + GTX 1050), também nas lutas (`ROTEIRO.md`, critério 3).

| Medida | Linux nativo | Windows (Wine, aqui) | Windows de verdade (usuário) |
|---|---|---|---|
| Gameplay da sala `0x61` | 60 | — | 59–60 (07/12, depois das correções) |
| Primeira luta (R5, só a luta) | ~58,5 | ~45–46 (GCC + PGO) | "caiu durante a luta" (07/12) |
| Luta contra o Sub-Zero (save state) | ~42 | ~28 | — |
| Luta com muitos inimigos (relato do usuário) | — | — | ~40 (D2) |

A gameplay leve já chegou a 60 no Windows. **O que falta são as lutas:** no Wine, o Windows fica ~20% atrás do Linux na primeira luta e ~33% na luta pesada.

**O que a medida de 08/12 mostrou:** o Wine reproduz os 40–45 quadros/s do Windows de verdade, **com o GCC e com o Clang**. Então o atraso não vem do compilador nem do TLS emulado. Vem de algo que os dois `.exe` têm em comum. Em ordem de suspeita:

1. ~~**A convenção de chamada x64 da Microsoft.**~~ Descartada pela W1 (08/12): o código gerado custa o mesmo no Wine e no Linux, apesar das ~41 mil instruções que salvam xmm6–15 no `.exe`.
2. **O caminho do driver e do sistema:** chamadas ao kernel por quadro (WDDM), o envio de comandos do Vulkan, a troca de buffer da janela. Parte já saiu (alocação de memória de GPU, 07/12).
3. **O que sobra da winpthreads e da libc do MinGW:** travas, esperas, `memcpy`/`memset` mais lentos que os da glibc.

## 3. O que já foi feito (histórico)

| Data | O que | Efeito medido | Commit |
|---|---|---|---|
| 15–16/11 | Build cruzado com MinGW-w64 a partir do Linux (`scripts/build_windows.sh`); JITs da VU1, VU0 e IOP com `sysv_abi` e `VirtualAlloc`; Vulkan ligado pela lista de funções; FFmpeg MSVC | roda no Wine e no Windows | `58c5ff4`, `ffb3fc4`, `bbd0fc0`, `fd28a9f` |
| 17/11 | Threads pesadas fixas em núcleos físicos também no Windows; vsync opcional; `Jogar-medindo.bat`; plano de energia no LEIA-ME | no Linux, threads no mesmo núcleo custavam ~5 quadros/s | `1a7db75` |
| 17–18/11 | Abre sem Vulkan ou com Vulkan 1.0 (carga atrasada do `vulkan-1.dll`, desenho pela CPU) | compatibilidade | `8a5b668` |
| 18–19/11 | Instalador que compila no próprio Windows, sem WSL e sem internet (kit WinLibs no zip) | — | `10f4ef6`, `4b1756a`, `91fbd2e` |
| 19–20/11 | PGO do Windows: o runtime grava o perfil ele mesmo, treino no Wine (`scripts/pgo_windows.sh`) | +4% no Wine | `965578f` … `6bb461b` |
| 20/11 | Primeira medida do usuário analisada: a CPU limita (VU1 +32% e `GSHwWorker` +55% sobre o Linux) | — | `096de6a` |
| 20/11 | `runJitBlock` sem a sonda de pilha de 68 KB (`___chkstk_ms`); `GSHwBackend::m_lock` com SRWLOCK | Goro's Lair 45–48 → 52–59 no Wine | `66cea97` |
| 20/11 | PGO no zip com nomes relativos (`-fprofile-prefix-path`) | — | `5f7d1f1` |
| 07/12 | Medida num Windows de verdade, com amostrador próprio: (1) o PGO do zip não valia (prefixo com barra invertida, `TO_NATIVE_PATH`); (2) alocação de memória de GPU por quadro (`pooledImage`, também melhora o Linux); (3) `thread_local` quente trocado pelo TEB/`TlsAlloc`; (4) `FastMutex`/`FastCondVar` com SRWLOCK e a VU1 girando até 100 µs antes de dormir | sala `0x61`: 51 → 59–60; `GSHwWorker` 14,3 → 10,1 ms; GS decodificando 11,3 → 8,9 ms. No Linux a primeira luta subiu de 52,5 para 55,0 | `60071ea` |
| 07/12 | Save state ligado em todo build (o `mksm.ini` de pasta nova não tinha a linha) | F5/F6 no Windows | `7f0fe06` |
| 07–08/12 | Clang/LLVM-MinGW como opção (`LLVM_MINGW=<pasta> scripts/build_windows.sh`), com PGO próprio; corrigida a queda no primeiro `vkResetCommandBuffer` (carga atrasada pelo `lld`) | Wine, primeira luta: GCC + PGO 44,2; Clang 39,9; Clang + PGO 42,2. **O GCC continua o padrão** | `89284d2`, `556f2ae` |
| 27–28/12 | `PLANO_WINDOWS_ONLINE.md` M9–M11: triângulos parecidos num desenho só, paleta sem parar o desenho, atalho no escalonador do EE, menos despertares entre as threads, pulo de desenho quando não dá tempo, renderizador da CPU 3 a 4 vezes mais rápido, barreiras do Vulkan que a Intel entende, trava na memória dos JITs da VU0 e da VU1 (a queda de 1 em 9 ao carregar save state) | luta mais pesada 54,4 → 60,0 (GTX 1050); 42,5 → 60,0 (Intel, 2 núcleos); sem Vulkan 3,9 → 60,1 | versão 2.2 |
| 08/12 | W1: perfil Wine × Linux na mesma luta (o código do jogo custa o mesmo; a diferença está nas bibliotecas do sistema); `GSHwWorker` fixa em núcleo; `ProcessPowerThrottling` desligado e `PS2X_PRIO`; amostrador `PS2X_AMOSTRAR` no `Jogar-medindo.bat` | Wine 45,0 → 46,7; Linux igual, GS ~1 ms mais leve | este commit |

**Descartado:** trocar o compilador (medido em 08/12). O Clang continua nos scripts para comparar no futuro.

**Risco aberto:** numa das 11 rodadas do `.exe` de 07/12, o jogo parou de contar quadros na gameplay (janela a 60, threads paradas) e não se repetiu. Ver W8.

## 4. Tarefas, na ordem

### [x] W1 Medir onde está a diferença (Wine × Linux, mesma luta)
- **Feito (08/12):** `perf` na mesma luta nos dois (detalhes e método no `ARQUITETURA.md`, "Onde o Windows perde"). Em ms de CPU por quadro do jogo:

  | | Linux | Wine | diferença |
  |---|---|---|---|
  | Código gerado do EE | 5,9 | 5,7 | igual |
  | JIT da VU1 e da IOP | 3,8 | 4,2 | +0,4 |
  | Bibliotecas do sistema (libc; no Wine `ucrtbase`, `ntdll`, kernel, relógio) | 10,5 | ~23 | **+12,5** |
  | Total | 49 | 67 | +18 |

  O código do jogo custa o mesmo. A diferença está no sistema: cópias de memória (`memmove` da `ucrtbase`), travas e despertares (SRW, `RtlWakeAddressAll`: ~25% da thread GSFrontend no Wine, 13% no Linux), alocação (`RtlAllocateHeap`) e chamadas ao kernel. Parte disso é do próprio Wine; o peso no Windows de verdade só se sabe amostrando lá (W7, ferramenta pronta).
- **Achado no caminho:** a thread `GSHwWorker` não ficava fixa em núcleo nenhum (só a do renderizador antigo). Fixada: Wine 45,0 → 46,7 quadros/s; Linux igual em quadros/s, com o GS ~1 ms mais leve por quadro.
- **Fazer:** rodar a R5 até a primeira luta no Linux e no Wine, com `perf record -e cpu-clock` nos dois (no Wine, `-p <pid do MKSM.exe>`; endereços resolvidos pelo `objdump`, como em `ARQUITETURA.md`). Comparar, thread por thread (GameThread/EE, VU1Thread, GSFrontend, GSHwWorker, janela), o tempo por quadro e as 30 funções mais quentes. Separar: código gerado do EE, runtime, CRT (`memcpy`, `memset`, `__emutls`), kernel e driver.
- **Para a suspeita 1:** contar, nas funções quentes do código gerado, quantas salvam xmm6–15 e a fração das amostras que cai nesses prólogos e epílogos.
- **Verificar:** a soma das diferenças por thread explica os ~10 quadros/s (44 contra 55).
- **Pronto quando:** houver uma tabela "quem perde quanto" no `ARQUITETURA.md`, e a ordem de W2–W5 for confirmada ou trocada por ela.

### [-] W2 Código gerado com a convenção System V também no Windows
- **Descartada (08/12):** a W1 mostrou o código gerado com o mesmo custo no Wine e no Linux (5,7 contra 5,9 ms por quadro). Não vale uma recompilação de horas.
- **Só se** a W1 mostrar que os prólogos e epílogos pesam (≥ 3% do EE ou da VU1).
- **Fazer:** a mesma técnica que já vale nos JITs (`PS2_JIT_ABI` = `__attribute__((sysv_abi))`): pôr o atributo no tipo das funções recompiladas e no ponteiro de despacho (o typedef da função gerada e as declarações que o recompilador escreve), para que o código gerado chame o código gerado sem salvar xmm6–15. As chamadas para o runtime e para o Windows continuam na convenção da Microsoft (o compilador faz a ponte sozinho). No Linux o atributo não muda nada (já é System V).
- **Custo:** mexe no `ps2_runtime.h` e no gerador: recompila o código gerado no Linux e no Windows (horas). Juntar com outra mudança que também recompile, se houver.
- **Verificar:** (1) no Linux, o C++ gerado e o binário saem iguais em comportamento: testes 462/465 e R5 igual; (2) no `.exe`, o `objdump` mostra que as funções geradas não salvam mais xmm6–15; (3) R5 no Wine, alternada com o `.exe` atual.
- **Pronto quando:** o Wine ganhar na primeira luta, sem nenhuma perda no Linux. Se não ganhar, desfazer e anotar o número.

### [ ] W3 CRT e chamadas ao kernel por quadro
- **16/12, luta do Sub-Zero no Wine (amostrador, thread do jogo):** `ntdll` 29% (quase tudo espera), código gerado do EE 24%, `IopJit::find` 6%, `ucrtbase` 6%, JIT 5%, o resto abaixo de 2,5% cada. Tentado trocar o hash do `IopJit::find` por uma tabela direta de 4 MB indexada pelo endereço: Wine 51,5 → 49,7 quadros/s (3 de 3 pares piores). **Desfeito.**
- **08/12:** tentado acordar a outra thread das filas do `GSHwWorker` e da VU1 só quando ela dorme (corta despertares): Wine +1 quadro/s, Linux −0,4 (dentro do ruído, mas a regra é não perder) e uma rodada no Wine caiu no `missing-target`. **Desfeito.** O resto espera o perfil do Windows de verdade (W7): no Wine não dá para separar o que é do Wine.
- **Fazer:** com a lista da W1, atacar o que é do MinGW ou do Windows e tem troca simples: `memcpy`/`memset` quentes do msvcrt (trocar pela versão do próprio runtime nos caminhos quentes, se o perfil apontar); chamadas ao kernel por quadro que ainda sobrarem no `GSHwWorker` e na janela (`vkQueueSubmit`, mapeamentos, eventos); `thread_local` que ainda aparecer como `__emutls_get_address`.
- **Verificar:** cada troca, R5 no Wine alternada e R5 no Linux (não pode piorar).
- **Pronto quando:** essas funções somarem menos de 2% de qualquer thread no perfil do Wine.

### [x] W4 Prioridade das threads e relógio do Windows
- **Fechada em 23/12:** o usuário mediu com e sem no Windows de verdade (09/12, `Medir-automatico.bat`: `PS2X_PRIO=1` 56,5 / 33,3 e 58,0 / 38,5 contra 56,0 / 32,5 e 58,5 / 38,3, ruído); fica desligada, como o critério pedia.
- **Feito no código (08/12), falta a medida do usuário:** o processo pede para não ser estrangulado (`ProcessPowerThrottling`: EcoQoS e relógio de 1 ms), sempre. `PS2X_PRIO=1` no `mksm.ini` sobe as threads pesadas para acima do normal (desligado por padrão: num processador de 4 núcleos sem hyperthreading poderia tirar tempo da janela e do som).
- **Fazer:** testar `THREAD_PRIORITY_ABOVE_NORMAL` nas quatro threads pesadas (junto com o `pinHeavyThread`) e desligar o estrangulamento de energia do processo (`SetProcessInformation` com `ProcessPowerThrottling`), só no Windows. O `timeBeginPeriod(1)` já vem do raylib.
- **Verificar:** no Wine pouco aparece; a medida vale no Windows de verdade (usuário, W7).
- **Pronto quando:** o usuário medir com e sem (variável para desligar) e ficar a versão melhor.

### [ ] W5 Caminho do driver (GSHwWorker e janela)
- **Fazer:** se a W1 mostrar o `GSHwWorker` ou a janela bem mais lentos no Windows: medir o tempo de `vkQueueSubmit`/`vkWaitForFences` e da troca de buffer no Windows de verdade (o amostrador de 07/12 serve), reduzir envios por quadro (juntar lotes) e conferir que a janela não espera a GPU sem precisar.
- **Verificar:** `GSHwWorker` por quadro no Windows perto do Linux (hoje 13,3 no Wine contra 11,4 no Linux).
- **Pronto quando:** a diferença nessa thread for menor que 1 ms por quadro.

### [ ] W6 PGO atualizado a cada versão (era o D3) — dá para fazer sem o usuário (treino no Wine)
- **É um passo de toda versão, não uma tarefa que fecha.** Último perfil: 23/12 (madrugada), com uma sessão online no treino. Depois dele só mudou código frio (trocas de golpe da Sonya e o aviso de versão do online).
- **08/12:** perfil refeito com o código atual (81 arquivos, os dois treinos gravaram); `portatil/MKSM-windows` montada com ele. Repetir antes de cada zip.
- **09/12:** refeito depois dos buffers reaproveitados (81 arquivos). Contra o perfil anterior no mesmo código, 3 pares no Wine: primeira luta 57,3 → 57,1, Sub-Zero 35,6 → 36,2 (ruído). O treino 1 já é a rotina da primeira luta.
- **Fazer:** antes de montar o zip, `scripts/build_windows.sh` + `scripts/pgo_windows.sh` com o código atual. Incluir a primeira luta no treino, se ainda não estiver (o treino hoje tem duas rodadas, de 230 s e 200 s).
- **Verificar:** `grep -c fprofile PS2Recomp/out/build-win/build.ninja` maior que zero, e a R5 no Wine igual ou melhor que a do perfil antigo.
- **Pronto quando:** o zip da versão sair com perfil do mesmo código.

### [ ] W7 Medida do usuário no Windows de verdade (depende do usuário)
- **Ferramenta pronta (08/12):** o `Jogar-medindo.bat` agora grava também `amostras_windows.txt` (amostrador `PS2X_AMOSTRAR`, `ARQUITETURA.md`); aqui, `scripts/amostras_windows.py amostras_windows.txt portatil/MKSM-windows/bin/MKSM.exe` mostra onde cada thread gasta, função por função, e quanto vai para cada DLL do Windows. Com isso se decide a W3 e a W5.
- **Fazer:** a cada `.exe` novo das tarefas acima, o usuário roda o `Jogar-medindo.bat` na primeira luta e numa luta com muitos inimigos, ~5 min cada, e manda o `medida.txt` e o `amostras_windows.txt`.
- **Pronto quando:** a primeira luta ficar a 58–60 e a luta com muitos inimigos não cair abaixo do Linux no mesmo trecho.
- **08/12, duas jogadas do usuário (i7-7700HQ + GTX 1050, carregador e "Alto desempenho"):** ainda injogável. Primeira luta ~33 quadros/s, Sub-Zero ~28 (Linux ~58,5 e ~44; Wine no mesmo PC ~54 e ~32). Nos primeiros segundos de cada luta os custos por quadro são os do Linux (VU1 ~9–10 ms) e em ~15–40 s todas as threads ficam 2,5× mais lentas juntas e ficam assim; GPU em 12–22%, CPU a 2,8 GHz (sem turbo; explica ~20%). As amostras dão 23–36% do tempo das threads do jogo na `ntdll.dll`, sem nome (a `ntdll` do Windows não está aqui). **O Windows de verdade está bem pior que o Wine: o que pesa é do Windows e o Wine não reproduz.** O amostrador a 500/s pesava ~30% no Wine; caiu para 100/s (~1%).
- **Pronto para a próxima ida:** `Medir-automatico.bat` na pasta do usuário (cópia em `kit_windows/medidas_ref_wine_0812`), sem mexer em nada, ~11 min: a rotina R5 e a luta do Sub-Zero (save state) em três versões (atual; atual com `PS2X_PIN=0`; `MKSM_manha.exe`, sem as mudanças de 08/12), com o amostrador, e copia a `ntdll`, `ucrtbase`, `kernelbase`, `kernel32` e `win32u` do Windows para `dlls\` (para resolver os nomes pelas exportações). O `[perf]` agora traz o tempo de CPU de cada thread a cada 2 s (total/kernel): "ocupada" alta com CPU baixa = o Windows tira a thread da CPU; CPU e kernel altos = chamadas ao sistema; CPU alta e kernel baixo = roda devagar. Referência do Wine com o mesmo `.bat`: primeira luta 53,9, Sub-Zero 32,1. Quarta versão, `vu1_junto` (`PS2X_VU1_THREAD=0`, a VU1 na thread do EE): no Windows o EE espera a VU1 7–10 ms por quadro (Linux ~1,5); se essa versão for mais rápida que a atual lá, o custo é acordar threads no Windows. Régua no Linux, primeira luta: 58,4 com a thread da VU1, 52,0 sem.

- **08/12, `Medir-automatico.bat` no Windows (rotina R5 e Sub-Zero, mesmo PC):** atual 26,9 / 28,5; **sem fixar as threads 54,8 / 32,6**; manhã (sem as mudanças de 08/12, mas já fixando três threads) 49,4 / 26,6; VU1 na thread do EE 32,6 / 20,8. **A fixação em núcleos era o que derrubava o Windows** (a de manhã já fixava três; fixar também a `GSHwWorker` piorou): desligada por padrão no Windows. Sem ela o Windows fica igual ao Wine (Sub-Zero 32,6 contra 32,1). Tempo de CPU por thread: 70–90% com e sem fixação, kernel 0–10%: as threads executam, só que mais devagar presas a um núcleo. Com a `ntdll` do usuário resolvida, o tempo "na ntdll" é quase todo `ZwWaitForAlertByThreadId` (espera: o amostrador atribui o intervalo ao lugar onde a thread dorme), não trabalho. A VU1 junto do EE não ajuda: a espera entre threads não é o problema. Arquivos em `kit_windows/medidas_windows_0812`. O que sobra (Sub-Zero ~33, Linux ~44) é a D1 do `ROTEIRO.md`, dos dois sistemas.

- **09/12, `Medir-automatico.bat` com a fixação desligada:** atual **56,0 / 32,5** (era 26,9 / 28,5); `PS2X_PIN=1` 55,3 / 32,1 (desta vez sem o desastre: fixar às vezes derruba, nunca ajuda); `PS2X_PRIO=1` 56,5 / 33,3 (dentro do ruído: fica desligado). Clock estimado 2,3–2,6 GHz com os hyperthreads ocupados; plano "Alto desempenho", Windows 10 19045, GTX 1050 driver 32.0.15.8278. O Windows agora acompanha o Wine (Sub-Zero 32,5 contra 32,1). Nas amostras, o "memcmp" e o "_local_unwind" da `ucrtbase` eram o `rep movsb` do `memcpy` e o `rep stosb` do `memset` (blocos sem exportação: o nome é o da exportação anterior): ~10% da GSFrontend. Era a fila do `GSHwWorker` zerando o lote de 312 bytes antes de copiá-lo, a cada primitiva; agora o lote é guardado em bytes crus e copiado de 16 em 16 bytes. Medido (3 pares, só a luta): Linux primeira luta 58,90 -> 58,88 (igual), Sub-Zero 43,5 -> 44,3; Wine Sub-Zero 29,1 -> 30,6 (3 de 3), primeira luta 51,3 -> 51,9. Em 6 rodadas do Sub-Zero no Linux, duas pararam (uma em cada versão): `missing-target` e um laço de `sceCdRead` no mesmo setor depois de carregar o save (W8).

- **09/12, a seguir das amostras do usuário:** na primeira luta o Windows pagava `RtlAllocateHeap` (3% da VU1) e `ZwFreeVirtualMemory` (2% do EE). Eram alocações a cada pacote e blocos de 0,3 a 4,5 MB alocados e liberados a cada quadro; com os buffers reaproveitados (W10, item 5) o Wine foi de 51,7 para 57,3 na primeira luta e de 30,3 para 35,8 no Sub-Zero, e o Linux também ganhou (Sub-Zero 44,9 → 47,6). Falta a medida no Windows de verdade (`Medir-automatico.bat`).

- **09/12, tarde, `Medir-automatico.bat` com os buffers reaproveitados e o PGO novo:** atual **58,5 / 38,3** (de manhã 56,0 / 32,5); `PS2X_PIN=1` 57,4 / 37,8; `PS2X_PRIO=1` 58,0 / 38,5 (as duas continuam desligadas). O Windows de verdade passou o Wine (57,3 / 35,8) e chegou perto do Linux na primeira luta (59,4); no Sub-Zero o Linux ainda tem 47,6. O `RtlAllocateHeap` quase sumiu das amostras. Sobram, só no Windows: `compileJitBlock` 5% da VU1 no Sub-Zero (Linux ~1,5%), `memcpy` da `ucrtbase` 3–4% da VU1 e da GSHwWorker e um `memset` (o "_local_unwind") 3% da GSFrontend. Arquivos em `kit_windows/medidas_windows_0912`.

- **09/12, depois da medida da tarde:** o "`compileJitBlock` 5%" são as funções auxiliares chamadas pelo código do JIT (sem símbolo próprio no `.exe`; a luta não compila nada). O `memset` que sobrava na GSFrontend é o `GSPrimitiveBatch batch{}` de cada primitiva; no Windows ele agora sai em linha (`-mmemset-strategy`, só no `gs_frontend.cpp` do MinGW). Wine igual (35,7 / 57,0 contra 35,6 / 57,0): falta a medida no Windows de verdade. As cópias que sobram na VU1 (`gsAsyncSubmit`, pacotes para o anel do GS) e na janela (4,5 MB por quadro, duas vezes) são trabalho de verdade.

- **09/12, noite, Windows com o zeramento em linha:** atual 57,7 / 38,1 (`PIN` 58,0 / 37,3; `PRIO` 58,0 / 37,7): igual à medida anterior (58,5 / 38,3), ruído. O `memset` saiu das amostras (o custo foi para dentro do `vertexKick`), sem mudar os quadros/s. Fica (não pesa em nada e o Linux não muda). Arquivos em `kit_windows/medidas_windows_0912b`. Conclusão do dia: Windows 58 / 38, Linux 59 / 47; o que separa o Sub-Zero é a VU1, a mesma dos dois sistemas.

### [ ] W8 Travada de 1 em 11 (vigiar)
- **28/12: possível causa achada e corrigida** (`PLANO_WINDOWS_ONLINE.md` M11): os JITs da VU0 (thread do jogo) e da VU1 compilavam na mesma memória sem trava, e um escrevia por cima do código do outro. Isso derrubava 1 em 9 cargas de save state (24 seguidas sem queda depois da trava) e pode explicar também os registradores trocados do "salto para `0x33C0`" abaixo. Não prova a leitura repetida. Fecha quando o usuário jogar uma versão com isso sem nenhuma parada.
- **Fazer:** se o jogo parar de contar quadros de novo (janela viva, jogo parado), deixar parado e amostrar as threads (amostrador de 07/12) antes de mexer nas esperas (`FastCondVar`, giro da VU1). Até lá, nada a fazer.
- **Pronto quando:** 20 rodadas seguidas sem parar, ou a causa achada e corrigida.
- **09/12, caça às duas paradas da luta do Sub-Zero (Linux, save state):** 92 rodadas no total (12 normais, 20 com dois jogos ao mesmo tempo, 16 de 100 s, 40 a partir de um save gravado 6 s antes da transição depois da luta): **nenhuma parada nova**. Taxa ~3 em 92, todas carregando save state; a R5 (sem save state) não parou em 20 rodadas no 08/12. Disputa de CPU não provoca (0 em 20 com dois jogos). O que se sabe de cada uma:
  - **Leitura repetida:** a máquina de estados de leitura da CRI (pedido único em `0x53D4C8`: `+1` tipo, 1 = CD; `+2` estado, 1 pedido, 2 lendo, 3 pronto, 9 erro; `+4` pedido de cancelar; passo em `0x41DFC8`, chamado por `0x41E388`) relê 18 setores em `0x14CE8C` (dentro do `gamedata.wae`; a tabela de LBNs do runtime sai igual em todo boot, conferido) para o buffer `0xA96480`, numa thread do jogo com a pilha em `0x537950`, sem ceder o EE (vsync cai a 0,5/s). O `sceCdGetError` do runtime só devolve 0 ou -1, e a conferência do jogo (`0x41DE98`) aceita os dois: não é erro do runtime. Candidato: o laço de parar a stream (`0x41F858`: cancela e gira até 0x9FFFF vezes chamando o passo enquanto a stream está em "lendo"), que no console espera a leitura assíncrona e aqui, com a leitura instantânea, pode pedir de novo a cada volta. Numa rodada começou 6 s depois de carregar o save; noutra, na transição depois da luta.
  - **Salto para `0x33C0`:** a thread principal saiu de `func_301C50` (processa um acerto) com `ra = 0x33C0` (o valor que a função põe em `$v1`, tamanho do objeto de personagem) e `s1` com o endereço de volta da chamada a `0x2FEA18`: registradores trocados entre si, não dado do jogo.
  - **Próximo passo, se voltar a acontecer jogando:** F5 na hora (o save state guarda a RAM com o pedido e a pilha) e o log; com o save, o laço da CRI dá para ver direto. Não vale mais tempo caçando às cegas.

### [x] W9 Instalação do zero num Windows de verdade (era parte do Q1)
- **Conferida em 27/12:** o zip da 2.1.1 foi aberto no Windows do usuário em 23/12 (13:03), o `MKSM.exe` compilou lá (14:48), e o jogo abre, carrega save state e chega à luta. Sobra a queda de 1 em 9 cargas de save state (`PLANO_WINDOWS_ONLINE.md` M11).
- **Fazer:** o usuário descompacta o zip da versão numa pasta nova e roda o `Instalar.bat` sem internet (algumas horas).
- **Pronto quando:** o jogo abrir pela pasta montada e chegar à primeira luta com save state funcionando.

### [ ] W10 Cópias, travas e alocações nos caminhos quentes (vale para os dois sistemas)
- **Por quê:** a W1 mostrou que o que separa o Windows do Linux são as bibliotecas do sistema, e elas pesam também no Linux (libc ~10,5 ms de CPU por quadro na primeira luta: `memcpy` ~35%, travas `pthread_mutex` ~30%, trava interna do `malloc` disputada entre a GSFrontend e a GSHwWorker ~1,1 ms). Cada chamada dessas custa mais no Windows (`RtlAllocateHeap`, SRW, `memmove` da `ucrtbase`). Cortar a chamada ajuda os dois, sem depender de medir no Windows.
- **Fazer, um por vez, cada um com A/B no Linux e no Wine:**
  1. Envios de imagem para o GS num buffer único reaproveitado (antes, um vetor por envio, alocado numa thread e liberado na outra).
  2. A fila do `GSHwWorker`: a GSFrontend pega a trava uma vez por comando (~1,2 ms por quadro só de trava no Linux). Juntar comandos num lote local e entregar de uma vez, sem mudar a ordem (o `waitIdle` e as leituras entregam o lote antes de esperar).
  3. A janela copia ~1,4 ms por quadro (`convertPresent` e a subida da imagem): ver se dá para copiar menos.
  4. GameThread: `memcpy` 0,9 e travas 0,7 ms por quadro (fila da VU1, `job.data.assign`, escrita nos registradores do GS).
- **Verificar:** R5 alternada, 3 pares, Linux e Wine; testes 462/465. Só fica o que não piora o Linux.
- **Pronto quando:** as bibliotecas do sistema caírem pelo menos um terço no perfil do Wine.
- **08/12, o que se mediu (média só da luta, depois do carregamento):**

  | Tentativa | Linux | Wine | Ficou? |
  |---|---|---|---|
  | 1. Envios de imagem num buffer único | 58,4 → 58,2 | 45,0 → 43,1 | não |
  | 2. Fila do `GSHwWorker` em lotes de 256, com entrega quando a GSFrontend fica sem trabalho, em flush/sync/present e no `waitIdle` (luta do Sub-Zero) | 41,5 → 42,4 numa série, igual na outra | 28,2 → 27,7 | não: ganho não confirmado e risco de travar se faltar uma entrega |
  | 3. Comparação dos blocos da IOP sem o `memcmp` da CRT | 58,65 → 58,55 (6 de 6 pares um pouco abaixo) | 45,0 → 46,3 | **só no Windows** (o Linux continua com o `memcmp` da glibc) |
  | 4. A IOP chama os blocos do JIT sem trocar de convenção a cada bloco (`runCpu` System V no Windows, `IopJit::find`) | código idêntico | `IopJit` 3,4 → 3,0 ms por quadro na luta pesada | **sim** |
  | 5. (09/12) Buffers que guardam a capacidade: pacotes do `GifArbiter` (e sem `stable_sort` com um pacote), cadeia de DMA, imagem do `DIRECT`, lista de blocos da CLUT e a imagem que vai para a janela (`ARQUITETURA.md`, "Alocações por quadro"). Primeira luta / Sub-Zero | 59,08 → 59,35 / 44,9 → 47,6 | 51,7 → 57,3 / 30,3 → 35,8 | **sim** |
- **O que sobra no Wine** é quase todo do próprio Wine: relógio (`QueryPerformanceCounter` vira `clock_gettime`), travas SRW e despertares por chamada ao kernel, `memmove` da `ucrtbase`. No Windows de verdade essas funções são outras (o relógio é `rdtsc`, as travas ficam em modo usuário); só a W7 diz quanto pesam lá.

### [x] W11 Medir a luta pesada (save state), não só a primeira luta
- **Feito (08/12):** o save state do Linux carrega no `.exe` do Windows (mesmo hash da RAM; `MKSM_SAVESTATE_IGNORE_EXE=1`). Luta contra o Sub-Zero (`luta_subzero.bin`): **Linux ~42 quadros/s, Wine ~28**. Em ms de CPU por quadro, o código do jogo de novo quase igual (EE gerado 7,9 contra 8,1); bibliotecas do sistema 17,6 no Linux contra ~36 no Wine. Quem limita no Wine é a GameThread (~29 ms por quadro contra ~20 no Linux): `IopJit` +1,7, `memmove` +1,5, relógio +1,2, chamadas ao kernel +1,1. Achado: a troca de convenção na entrada de cada bloco do JIT (da IOP e da VU1) salva xmm6–15 a cada bloco (W10, item 4; W14).
- **Fazer:** a mesma medida da W1 com `capturas/savestates/luta_subzero.bin` e `luta_lenta.bin` (`MKSM_SAVESTATE_AUTO=load@15`), no Linux e no Wine. Primeiro, conferir se um save state do Linux carrega no `.exe` do Windows (`MKSM_SAVESTATE_IGNORE_EXE=1`); se não carregar, gravar um no próprio Wine.
- **Pronto quando:** houver a tabela da W1 também para a luta pesada; ela diz se o que pesa lá é o mesmo da primeira luta.

### [x] W12 Estabilidade automática no Wine (ajuda a W8)
- **Feito (08/12):** 12 rodadas da R5 no Wine e 8 no Linux com os executáveis finais: todas completas, nenhuma parou de contar quadros, nenhum `missing-target`. A queda no `missing-target` vista numa rodada da tentativa das filas (W3) não se repetiu em nada que ficou.
- **Fazer:** 20 rodadas da R5 no Wine com o `.exe` atual, contando as que param de contar quadros (W8) e as que caem no `missing-target`; o mesmo número de rodadas no Linux.
- **Pronto quando:** souber a taxa de cada uma; se alguma passar de 1 em 20, achar a causa antes de soltar a versão.

### [x] W13 Instalador do Windows no Wine (antecipa a W9)
- **Feito (08/12):** zip montado do commit enviado, extraído numa pasta nova, `instalar_windows.ps1` rodado no Wine pelo PowerShell 7.7.1 (`kit_windows/pwsh`, dentro de um terminal). Achou um bug: o WinLibs compila para o Windows 7 e não declara `SetProcessInformation` (W4); corrigido com `GetProcAddress` (`b345837`). Depois: o recompilador nativo gerou o C++ com 0 erros, o jogo compilou e a pasta foi montada; a primeira luta no Wine pelo `.exe` do instalador deu 53,1 quadros/s (o do `build_windows.sh`, 53,9). Não testável no Wine: o passo do ISO (`Mount-DiskImage`); o ISO foi extraído antes. Achou um segundo defeito: a limpeza final falhava com "o diretório não está vazio" (`Remove-Item -Recurse`, acontece também no Windows com antivírus/indexador) e o `Instalar.bat` dizia "Algo deu errado" com o jogo pronto; agora tenta de novo, usa o `rd` e, no pior caso, só avisa (testado no Wine: limpou tudo).
- **Fazer:** montar o zip (`scripts/montar_pacote_windows.sh`) e rodar o `instalar_windows.ps1` no Wine numa pasta nova, sem internet, até abrir o jogo (várias horas: recompila tudo).
- **Pronto quando:** o zip da versão instalar e abrir no Wine; a W9 no Windows de verdade fica só como confirmação.

### [-] W14 VU1: chamar os blocos do JIT sem trocar de convenção a cada bloco
- **Tentado e desfeito (08/12):** sem mexer no cabeçalho, a `runJitBlock` virou "preparar / bloco / terminar" (funções locais) e, no Windows, um laço System V rodava os blocos seguidos (as mesmas condições do laço do `run`); o `objdump` confirmou o laço sem salvar xmm6–15. Luta do Sub-Zero, 3 pares: **Linux 44,6 → 42,3** (o GCC compilou pior o caminho reorganizado, que é o do Linux) e Wine 32,9 → 33,3 (ruído). Se voltar: o caminho do Linux tem de ficar com o código original intacto (só o Windows reorganizado) e o ganho no Wine é pequeno.
- **Por quê:** como na IOP (W10, item 4): `VU1Interpreter::runJitBlock` salva e restaura xmm6–15 a cada bloco no Windows (+1,5 ms por quadro na luta pesada no Wine).
- **Custo:** o laço que chama os blocos (`VU1Interpreter::run`) está declarado no `ps2_vu1.h`, que o `ps2_runtime.h` inclui: recompila o código gerado nos dois sistemas (horas). Fazer junto com outra mudança que também recompile. No Linux o atributo é vazio (nada muda); o laço não pode ter limpeza de exceção (o MinGW recusa `sysv_abi` com `.seh_handlerdata`).
- **Verificar:** `objdump` sem `movaps %xmm6..15` no caminho do bloco; luta pesada no Wine, 3 pares.

### Medida de 22/12 (luta pesada nova)
- O save da luta do Sub-Zero (`luta_subzero.bin`) era do formato antigo de save state e o jogo não carrega mais. Novo: `capturas/savestates/luta_kitana_mileena_jade.bin` (sala `0xC3`, Liu Kang contra Kitana, Mileena e Jade; `MKSM_SALA=0xC3 MKSM_LUTADOR=0`, gravado no Linux; carrega no `.exe` com `MKSM_SAVESTATE_IGNORE_EXE=1`). O `Medir-automatico.bat` usa ele como `savestate_luta_pesada.bin`.
- **Vazão sem limite de velocidade** (`PS2X_UNCAPPED=1`, média dos últimos 30 s depois da carga, 3 rodadas): **Linux 71,7, Wine 56,4** vsyncs/s (21% atrás). `perf` no Wine (15 s): GameThread 40% das amostras, GSHwWorker 27%, VU1Thread 23%, janela e frontend 10%; na GameThread, `ntdll` (esperas e travas) ~18% do tempo dela e `ucrtbase` ~6%; `ucrtbase` também em ~15% da VU1 e da GSHwWorker (o `memcpy` do Wine). Como as DLLs do Wine são outras, a W7 continua sendo o próximo passo.

### Medida de 27/12 (a mesma luta, no Windows de verdade)
- **Sem limite: 55,7 e 55,3** (o `.exe` feito no Linux, 56,1), contra 71,7 do Linux; jogando normal, 54,4 (mínimo 49,8). A CPU fica em 2,78 GHz com qualquer carga (no Linux, 3,5–3,6), e a `GSHwWorker` em 100% (17,9 ms por quadro). O Wine (56,4) acertou o número. O que fazer está nas M9–M11 do `PLANO_WINDOWS_ONLINE.md`, com a divisão do tempo por função no §6.

## 5. Ordem de agora

- **28/12:** as medidas no Windows de verdade foram feitas e o que limitava as lutas saiu (`PLANO_WINDOWS_ONLINE.md` M9–M11). Falta refazer o PGO do Windows (`scripts/pgo_windows.sh`, no Linux): o código quente mudou, e o GCC joga fora o perfil das funções mudadas. O que segue é de 08/12.
- **Sem o usuário:** nada que valha a pena sem antes ver o perfil do Windows de verdade (W7). A W13 precisa do PowerShell dentro do Wine (o `powershell.exe` do Wine é só um esqueleto): baixar o PowerShell 7 pede o OK do usuário.
- **Com o usuário:** W7 (`Jogar-medindo.bat` no Windows), W4 (`PS2X_PRIO=1`), W9.

## 6. Para o usuário decidir

- A W4 e a W7 precisam do Windows de verdade: quando der, copiar a pasta `portatil/MKSM-windows` nova, rodar o `Jogar-medindo.bat` na primeira luta (~5 min) e mandar `medida.txt` e `amostras_windows.txt`; depois o mesmo com `PS2X_PRIO=1` no `mksm.ini`.

## 7. Diário

- **10/12:** o JIT da VU1 ficou bem mais leve (laços repetidos no próprio bloco, DIV, Q e desvio sem chamar o interpretador; `PLANO_CORRECOES.md` §6): Linux Sub-Zero ~46 → ~59, primeira luta 59,9. Medido no Wine (luta do Sub-Zero, mesmo código com o JIT antigo e o novo, 2 pares): 39,4 / 38,8 → 46,6 / 46,5 (+19%). Com o perfil do PGO do Windows refeito para o JIT novo (o de 09/12 não valia para o código mudado), 48,1. Zips do release remontados (10/12, 17h40). Falta o Windows do usuário (zip novo).
- **08/12:** plano criado. Clang medido e descartado como padrão; a diferença do Windows aparece também no Wine, com os dois compiladores.
- **09/12:** medida com a fixação desligada no Windows: 56,0 / 32,5. Fila do `GSHwWorker` sem zerar o lote a cada primitiva (Wine Sub-Zero +1,5, Linux igual ou melhor).
- **08/12 (noite, fim, 3):** o `Medir-automatico.bat` mede também `PS2X_PRIO=1` (W4, nunca medida no Windows) e `PS2X_PIN=1` (confirmar a fixação), grava `sistema.txt`; o `[perf]` traz o clock estimado da CPU a cada 2 s, e o `medidas_windows.py` mostra os dois.
- **08/12 (noite, fim, 2):** `Medir-automatico.bat` permanente (gerado pelo `build_windows.sh`, no zip; mede em `medidas\` sem tocar no ini e no save de quem joga) e `scripts/medidas_windows.py` para ler o resultado. Linux conferido depois da mudança da fixação: 59,2 / 58,9 / 58,9 na primeira luta (as threads continuam fixas nos núcleos 0–3).
- **08/12 (noite, fim):** o `Medir-automatico.bat` no Windows achou a causa: a fixação das threads em núcleos (primeira luta 26,9 -> 54,8 sem ela). Desligada por padrão no Windows.
- **08/12 (noite, depois):** duas jogadas do usuário no Windows: ainda injogável (~33 e ~28 quadros/s; W7). Amostrador mais leve, tempo de CPU por thread no `[perf]`, `Medir-automatico.bat` com três versões. W13 feita (achou e corrigiu um bug do instalador).
- **08/12 (noite):** medida acumulada do dia (manhã contra agora, primeira luta, 3 pares): **Linux 57,3 → 58,6, Wine 40,6 → 48,3 (+19%)**. W14 tentada e desfeita (piorava o Linux). O PC reiniciou no meio de uma medida; nada do código se perdeu.
- **08/12 (tarde):** plano ampliado (W10–W14). W11 feita (luta pesada: Linux ~42, Wine ~28; o código do jogo custa o mesmo). W10: quatro tentativas, ficaram as duas da IOP (Wine +1,3 na primeira luta; o Linux sem mudança). Medida corrigida: a média das últimas 40 medidas pegava o carregamento da luta; só da luta, o Linux faz ~58,5 na primeira luta (não 55).
- **08/12 (depois):** W1 feita (o código do jogo custa o mesmo; a diferença está nas bibliotecas do sistema); W2 descartada; `GSHwWorker` fixa em núcleo (Wine +1,7 quadros/s, Linux igual com o GS mais leve); W4 no código; amostrador para a W7. Tentativa nas filas (W3) desfeita. Testes 462/465. Próximo: o usuário roda o `Jogar-medindo.bat` no Windows (W7) e testa `PS2X_PRIO=1` (W4).
