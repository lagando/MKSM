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
| Primeira luta (R5) | ~55 | 44,2 (GCC + PGO) | "caiu durante a luta" (07/12) |
| Luta com muitos inimigos | 33–43 (N22) | — | ~40 (D2) |

A gameplay leve já chegou a 60 no Windows. **O que falta são as lutas:** lá o Windows fica uns 20% atrás do Linux no mesmo PC.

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
- **08/12:** tentado acordar a outra thread das filas do `GSHwWorker` e da VU1 só quando ela dorme (corta despertares): Wine +1 quadro/s, Linux −0,4 (dentro do ruído, mas a regra é não perder) e uma rodada no Wine caiu no `missing-target`. **Desfeito.** O resto espera o perfil do Windows de verdade (W7): no Wine não dá para separar o que é do Wine.
- **Fazer:** com a lista da W1, atacar o que é do MinGW ou do Windows e tem troca simples: `memcpy`/`memset` quentes do msvcrt (trocar pela versão do próprio runtime nos caminhos quentes, se o perfil apontar); chamadas ao kernel por quadro que ainda sobrarem no `GSHwWorker` e na janela (`vkQueueSubmit`, mapeamentos, eventos); `thread_local` que ainda aparecer como `__emutls_get_address`.
- **Verificar:** cada troca, R5 no Wine alternada e R5 no Linux (não pode piorar).
- **Pronto quando:** essas funções somarem menos de 2% de qualquer thread no perfil do Wine.

### [ ] W4 Prioridade das threads e relógio do Windows
- **Feito no código (08/12), falta a medida do usuário:** o processo pede para não ser estrangulado (`ProcessPowerThrottling`: EcoQoS e relógio de 1 ms), sempre. `PS2X_PRIO=1` no `mksm.ini` sobe as threads pesadas para acima do normal (desligado por padrão: num processador de 4 núcleos sem hyperthreading poderia tirar tempo da janela e do som).
- **Fazer:** testar `THREAD_PRIORITY_ABOVE_NORMAL` nas quatro threads pesadas (junto com o `pinHeavyThread`) e desligar o estrangulamento de energia do processo (`SetProcessInformation` com `ProcessPowerThrottling`), só no Windows. O `timeBeginPeriod(1)` já vem do raylib.
- **Verificar:** no Wine pouco aparece; a medida vale no Windows de verdade (usuário, W7).
- **Pronto quando:** o usuário medir com e sem (variável para desligar) e ficar a versão melhor.

### [ ] W5 Caminho do driver (GSHwWorker e janela)
- **Fazer:** se a W1 mostrar o `GSHwWorker` ou a janela bem mais lentos no Windows: medir o tempo de `vkQueueSubmit`/`vkWaitForFences` e da troca de buffer no Windows de verdade (o amostrador de 07/12 serve), reduzir envios por quadro (juntar lotes) e conferir que a janela não espera a GPU sem precisar.
- **Verificar:** `GSHwWorker` por quadro no Windows perto do Linux (hoje 13,3 no Wine contra 11,4 no Linux).
- **Pronto quando:** a diferença nessa thread for menor que 1 ms por quadro.

### [ ] W6 PGO atualizado a cada versão (era o D3)
- **Fazer:** antes de montar o zip, `scripts/build_windows.sh` + `scripts/pgo_windows.sh` com o código atual. Incluir a primeira luta no treino, se ainda não estiver (o treino hoje tem duas rodadas, de 230 s e 200 s).
- **Verificar:** `grep -c fprofile PS2Recomp/out/build-win/build.ninja` maior que zero, e a R5 no Wine igual ou melhor que a do perfil antigo.
- **Pronto quando:** o zip da versão sair com perfil do mesmo código.

### [ ] W7 Medida do usuário no Windows de verdade (depende do usuário)
- **Ferramenta pronta (08/12):** o `Jogar-medindo.bat` agora grava também `amostras_windows.txt` (amostrador `PS2X_AMOSTRAR`, `ARQUITETURA.md`); aqui, `scripts/amostras_windows.py amostras_windows.txt portatil/MKSM-windows/bin/MKSM.exe` mostra onde cada thread gasta, função por função, e quanto vai para cada DLL do Windows. Com isso se decide a W3 e a W5.
- **Fazer:** a cada `.exe` novo das tarefas acima, o usuário roda o `Jogar-medindo.bat` na primeira luta e numa luta com muitos inimigos, ~5 min cada, e manda o `medida.txt` e o `amostras_windows.txt`.
- **Pronto quando:** a primeira luta ficar a 58–60 e a luta com muitos inimigos não cair abaixo do Linux no mesmo trecho.

### [ ] W8 Travada de 1 em 11 (vigiar)
- **Fazer:** se o jogo parar de contar quadros de novo (janela viva, jogo parado), deixar parado e amostrar as threads (amostrador de 07/12) antes de mexer nas esperas (`FastCondVar`, giro da VU1). Até lá, nada a fazer.
- **Pronto quando:** 20 rodadas seguidas sem parar, ou a causa achada e corrigida.

### [ ] W9 Instalação do zero num Windows de verdade (era parte do Q1)
- **Fazer:** o usuário descompacta o zip da versão numa pasta nova e roda o `Instalar.bat` sem internet (algumas horas).
- **Pronto quando:** o jogo abrir pela pasta montada e chegar à primeira luta com save state funcionando.

## 5. Para o usuário decidir

- A W4 e a W7 precisam do Windows de verdade: quando der, copiar a pasta `portatil/MKSM-windows` nova, rodar o `Jogar-medindo.bat` na primeira luta (~5 min) e mandar `medida.txt` e `amostras_windows.txt`; depois o mesmo com `PS2X_PRIO=1` no `mksm.ini`.

## 6. Diário

- **08/12:** plano criado. Clang medido e descartado como padrão; a diferença do Windows aparece também no Wine, com os dois compiladores.
- **08/12 (depois):** W1 feita (o código do jogo custa o mesmo; a diferença está nas bibliotecas do sistema); W2 descartada; `GSHwWorker` fixa em núcleo (Wine +1,7 quadros/s, Linux igual com o GS mais leve); W4 no código; amostrador para a W7. Tentativa nas filas (W3) desfeita. Testes 462/465. Próximo: o usuário roda o `Jogar-medindo.bat` no Windows (W7) e testa `PS2X_PRIO=1` (W4).
