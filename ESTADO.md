
```markdown
# ShaolinMonks RPG: recompilação estática de PS2 com PS2Recomp

Escrito em 03/11/2026 (run101), com resumos atualizados logo abaixo (o mais novo primeiro, 03/12). Documento feito para uma IA ou pessoa nova continuar sem contexto. Convenção: **[medido]** = visto em execução, **[lido]** = lido no código, **[memória]** = vem da memória da IA sobre o SDK do PS2, conferir antes de confiar. Este é o documento principal; `PLANO.md` tem o mesmo conteúdo com mais detalhes de investigação.




## 30/12 (noite): os controles no Linux, testados e corrigidos; pastas portáteis refeitas

- **O pedido:** trazer o que foi feito no Windows, cumprir o que faltava testar no Linux e refazer as duas pastas portáteis, que vão para outros PCs do usuário. O código entrou pelo passo 1 da seção de 28/12, sem refazer o PGO.
- **O que veio do Windows funciona no Linux [medido]:** trocar de controle no meio da luta, Ko-op com um desligando, F1 e online (0 dessincronias).
- **Dois defeitos só do Linux, que já existiam na 2.2, corrigidos [medido antes e depois, com controles virtuais do kernel]:** com dois PS4 num notebook, o segundo não existia para o jogo e o jogador 2 nunca entrava no Ko-op (o raylib só olha quatro aparelhos com eixos, e um PS4 conta como três; o touchpad e o mouse do usuário também contam); e um controle que o GLFW não conhece aparecia ligado sem mandar botão nenhum, como no Windows. Como ficou: `ARQUITETURA.md` §6, "Controles no Linux".
- **O jogo não usa vibração [medido]:** o começo da partida zera a chave dela (`0x651EC4`) e ninguém liga de novo; ligada à força, 36 s batendo e apanhando não pediram nenhuma. O caminho no Linux foi consertado (ia para o controle errado), mas não há o que sentir, em nenhum sistema.
- **Teste novo:** `scripts/teste_controles_linux.py` (seis casos, ~3 min). O código de antes falha em cinco deles. **Armadilha:** com quatro partidas ou mais ao mesmo tempo, a fase carrega tarde e os toques se perdem; e no Wine, com três, uma partida travou no carregamento (`guest-branch:missing-target`, a trava conhecida de vários jogos juntos; sozinha, passou).
- **Desempenho [medido]:** luta mais pesada sem limite, Linux: 2.2 75,0 / 73,7, nova 76,6 / 78,7. Windows no Wine: 60,0 sem limite e 60,1 com ele.
- **Windows:** o `mksm_controle.cpp` foi reorganizado (a parte comum serve aos dois), e os quatro casos de um PC só do `teste_controles.py` passam com o `.exe` novo no Wine. `ps2x_tests`: 463 de 466, as 3 falhas de sempre.
- **Pastas portáteis:** as duas refeitas, executáveis conferidos lendo do disco, saves e `mksm.ini` do usuário iguais byte a byte, e as duas abertas de uma cópia com espaço no caminho. No `mksm.ini` da do Linux, o jogador 2 está fixo no teclado (`MKSM_DISP_J2=1`, escolha do usuário): com dois controles, F1, Controles, Jogador 2, Dispositivo "Automático".
- **SSD:** depois de reiniciar, a regra do udev voltou sozinha (120 e 1). Resolvido.
- **Chiado da música (issue #2 do GitHub), corrigido:** no canal direito, começava sozinho e só passava reabrindo; por isso parecia culpa do renderizador novo (trocar exige reabrir). Era o decodificador do jogo perdendo a conta de um canal. Causa, provas e o que foi descartado: `PLANO_DESEMPENHO.md` T14b. `ps2x_tests`: 463 de 466.
- **Zips da 2.2.1 prontos** em `dist/` (os da 2.2 foram para `dist/v2.2/`), do commit `342c7b2`: Linux 36.511.568 bytes, Windows 362.344.244. Conferidos lendo do disco: íntegros, sem nada do jogo, e com o mesmo código que foi compilado e testado. As pastas portáteis foram refeitas depois do conserto do chiado. Desempenho, luta mais pesada sem limite, 5 medidas de cada: 75,4 antes do conserto, 75,1 depois (oscilação).
- **Falta (usuário):** testar as pastas (ouvir a música uns 10 minutos; controles de verdade no Linux; o `.exe` num Windows de verdade); depois, o push e o release `v2.2.1`. A instalação completa a partir destes zips não foi rodada.

## 30/12 (tarde): qualquer controle, trocar no meio do jogo, teclado sempre

- **O pedido:** funcionar com outros controles (com fio também), trocar de controle, mapear um com outro ligado, tudo igual no online, e o teclado sempre à mão (jogar com ele; F1 e setas no menu). Como funciona, os endereços medidos e as armadilhas: `ARQUITETURA.md` §6, "De quem é cada controle" e "Controles no Windows".
- **O que faltava [medido]:** um USB genérico que o GLFW não conhece (DragonRise `0079:0006`) não mandava botão nenhum no Windows; só o "primeiro" controle ligado valia, então pegar outro não adiantava; mapear um genérico mudava também o de PS4; a seta posta em outro botão fechava a janela; um toque rápido no F1 se perdia num quadro longo; um botão preso deixava o jogo sem ouvir ninguém.
- **Feito, nos dois sistemas:** com uma pessoa só, vale o controle em que ela apertou por último; com duas, cada uma fica com o seu até ele desligar. A captura da aba Controles aceita qualquer controle. F1, setas, Enter, Page Up/Page Down, Esc e Backspace comandam a janela sempre. A dica do canto diz "F1" quando não há controle. **Só no Windows:** os genéricos são lidos, e cada modelo pode ter o próprio mapa (`PS2X_PADG_*`).
- **No Ko-op no mesmo PC,** acabou a troca de personagem de quando o controle do jogador 2 confirmava o menu (15/12): quem confirma é o jogador 1.
- **Testado [medido] com controles simulados, já que não havia nenhum ligado** (`scripts/teste_controles.py`): todos os botões de quatro genéricos diferentes; mapear um com o de PS4 ligado, e o mapa indo com ele para o jogador 2; trocar no meio da luta e ligar um no meio; Ko-op com um desligando; F1 e setas com cada dispositivo escolhido, na luta e carregando; jogar só pelo teclado. **Online, com dois jogos:** troca dos dois lados, só teclado dos dois lados, e a versão nova com a 2.2 publicada como anfitriã e como convidada: 0 dessincronias, e os dois jogos receberam os mesmos botões em todos os quadros. `kProto` continua 8.
- **Com o controle de verdade do usuário:** ele testou no Windows depois e deu certo. **Falta:** controles de verdade dos outros tipos. O Linux foi testado à noite (seção acima).
- **Se um controle não funcionar:** `MKSM_DIAG_CONTROLE=1` no `mksm.ini` e o `controle.log` que aparece ao lado (`ARQUITETURA.md` §6).

## 30/12: controle sem fio no Windows com a Steam aberta

- **O pedido:** no Windows, o controle sem fio de PS4 do usuário (DualShock 4 v2, Bluetooth) não jogava nem mapeava; no Linux, sim. **Causa [medido]:** a Steam passa o controle sem fio para outro formato de mensagem (relatório 0x11; 719 em 4 s, nenhum 0x01), que o DirectInput, usado pelo raylib, não entende: aparece ligado e nenhum botão chega. Fica assim até desligar o controle. O kernel do Linux lê os dois formatos.
- **Correção:** `mksm_controle.cpp`, só no Windows: PS4, PS5 e Switch lidos pela `SDL2.dll` que já ia no pacote; o resto continua no raylib (`ARQUITETURA.md` §6, "Controles no Windows"). Esta correção não mexe no Linux (a da tarde, acima, sim).
- **Testado [medido]:** o controle do usuário aberto pelo código novo com a Steam aberta; com controles simulados, os 17 botões, os gatilhos e os analógicos certos, mapeamento pela janela só com o controle (PS4 e Xbox), dois controles juntos, tirar e pôr, DS4Windows abrindo e fechando no meio. `ps2x_tests`: 463 de 466, as 3 falhas de sempre. O usuário testou depois com o controle de verdade: deu certo.
- **O online continua igual [medido com dois jogos neste PC, um controle de PS4 simulado no anfitrião e um de Xbox no convidado]:** 0 dessincronias e 0 correções em quatro partidas; só o anfitrião comanda nas primeiras telas (o convidado apertou tudo e nada mudou), o L3 do convidado liga o RPG, cada um pega nós na própria árvore com X, e a versão nova joga com a 2.2 publicada. `kProto` continua 8.
- **Levar para o Linux:** `git pull` e o passo 1 da seção de 28/12 com `030629d` no lugar do `e97f1b2`; vale também para a parte da tarde. O PGO não precisa ser refeito (nada do código quente mudou).

## 28/12 (tarde): a 2.2 medida e corrigida no Linux

- **2.2 publicada pelo usuário em 28/12 às 19:15:** tag `v2.2` no commit `030629d`. Conferido no GitHub: os dois zips têm o mesmo sha256 dos de `dist/`, o texto é o `notas/release_2.2.md` inteiro e os links do README já entregam a 2.2.
- **O que veio do Windows não piorou o Linux, melhorou [medido]:** mesma rotina com o executável de 23/12 e o novo (perfil do PGO refeito). Luta mais pesada (`luta_kitana_mileena_jade.bin`), sem limite, 3 pares alternados: 70,1 / 70,9 / 71,7 → 78,0 / 76,9 / 76,9 passos do jogo por segundo (**+9%**). Menus e cena do Raiden (R5, sem limite), até 4.000 vblanks: 31,2 → 29,5 s. Com o limite de 60, os dois ficam em 60 na luta e a imagem nova chega à tela mais regular (14,0 ms contra 14,8–18,4); na cena da chegada do Raiden, o antigo caía para 51–57 e o novo segura 59–60. `ps2x_tests`: 463 passam e as 3 falhas conhecidas. As 19 cenas gravadas, nos dois renderizadores: iguais, menos o texto da pausa (agora sem letras cortadas, de propósito) e três cenas em que o renderizador antigo do processador dava um resultado diferente a cada rodada; o novo dá sempre o mesmo.
- **Defeito achado: o zip do Linux compilava o motor em `-O1`.** O `scripts/instalar.sh` não passava `PS2X_OPTIMIZE_RUNTIME_LIB=ON` (o instalador do Windows passa desde 17/11). Na luta pesada, com o motor compilado como o zip compila: 2.1.1 62,7 / 61,2; 2.2 sem a correção 61,2 / 64,7; **com ela 72,7 / 74,8 (+19% sobre a 2.1.1)**. Quem instalou pelo zip do Linux até a 2.1.1 jogava raspando nos 60.
- **Defeito achado: sem Vulkan, as quatro faixas de desenho dividiam um núcleo só (só no Linux).** Thread nova herda a afinidade de quem a criou, e o `GSWorker` se fixava antes de criá-las (`ARQUITETURA.md` §2, "Afinidade"). `luta_telhado_lenta.gsr`: 1.113 → 74 ms por quadro, mesmos bits; no jogo, na luta mais pesada, ~2 → 6–11 imagens por segundo, e 40–60 nos menus.
- **PC fraco no Linux** (2 núcleos/4 threads, Intel HD 630, 1x), mesma luta: 47,5 → 60,0 passos por segundo (antes, câmera lenta), mostrando ~36 imagens.
- **Online no Linux [medido com dois jogos neste PC, 2 núcleos cada]:** conecta só com o convite, pelos serviços públicos e com o roteador simulado; Ko-op com RPG de 2 min 45 s com os dois pegando nós (18 → 17 pontos): memórias iguais em todas as 6.750 leituras, 0 dessincronias. **O defeito de 23/12 está consertado também aqui:** fechando a janela de qualquer lado, ele sai em ~0,3 s e o outro segue sozinho a 60.
- **Windows no Wine, com o perfil do PGO refeito [medido]:** mesma luta sem limite, `.exe` de 23/12 contra o novo: 47,5 → 52,2 e 44,2 → 52,8 (o navegador do usuário aberto nos dois; por isso abaixo dos 56 de antes). Linux (anfitrião) com o `.exe` (convidado), só com o convite: 3.150 leituras com as memórias iguais, 0 dessincronias.
- **Instalação pelo pacote:** o recompilador compilado do checkout limpo com os patches gera os 13.654 arquivos iguais aos do build daqui.
- **Pastas portáteis refeitas** (`portatil/MKSM-linux` e `portatil/MKSM-windows`), saves e `mksm.ini` do usuário intactos, só com o comentário novo do `PS2X_DRAW_SKIP`. Testadas de uma cópia em outro lugar, com espaço no caminho: a do Linux carrega o save do slot 1 do usuário (a GALINHA, RPG nível 9), a do Windows abre pelo `Jogar.bat` no Wine. A cópia da partição do Windows **não** foi atualizada.
- **SSD: aconteceu de novo.** Copiando a pasta portátil, o `sda` parou 36 s e o kernel perdeu a gravação do executável (`I/O error ... potential data loss`): o arquivo ficou ilegível e foi regravado e conferido. A regra do udev **não estava valendo** (`/sys/block/sda/device/timeout` 30 e `queue_depth` 32), porque o arquivo se chamava `60-bx500.rules`. **O usuário renomeou para `99-bx500.rules` às 19h e os valores agora são 120 e 1**; conferido em 30/12, depois de reiniciar: voltam sozinhos. (O `udevadm test` sem senha não serve para conferir: ele não consegue ler o modelo do disco e diz que a regra falhou.) Depois de gravação grande, continue olhando `journalctl -k | grep "I/O error"` e conferindo com `dd iflag=direct` (o cache da memória esconde o estrago).
- **Achados que ficaram (já eram assim antes da 2.2):** a etiqueta "RPG · Nível N" não aparece na tela Load Game (o `loadScreen` espera 9 em `0x5B9990` e `0x5D5448`; hoje os dois valem 85, em inglês e em português); e com `PS2X_GS_HW=0` a janela fica preta ~67 s na primeira vez, enquanto o driver da NVIDIA compila o shader (depois, 3 s).

## 28/12: RPG no online, um código só, PC fraco (versão 2.2, feita no Windows)

- **Pedidos do usuário (27/12):** o RPG não funcionava no online; "conectando" para sempre entre Linux e Windows; o jogo liso em **PC fraco**. No caminho: só o anfitrião aperta nas primeiras telas, o L3 do jogador 2 também liga o RPG, sai a defesa contínua do direcional para cima, poder extra só no L3 (escolhido na árvore), uma opção abaixo do Mínimo. Tarefas, números e como cada coisa foi testada: `PLANO_WINDOWS_ONLINE.md`.
- **Online [medido com dois jogos]:** todos os 744 nós da árvore entram (o número viajava em 1 byte); a árvore e os lutadores novos do anfitrião vão junto; um código de convite só, com ponto de encontro em três serviços MQTT públicos (cifrado); a tela de espera diz o que está acontecendo; o firewall do Windows é pedido até aceitar; quem fecha avisa, e o outro segue sozinho a 60. `kProto` 8: a 2.1.1 e a 2.2 não jogam juntas.
- **PC fraco [medido]:** quando não dá tempo de desenhar, o jogo pula desenhos em vez de ficar em câmera lenta (`PS2X_DRAW_SKIP`, `ARQUITETURA.md` §4). Na luta mais pesada (`luta_kitana_mileena_jade.bin`), passos do jogo por segundo: GTX 1050 57,7 → 60,0; Intel HD 630 com 2 núcleos 42,5 → 60,0 (51 imagens por segundo); sem Vulkan com 2 núcleos 3,9 → 60,1 (6,4 imagens; nos menus, 30 a 39). Predefinições Alto, Médio, Mínimo e PC fraco (30 imagens/s). O renderizador da CPU ficou 3 a 4 vezes mais rápido (fase 75 → 20 ms por quadro, menu 58 → 16), com a imagem igual nas 20 cenas gravadas.
- **Corrigido junto:** imagem com quadrados e riscos na placa Intel (barreiras do Vulkan); a queda de 1 em 9 ao carregar um save state (os JITs da VU0 e da VU1 gravavam na mesma memória sem trava; pode explicar também paradas raras da W8, nos dois sistemas); pasta do jogo com acento no Windows; o `Instalar.bat` avisa na hora quando a pasta tem espaço ou acento (o GCC do kit falhava no meio).
- **Aba RPG do menu (28/12):** com uns 25 pontos ou mais na árvore, a lista de habilidades (uma por linha) passava da altura da tela e levava junto o nome das abas e o "Fechar"; agora vão várias em cada linha, e cabe até com a árvore do nível 100. O nome das abas não fica mais embaixo da dica "L1/R1". Fotos nos três idiomas.
- **Testes:** `ps2x_tests` 466 no total, 463 passam e as 3 falhas conhecidas; código do Linux só com a sintaxe conferida (não há Linux neste PC).

### Levar para o Linux e publicar (na ordem; feito em 28/12, ver a seção de cima; falta o teste com um amigo)

1. `git pull` na pasta principal (branch `main`; no worktree do `personagens-golpes`, depois, `git merge --ff-only main`) e trocar o patch velho pelo novo na árvore do `PS2Recomp` (nunca `git checkout` nela). O primeiro comando só passa se a árvore for igual ao patch do `e97f1b2`; se reclamar, rode antes o `scripts/atualizar_patches.sh` numa cópia e veja o que difere:

```bash
git show e97f1b2:patches/runtime_atual.diff | git -C PS2Recomp apply -R
git -C PS2Recomp apply "$PWD/patches/runtime_atual.diff"
grep -vE '^\s*(#|$)' patches/arquivos.txt | while read -r f d; do rsync -c "patches/$f" "PS2Recomp/$d/"; done
```

2. **Antes de compilar, guarde o executável antigo** (`cp PS2Recomp/out/build/ps2xRuntime/ps2EntryRunner /tmp/antigo`, e o `ps2x_gs_replay`): é com ele que se compara. Só recompila o runtime (nenhum cabeçalho do `ps2_runtime.h` mudou).
3. PGO dos dois sistemas de novo, porque o código quente mudou: `scripts/pgo_runtime.sh` e `scripts/pgo_windows.sh`. Sem isso a comparação engana: o GCC joga fora o perfil das funções mudadas.
4. **O Linux não pode perder:** R5, 3 pares alternados (antigo, novo), e `ps2x_gs_replay gsrec/<cena>.gsr --repeat 20` nos dois. `ps2x_tests`: 463 passam.
5. Zips pelo roteiro "Publicar uma versão", texto em `notas/release_2.2.md`, e o teste com um amigo.

## 23/12 (tarde): Sonya com o Jax no R1 + bola, dano dos golpes emprestados e sequência no ar

- **Pedidos do usuário (teste na pasta portátil):** R1 + bola da Sonya com o golpe do Jax no lugar do giro do Kung Lao; os especiais dela "dando um pouquinho dano"; especiais do Jax sem som; golpes no ar só com o primeiro acerto; o Kleber sem o som dos golpes do Liu Kang.
- **Feito [medido]:** R1 + bola = quadrado do Jax (30 em cada Oni que pega); golpe emprestado de lutador de fora do Versus bate 1,5× na história, como os chefes jogáveis (triângulo do Jax 10 → 15, bola 9 → 14, quadrado 20 → 30); a sequência no ar com os golpes do Kung Lao volta a sair (a Sonya dá 3 golpes no ar, como o Kung Lao: os eventos do golpe emprestado são lidos agora na tabela do dono da animação, `ARQUITETURA.md` §5). Conferido: agarrão do Kintaro 81 igual ao de antes, Ko-op online de duas Sonyas sem dessincronia, autoteste do RPG com as 4 trocas da Sonya, testes 462/3 e replays iguais.
- **Versões:** a 2.1 foi publicada pelo usuário às 11:51 com os zips de antes destas mudanças (commit `5aa406f`, online no protocolo 6; os links `latest` já entregam a 2.1). Estas mudanças são a 2.1.1 (zips em `dist/`, do commit `0ca8a0f`, protocolo 7; `notas/release_2.1.1.md`). Os zips publicados da 2.1 só existem no GitHub (os de `dist/` foram refeitos por cima).
- **Online em dois PCs (teste do usuário):** Linux com Linux na rede de casa, a mesma pasta portátil: conectou e jogou depois de liberar a porta UDP 47800 no `ufw` do anfitrião (sem isso, o convidado ficava em "conectando"). O `jogar-online.sh hospedar` avisa do firewall; LEIA-ME e README explicam. Defeito: fechar o jogo de um lado derruba o anfitrião (`PLANO_ONLINE.md` O8).
- **Em aberto:** o som dos especiais do Jax (as animações dele não têm eventos; o som dele sai por outro caminho) e o Kleber sem som (não reproduzido: os mesmos sons do Liu Kang nos testes da sala `0x62`).

## 23/12 (manhã): Sonya com L2, aviso de versão no online, pastas portáteis e planos conferidos

- **Sonya: L2 + quadrado = quadrado do Jax** (pedido do usuário) [medido]: `{75, "L2Q", "74_Q"}` nas trocas de fábrica; o `GOLPE_*` aceita `L2` no botão de quem recebe (`L2Q`, `L2T`, `L2O`), pelo `hookMatch`, como o L2 dos lutadores novos. Na sala `0x62`, o L2 + quadrado repetido tirou de 40 a 80 de vida de cada um dos dois Onis em duas rodadas (sem golpe: 150/150). A Sonya não tem golpes próprios escondidos: o arquivo de animações dela só tem a parada e uma pose ajoelhada (`MODDING.md` §5, "Arquivo de animações `.rtt`").
- **Online: versão diferente avisa na tela** (`PLANO_ONLINE.md` O6) [medido]: antes, o convidado de outra versão ficava em "conectando" sem saber por quê. Com um executável temporário de protocolo 5 contra o de 6, as duas janelas mostram o aviso; com a mesma versão, Ko-op de 75 s Linux–Linux e de 100 s entre a pasta do Linux e o `.exe` novo no Wine, memórias iguais em todas as leituras.
- **Pastas portáteis atualizadas (as três):** `portatil/MKSM-linux`, `portatil/MKSM-windows` e a cópia na partição do Windows (`/run/media/valk/extra/ESD/ShaolinMonksRPG-Windows/portatil/MKSM-windows`, que estava na 2.0: executável, atalhos, LEIA-ME, idiomas e o save da luta pesada para o `Medir-automatico.bat`; os saves e o `mksm.ini` do usuário ficaram). O LEIA-ME delas ganhou o Ko-op online e o número certo de lutadores (73 do jogo, mais os novos); os comentários dos três `mksm.ini` foram trocados pelos atuais, com as configurações do usuário iguais e na mesma ordem; o `__pycache__` do Python não vai mais para `personagens/`.
- **Planos conferidos:** o que estava feito e desmarcado foi marcado e o que não precisa mais foi fechado com o motivo; o `ROTEIRO.md` tem a situação de hoje (seção 0) e a lista de testes do usuário (seção 0b).
- **Limpeza:** arquivos de backup velhos da árvore do runtime (`mksm_rpg.cpp.antes_*`, `*.orig`, `*.bak`, `vif1_original.cpp`, nenhum compilado) foram para a lixeira.

## 23/12 (madrugada): online no máximo de desempenho

- **Pedido do usuário:** "online tem que funcionar inclusive com máximo de desempenho possível".
- **Custo do modo online [medido]:** luta pesada (sala `0xC3`, sem limite de velocidade, 3 pares alternados): modo determinístico 70,8 vsyncs/s contra 71,9 do offline, dentro do ruído; no `perf`, quem limita são as threads do GS e da VU1 (a GameThread é ~17% das amostras, as vozes do SPU2 ~0,2%). Ajustes pequenos, só no modo online (`PLANO_ONLINE.md` O5): vozes do SPU2 de uma vez no próximo acesso do IOP ao SPU2; hash dos 32 MB uma fatia por quadro (sem o tranco de 1,5 ms por segundo); treino do PGO com uma sessão online. Executável de 22/12 contra o novo no modo determinístico: 70,2 contra 68,7 de média, ruído (o novo perdeu só quando foi o segundo do par).
- **Pulo de quadro combinado [medido]:** o modo determinístico não pulava quadro, e um PC que não dava conta dos 60 punha os dois em câmera lenta. O PC atrasado pede, junto com os botões, para passar 1 + os vblanks inteiros de atraso, e os dois passam o maior pedido no mesmo quadro (`ARQUITETURA.md` §2). Com dois jogos neste PC (~26 quadros/s cada): de 28 para ~60 vblanks/s, como o offline; memórias iguais leitura a leitura. A primeira versão (um vblank só) não mudava nada: o jogo usa o vblank passado como o do fim do quadro.
- **Linux contra Windows (Wine) com os executáveis finais [medido]:** Ko-op de 4 min em lockstep, memórias iguais em todas as 7.200 leituras, 0 dessincronias, os mesmos pulos combinados nos dois.
- **Atraso automático no meio da partida [medido]:** cada PC cuida do seu (a cada 2 s, pela segunda pior ida e volta; sobe de uma vez, desce depois de 10 s). Com a rede simulada piorando de 30 para 160 ms aos 90 s: 2 → 7 quadros no primeiro ajuste, ~4 s de esperas na troca, memórias iguais.
- **Sonya com golpes do Jax (`PLANO_AJUSTES.md` A4) [medido]:** no modo determinístico (o Oni da sala `0x61` chega igual em todas as rodadas), o triângulo do Jax emprestado tira 100 de vida do Oni; o da Jade não acerta (bate com a arma). A divisão que o usuário pediu em 03/12 entrou de fábrica: R1 + quadrado e R1 + triângulo do Jax, R1 + bola de volta ao especial do Kung Lao.
- **Lutador novo escolhe a região da árvore** (`regiao=` no registro; `PLANO_LUTADORES_NOVOS.md` L5) [medido]: o Kleber com `regiao=espirito` abre a árvore em Espírito.
- **Dois lutadores novos na mesma vaga no Ko-op [medido]:** Kleber (92) e Seu Siriguejo (93), os dois na vaga 0, aparecem cada um com o seu modelo; o nome no HUD e no mapa é um só (o texto da vaga).
- **`mksm_rpg.cpp` dividido (`ROTEIRO.md` Q4):** reserva e jogadores escondidos em `mksm_reserva.inc`, casador de golpes em `mksm_casador.inc` (mesma unidade de compilação); o teste determinístico da Sonya deu o mesmo resultado de antes.
- **Desempenho offline sem mudança [medido]:** roteiro R5 (relógio de leituras, sem limite de velocidade), tempo até 12.000 vblanks, 3 pares alternados, Linux com o perfil do PGO refeito: executável de 22/12 106,3 / 105,4 / 106,2 s (média 106,0), o de agora 106,5 / 102,7 / 108,9 s (média 106,0); com o código final (Sonya, região, divisão do `mksm_rpg.cpp`) e o perfil refeito de novo, outra série: 110,1 / 109,1 / 106,7 contra 109,7 / 109,1 / 106,8 (médias 108,6 e 108,5; o notebook mais quente). Windows no Wine, perfil do PGO com a sessão online: 137,0 / 134,6 / 135,3 contra 137,6 / 135,7 / 134,4 (médias 135,6 e 135,9). Com o `.exe` final (perfil refeito com o código final): 133,9 / 135,2 / 136,0 contra 132,6 / 134,4 / 130,6 (médias 135,0 e 132,5: sem perda; o final ganhou nos três pares).

## 22/12 (noite): online pela aba do F1, rede simulada e ritmo

- **Aba Online na janela do F1 (`PLANO_ONLINE.md` O6):** Hospedar e Entrar reiniciam o jogo já no modo online (`mksm_online::reiniciar`: `execv` no Linux, `CreateProcessW` no Windows); Entrar pede o código de convite na tela de espera (Ctrl+V). Os atalhos `jogar-online.sh` e `Jogar-online.bat` também deixam o jogo pedir. **[medido]** pelo roteiro da janela, o jogo reinicia hospedando; `CODIGO=2 scripts/teste_online.sh`: conecta e joga 3 min com as memórias iguais.
- **Rede simulada (`MKSM_ONLINE_TESTE_REDE`, O3/O5) [medido]:** 30, 80 e 160 ms de ida e volta com 2, 5 e 10% de perda: atraso de 2, 4 e 7 quadros, 0 dessincronias, memórias iguais em todas as leituras.
- **Ritmo (O5):** depois de esperar o outro PC, o relógio do vblank não corre para recuperar, e o PC à frente estica o vblank até 4 ms. **[medido]** sem efeito com os dois a 60; com o convidado bem mais lento, o pior intervalo máximo do anfitrião caiu de 92 para 59 ms, memórias iguais.
- **Desempenho offline sem mudança [medido]:** roteiro R5 (relógio de leituras, sem limite de velocidade), tempo até 12.000 vblanks, 3 pares alternados. Linux com o perfil do PGO refeito: executável da tarde 105,8 s, o de agora 105,2 s (ruído). Windows no Wine, com o perfil do PGO refeito também: 135,0 s e 134,5 s. A aba também reinicia o jogo na pasta portátil do Linux (o `execv` passa pelo ld-linux da pasta) e no `.exe` pelo Wine (o processo novo herda a saída e o log).
- **Esc não fecha mais o jogo** (`SetExitKey(KEY_NULL)`): era a tecla de sair do raylib e fechava tudo quando se apertava Esc para fechar a janela R3/F1.
- **Portáteis:** a pasta Linux usa links físicos para o `extraido_full`, como a do Windows (3,3 GB a menos); copiar a pasta para outro PC leva o conteúdo (testado copiando as duas para o `/tmp` e rodando o jogo das cópias). Save novo da luta pesada para a medida do Windows: `capturas/savestates/luta_kitana_mileena_jade.bin` (Linux 71,7 contra Wine 56,4 vsyncs/s sem limite).
- **SSD:** a regra do udev não valia no boot (o `60-bx500.rules` roda antes do `60-persistent-storage.rules`, que dá o modelo do disco); renomear para `99-bx500.rules` resolve (comando passado ao usuário em 22/12; conferir com `cat /sys/block/sda/device/timeout` depois de reiniciar: 120).

## 22/12: Ko-op online em lockstep (primeira versão, Linux) e o SSD

- **Online (`PLANO_ONLINE.md` O1–O3):** `MKSM_ONLINE=hospedar` num PC e `MKSM_ONLINE=entrar:<endereço>` no outro (no `mksm.ini` ou no ambiente); os dois abrem o jogo e ele começa junto, do boot, com o controle do anfitrião no jogador 1 e o do convidado no 2. Só os botões viajam (UDP, porta 47800), com 2 quadros de atraso. O convidado recebe do anfitrião, antes de o jogo começar, as configurações que mudam o jogo e o cartão de memória com os perfis do RPG (numa pasta `online_sessao/`, sem tocar no dele). **[medido]** Ko-op de 10 min com dois jogos no mesmo PC: 248 hashes conferidos, 0 dessincronias, memórias iguais nas 15.100 leituras do controle.
- **O que impedia (achado e consertado, `ARQUITETURA.md` §4):** a principal causa era um HACK antigo que simula o `sceCdCallback` da CRI na thread da janela, em tempo real; também as vozes do SPU2 na thread de áudio, a espera ociosa e os prazos do escalonador decididos pelo relógio do PC, e a janela gravando na RAM do jogo (textos, lutadores liberados, widescreen, tela de dificuldade). Tudo atrás de `MKSM_DETERMINISTICO=1` (o online liga sozinho): o jogo normal não muda.
- **Linux contra Windows e internet (22/12, tarde):** o `rand` do jogo e o seno/cosseno dos stubs davam valores diferentes entre a glibc e o MinGW: consertados (`ARQUITETURA.md` §4). **[medido]** Linux contra o `.exe` no Wine, em Ko-op por 5 min: 0 dessincronias, memórias iguais leitura a leitura. Pela internet sem mexer no roteador (O4): código de convite e de resposta (STUN público + perfuração), testado nos dois sentidos (Linux–Linux e Linux–Wine); o convidado mede o ping e escolhe o atraso (O5).
- **Desempenho offline sem mudança [medido]:** mesmo roteiro (R5, relógio de leituras, sem limite de velocidade), tempo até 12.000 vblanks. Linux sem PGO (como o zip compila), 6 pares alternados: 2.0 115,0 s, novo 115,4 s (ruído de ±2,5% entre rodadas). Windows no Wine com o perfil do PGO refeito para o código novo, 3 pares: 2.0 136,7 s, novo 136,0 s. Com o perfil antigo nos dois, o novo parecia 1,7% mais lento: as funções quentes mudadas (`checkpointDue`, `runCycles`) perdiam o PGO. **Ao montar a próxima versão, refazer o perfil do PGO do Windows** (`scripts/pgo_windows.sh`, já refeito em 22/12 neste código).
- **Q4:** os enxertos de golpes saíram do `hookFrame` para `enxertaGolpes()` em `mksm_lutadores.inc` (mesma unidade de compilação, sem mudar o código gerado).
- **SSD do usuário (21/12):** travas em gravação pesada (`ata3 ... WRITE FPDMA QUEUED ... frozen`) perdiam gravações e zeravam arquivos (o primeiro teste de instalação da 2.0 quebrou por isso); SMART limpo. Regra do udev (espera 120 s, fila 1) e limpeza de espaço; depois disso, o teste de instalação do zip 2.0 do Linux passou.

## 17/12: versão 2.0 montada

- Zips em `dist/` (Linux 33 MB, Windows 344 MB), saídos do commit das notas (`notas/release_2.0.md`), com o perfil do PGO do Windows refeito no código de hoje (duas rodadas de treino gravadas). Pastas portáteis montadas com os scripts do worktree. Testes de co-op Shao Kahn + Lagando e Lagando + Shao Kahn: golpes de cada um certos, L2 do Lagando do Kung Lao.
- Falta (usuário): publicar o release no GitHub (tag `v2.0` no `main`, os dois zips, texto das notas) e depois mover os zips para `dist/v2.0/`.

## 16/12 (noite): jogador 2 de fora do Versus com esqueleto errado no co-op

- **Sintoma (achado pelo usuário):** no co-op com alguém de fora do Versus (que carrega o Kung Lao escondido), o jogador 2 chefe animava errado: o Kintaro em pose de T, com os dois braços extras retos; o Shao Kahn com animações trocadas. Vinha de antes (o executável sem as correções de hoje fazia o mesmo).
- **Causa:** os escondidos usam os argumentos da carga do jogador 2, com a vaga de personagem 2 (`a3`), e eram carregados depois dele: a última carga com a vaga ficava com o esqueleto, e o jogador 2 animava com o do Kung Lao.
- **Correção:** no co-op, os escondidos carregam antes do jogador 2; sozinho, depois, como antes (lá o jogador 2 é o Kung Lao escondido do jogo, e o pisão do Kintaro no L3 do Lagando precisa do doador na vaga 2). Medido com prints: Liu Kang + Kintaro, o Kintaro em guarda com os quatro braços (antes, em T); Johnny + Shao Kahn, Kintaro + Sonya, Jade + Liu Kang com as animações de cada um.
- **Limite:** no co-op, golpe de doador escondido cuja continuação depende da vaga 2 (o pisão do Kintaro no L3 do Lagando) só sai inteiro se o doador for o parceiro.

## 16/12 (noite): L3 do Lagando com golpe de outro lutador

- **Continuação do golpe emprestado:** o L3 (R1 + bola do Kintaro) só subia e voltava ao chão de uma vez; a queda com o pisão (`0x7C7`) fica na sublista do nó, que agora vira a lista ativa depois do golpe do doador (no L3 e no L2). Conferido pelo usuário.

- Cada botão do lutador novo pode ter o seu doador: o Kung Lao vem da partida ou da reserva (jogador 3, que agora também entra quando um lutador novo tem golpe dele), e sobra a vaga de doador escondido para outro lutador. Lagando: L2 + quadrado/triângulo/bola do Kung Lao e L3 = R1 + bola do Kintaro. Testado com `scripts/teste_lutador_novo.sh` (agora também aperta o L3; `PARCEIRO=` escolhe o parceiro do co-op): sozinho e co-op com o Kintaro, tudo certo. **Limite:** no co-op com outro parceiro (testado com o Johnny Cage), o Kung Lao entra na reserva e o Kintaro escondido junto dele parava a carga; nesse caso o L3 fica sem efeito (aviso no log) e o L2 funciona.

## 16/12 (noite): Lagando pulando sem parar, golpes do Kung Lao no co-op e Liu Kang carregando o Lagando

- **Causa comum (achada e corrigida):** os lutadores escondidos (o Kung Lao da reserva e os doadores de golpes) usam objetos de inimigo com 0 (Liu Kang) no número do lutador, e funções do jogo que rodam quando o pacote chega gravavam as listas de golpes e as animações deles na posição do **Liu Kang**. Quem é Liu Kang (o Lagando, na vaga dele, e o próprio Liu Kang) ficava com a guarda do Kintaro de doador (pulava sem parar) ou com **todos os golpes do Kung Lao** no co-op com alguém de fora do Versus. Agora o objeto do escondido leva o número dele (`ARQUITETURA.md` §5, "Jogadores escondidos"). Medido: Lagando com o Kintaro de doador fica em guarda no chão; no co-op com o Kintaro, R1 + quadrado, R1 + bola e quadrado são do Liu Kang e o L2 + quadrado do Kung Lao; a Sonya (golpes emprestados do Kung Lao) continua igual.
- **Doador do Lagando:** o **Kung Lao** (aprovado pelo usuário): L2 + quadrado/triângulo/bola = R1 + quadrado/triângulo/bola dele, L3 = R1 + R2. O giro (R1 + bola) não para sozinho, como o do próprio Kung Lao.
- **Liu Kang carregando o Lagando:** num jogo novo sem escolha no painel do L2, o lutador novo do jogo anterior continuava valendo. Agora todo jogo novo zera a escolha.
- **Para os próximos:** `scripts/teste_lutador_novo.sh <número>` testa sozinho com abertura, parado e Ko-op com o Kintaro (`GUIA_PERSONAGEM_NOVO.md` §9).

## 16/12 (noite): Lagando travava sempre que o vídeo de abertura tocava

- **Sintoma:** na pasta portátil, com o Lagando, a tela de LOADING parava (o mesmo `pc=0xE2E2E2E2` de ontem). Nos testes não aparecia: eles pulam a abertura (`MKSM_SKIP_INTRO=1`).
- **Causa:** depois do vídeo de abertura o jogo carrega o jogador 1 na área `0x14`, e não na `0x21`; a correção de ontem só movia a `0x21`/`0x22` para a área de 4 MB, e o pacote de animações do Lagando ficava sem lugar.
- **Correção:** o `hookLoadChar` move a área que vem na carga (se for de jogador, 2,64 MB); o carregamento escondido copia a área do jogador 2 da carga como modelo.
- **Medido:** com a abertura, antes 3 de 3 travavam (também sem o doador; o Liu Kang não trava); depois, 3 de 3 carregam (área `0x14` na de 4 MB) e 2 de 2 pelo `jogar.sh` da pasta portátil. Sem a abertura, 17 de 17 cargas boas antes e 1 de 1 depois. Testes 462/465.

## 16/12: golpes no L2 + botão do lutador novo

- `golpe_l2q/t/o` no registro (Lagando: L2 + quadrado = R1 + quadrado do Kintaro, L2 + triângulo = R1 + triângulo, L2 + bola = R1 + R2). O jogo só usava o L2 + X (esquiva). O doador tem de ser o do L3 (um por sala). Testado por roteiro: os três entram na fila. Falta o usuário ver no jogo se ficam bons no corpo e se acertam (Kintaro é de fora do Versus, A4).

## 16/12: golpe no L3 do lutador novo

- `golpe_l3=<doador>_<botão>` no registro do lutador (Lagando: `81_R1O`, o R1 + bola do Kintaro). O L3 põe o golpe do doador (carregado escondido na sala) na fila do jogador. Só no L3 (o R3 é a câmera). No RPG, a aba RPG põe no L3 o "Golpe especial" ou uma habilidade (o L3 vazio é o golpe). Falta o usuário ver se o golpe fica bom no corpo e se acerta (Kintaro é de fora do Versus, A4).

## 16/12 (manhã): Lagando com 5.000 triângulos, atlas 512 e tronco na coluna

- A pasta portátil ainda travava com o Lagando escolhido pelo L2 da dificuldade: a área de 4 MB agora entra sempre que a área do jogador está no lugar original (antes, só vazia).
- Com a área de 4 MB, 5.000 triângulos e o atlas 512×512 carregam (antes travavam). `--tronco-coluna` no conversor: o tronco segue pelve, abdômen e peito (menos distorção na guarda). Lagando refeito assim (GUIA §8).

## 16/12: travamento do Lagando na carga (causa achada)

- **Sintoma:** com o Lagando, a tela de LOADING parava **às vezes** (imagem parada, som seguindo); os lutadores do jogo nunca.
- **Causa:** a área de memória do jogador (`0x21`, 2,64 MB) enchia. O pacote de animações (~1,5 MB) ficava sem lugar (ponteiro 0), o jogo lia a lista de nomes a partir do endereço 0 e, quando o lixo não tinha um zero cedo, estourava a pilha da thread principal. Achado com um registro na `func_2AE290` (o registro dos nomes) e cópias da RAM: Liu, Kleber, Po e Galinha deixam o pacote em endereços diferentes; o Lagando, em nenhum.
- **Correção:** lutadores novos (92+) carregam numa área de 4 MB nos 32 MB extras (`0x2800000`/`0x2C00000`); a do Kung Lao reserva encolheu de 16 para 8 MB (ele usa ~3,3 MB). Também: leitura do disco que cruza o fim de um pedaço do WAD e entra na área de mod agora recebe os dados do mod (vinha zerada).
- **Medido:** Lagando (3.300 triângulos) carregou 8 de 8 vezes (antes, cerca de metade travava), corre e troca de sala; Raiden (com o Kung Lao escondido) e Kleber carregam.
- **Daqui para frente:** os limites do conversor (95% do espaço do corpo, teto de texturas) vinham dessa área e podem ser revistos com mais triângulos e atlas maior.

## 15/12 (noite): Lulu, 18, Lagando e o que se aprendeu com eles

- **Lutadores novos:** Lulu (98, golpes do Sub-Zero), 18 (99, Shao Kahn, com o elmo e as ombreiras dele por cima, de outro arquivo; trocar a base depois) e Lagando (100, Liu Kang, modelo do próprio usuário). Todos em `personagens/prontos/`.
- **Conversor (todos os de pele refeitos):** costuras soldadas antes de reduzir (a redução abria buracos: via-se através dos braços); regra da perna com o sinal certo (o y do jogo é negativo para cima; as pernas ficavam presas no tronco e não mexiam na corrida); braço ancorado no osso `shoulder` (cotovelo no meio do braço); pesos pela difusão de calor do Blender (`--pesos-blender`); pose A levantada para pose T (`--pose-a`); gola larga fora do braço (`--ombro-mais`); braço do esqueleto na medida do modelo (`--braco-do-modelo`); 256 cores pela libimagequant.
- **Preparo:** `assar_do_original` (cor tirada da malha antes da redução), `uv_pedacos` (atlas em pedaços grandes), `cabeca` (rosto com mais triângulos e pixels), `girar`, `remover`, `texturas`, `uv`, `atlas_tamanho`.
- **Arquivo do modelo cresce** (L9) quando o corpo é o último objeto: a cauda de caixas de colisão aponta para ela mesma e esses ponteiros andam junto. Funciona no Sub-Zero (Lulu com 618 KB). **No Liu Kang, blocos de 2 ossos acima de ~305 KB travam a carga** mesmo crescendo (sem o dragão também; não é a vaga de arquivos nem a soma modelo + texturas): causa não achada. Lagando ficou em 3.300 triângulos.
- **Textura 512×512:** o `p2n.py` faz; no Liu Kang o pacote vai a 275 KB (original 150 KB) e trava: teto de memória de texturas por lutador, onde ele é reservado não foi achado.
- **Bases:** Kintaro (quatro braços) e Shao Kahn (elmo e ombreiras de outro arquivo) não servem por enquanto; Liu Kang e Sub-Zero sim. O Raiden não tem golpes próprios nos dados (um dos 12 que emprestam do Kung Lao).
- **Controles:** "Controle 1/2" = o 1º/2º controle conectado de verdade (o único controle do usuário vinha no número 1 e virava o jogador 2); fora do Ko-op a escolha do jogador 2 no painel não vale.
- **Próximo:** golpe novo no R3 do Lagando (emprestado de um lutador do Versus); o travamento do Liu Kang com mais triângulos e o teto de texturas ficam como investigação (precisam de um build com registros da carga).

## 15/12 (tarde): pasta personagens/ e versão 1.9

- **`personagens/`** (no git, nas pastas portáteis e nos releases): `prontos/<nome>/` (GLB e atlas preparados + `personagem.json` com os argumentos do `lutador_novo.py`; nada do jogo), `novos/` (a pessoa põe o modelo), `adicionar.py` (prepara os novos no Blender, dá o próximo número livre e instala tudo que falta no `mods/` a partir do jogo de quem roda), atalhos `Adicionar personagens.bat` e `adicionar-personagens.sh` (instalam numpy e pillow se faltar), `LEIA.txt` simples. Testado numa pasta como a portátil: os 6 prontos e um modelo novo (98) instalados de uma vez, o 98 carrega no jogo.
- **`scripts/copiar_personagens.sh`** põe a pasta (com o conversor em `personagens/conversor/`) numa pasta de jogo; chamado pelo `empacotar_linux.sh`, `build_windows.sh`; o `instalar.sh` e o `instalar_windows.ps1` rodam o `adicionar.py` no fim (sem Python, avisam).
- Os `mods/` prontos têm o modelo e as texturas do Liu Kang do ISO: não vão para o git nem para os zips; cada um monta os seus.
- Notas: `notas/release_1.9.md`.

## Resumo em 03/12/2026

- **15/12 (lutadores novos, `PLANO_LUTADORES_NOVOS.md`, `GUIA_PERSONAGEM_NOVO.md`):** o **Kleber** (personagem 3D do usuário, uma bala com punhos) é o lutador 92: por dentro é o Liu Kang (golpes, especiais, ar, agarrão e fatality, conferida pelo usuário), só com modelo e textura trocados enquanto ele está escolhido; o Liu Kang não muda e os dois jogam juntos no co-op. Camada de mod do WAD (`mksm_mods.cpp`: `mods/wad/<ID>.bin` e `mods/lutadores/<nome>.txt`, sem tocar nos arquivos do jogo), nome no HUD e no painel, número lembrado no save (`lutadores_mc<n>_slot<k>.ini`), pastas portáteis com o `mods/`. Personagem novo: preparar no Blender e `scripts/lutador_novo.py` (provado também no corpo do Kung Lao). Achados: textura de lutador tem o brilho no alfa (a passada de reflexo soma a própria textura), teto de texturas por lutador, modelos de vários objetos (Liu Kang, Kung Lao) e por que outra vaga com o pacote de um lutador não ganha os golpes dele (`ARQUITETURA.md` §5).
- **12/12 (Shiva com golpes próprios, `PLANO_PERSONAGENS.md` "Shiva"):** quadrado, triângulo e bola com as animações dela (0x3C1, 0x3B4, 0x3BD), acertando: o acerto vem de eventos da animação (`func_345B10`), que as dela não têm; o runtime injeta os do quadrado do Liu Kang nos quadros de golpe (`golpesShiva`). No tutorial: 9, 9 e 12 acertos no Oni. Sem combos nem especiais. Depois do teste do usuário (13/12): quadrado `0x3BE`, triângulo `0x3C0`, bola `0x3BD` (com som de acerto), R1 + botão com outras dela (`0x3BF`, `0x3C8`, `0x3C3`; sem a lista do ar do Kung Lao, que tocava no corpo dela), parada `0x3C6` pela vaga de espera `0x4E8388 + jogador×4`; trocáveis no `mksm.ini` (`SHIVA_Q/T/O/PARADA`).
- **12/12 (árvore):** nós pequenos com a cor do atributo (dano, defesa, vida, roubo, regeneração, XP) e legenda; nó fora de alcance mostra o caminho mais curto (tracejado dourado, `treePlan` no `ps2_runtime.cpp`) e o custo, e o X pega o caminho todo. Testado no jogo: 36 pontos de uma vez até o Espírito.
- **12/12 (idioma, `ARQUITETURA.md` "Idioma"):** "Idioma / Language" na primeira linha do menu Gráfico: inglês (padrão), português e espanhol. Troca na hora as telas do runtime (menu R3, árvore, HUD do RPG) e os textos do próprio jogo: a tabela de 1751 textos em `[0x5E3768]` tem as entradas traduzidas apontadas para cópias em `0x3F00000`. Em português e espanhol: 937 textos do jogo (menus, pausa, menu Start com a ficha do lutador e a lista de golpes, tutoriais, objetivos, avisos, itens, legendas e frases das estátuas, lugares, gritos de MK, dicas, inimigos e créditos); ficam em inglês as falas dos personagens, a narração da história e os nomes de golpes. As falas e a narração (128) saem em `idiomas/falas_<código>.json` para quem tiver os direitos traduzir; o jogo aplica o que estiver preenchido ao abrir. As 128 em português foram traduzidas pelo usuário e estão embutidas no `mksm_idioma_pt.inc` (1065 textos no total). Cada língua é um arquivo `idiomas/<código>.txt`; o runtime grava os modelos e a lista dos textos originais (`jogo_original.txt`, fora do git).
- **12/12 (árvore do RPG maior, ligada e com habilidades ativas, `PLANO_ARVORE.md` T10):** a árvore padrão tem 744 nós: cada trecho tem dois caminhos de 5 pequenos para escolher (atributos diferentes), pontes entre ramos vizinhos e um anel que liga as quatro regiões. 8 pontas liberam habilidades ativas usadas na luta com L3/R3 (duração e recarga, HUD embaixo da barra de vida, botões escolhidos na aba RPG; desde 27/12, só o L3, escolhido na árvore). A aba Árvore navega com direcional ou analógico esquerdo, dá zoom com o analógico direito até a árvore inteira e acende o caminho pego com uma luz que corre até o nó novo. Curva de XP mais barata (400, 480, 560…).
- **11/12 (árvore de passivas do RPG, `PLANO_ARVORE.md`):** os 6 atributos viraram uma árvore de 84 nós em quatro regiões (Sangue, Pedra, Espírito, Fúria), com início pela região do lutador, pontos por nível e por chefe derrotado, chaves com custo (Pacto de Sangue, Pele de Pedra, Último Suspiro, Monge Iluminado, Imortal, Fúria Sem Fim, Carniceiro, Elo de Irmãos) e notáveis; aba Árvore na janela (mapa com zoom, nós que acendem); refazer 1 vez por save e +1 na sala final; inimigos mais fortes por chefe e por moeda. Também: a barra amarela presa com regeneração (rastro do HUD em `0x4BBB5C`). Falta o usuário jogar e balancear.
- **10/12 (força do arremesso):** a cabeça jogada por quem é de fora do Versus agora voa reto e acerta (Jade: Oni 147 → 97, "2 HITS"). A cabeça voando é o ponto 17 da lista de pontos de golpe, que no esqueleto deles fazia um laço; o `throwStep` reescreve o ponto com o voo medido no Liu Kang (`PLANO_PERSONAGENS.md`, "Força do arremesso"). Aprovado pelo usuário com a Jade.
- **10/12 (desempenho, VU1):** luta do Sub-Zero ~46 → ~59 quadros/s no Linux, primeira luta 59,9: o JIT da VU1 repete os laços de vértice dentro do próprio bloco e não chama mais o interpretador para o DIV, a sincronização de Q e o desvio do começo do bloco (`PLANO_CORRECOES.md` §6, `ARQUITETURA.md` §3). Conferido bit a bit contra o interpretador em sete save states.
- **10/12 (lista de golpes, todos):** conferida pela RAM nos 59 lutadores de fora do Versus (especiais iguais aos R1 de cada um, Fatalities do Kung Lao menos Shao Kahn e Goros) e no Versus; README com os 67 lutadores em 100% (pedido do usuário).
- **09/12 (lista de golpes):** no Start + R1, quem não é monge vê só Basic Moves, os especiais que tem (o R2 sempre, sem os níveis do monge) e as Fatalities dele (Versus) ou as do Kung Lao (fatality emprestada), todas à mostra; os 4 monges continuam iguais (`PLANO_PERSONAGENS.md`, último capítulo).
- **09/12 (desempenho do Windows):** buffers reaproveitados nos caminhos de cada quadro (GifArbiter, cadeia de DMA, DIRECT da VIF1, CLUT, imagem da janela), PGO refeito e zeramento em linha no MinGW. Windows do usuário: 56,0 → ~58 na primeira luta e 32,5 → ~38 no Sub-Zero; Linux 59,4 e 44,9 → ~47. Detalhes em `PLANO_WINDOWS.md` (W7) e `PLANO_CORRECOES.md`.

- **História:** as 28 fases, até o Ending: o usuário zerou o jogo com o Johnny Cage, 100% (03/12); a Warrior Shrine também, 100% (README, "Testes das fases"). O HUD que sumia na Wu Shi e a trava da saída da Wu Shi estão resolvidos (`PLANO_CORRECOES.md`).
- **Lutadores que zeram a história:** os 67 em 100% no README (10/12, pedido do usuário); só o Johnny Cage foi zerado do começo ao fim pelo usuário (03/12).
- **Todos os lutadores fora do Versus** (desde 01/12 à noite; antes, só Mileena, Jade, Ermac chefe, Goros, Kintaros e Shao Kahn): R2 pega cabeça, espada e outros itens e faz o agarrão emprestado do Kung Lao (parado e correndo); L1 com a barra cheia abre as fatalities do Kung Lao (no Ko-op os dois, um de cada vez; sem o Kung Lao na partida); os especiais que o R2 e o L1 escondiam têm cópia em R1 + botão nas vagas livres e, nos chefes sem vaga (Goros, Kano, Shang Tsung, Inferno Scorpion, Kintaro 58, Scorpion Boss, Sub-Zero Boss), o "R2 + botão" continua, com o agarrão que espera; os 12 sem golpes usam os golpes e os especiais do Kung Lao; golpe de qualquer lutador em qualquer lutador pelo `mksm.ini` (`GOLPE_*`; de fábrica, R1 + triângulo e R1 + bola da Sonya são do Jax); a defesa do Kintaro 81 conta como defesa (`PLANO_PERSONAGENS.md`, últimos capítulos).
- **RAM de 64 MB:** o Kung Lao é carregado inteiro como "jogador 3" na área `0x60` (`0x2000000`+) quando algum jogador é de fora do Versus e ele não está na partida (`ARQUITETURA.md` §5).
- **Correções do runtime desde a 1.3.2:** DMA em cadeia não corta mais a lista da VU1 em salas pesadas (HUD, brilho e personagens sumindo; personagem invisível no Evil Monastery); heap do jogo até `0x1FF0000`; laço infinito na lista da Jade.
- **06/12 (4):** estátuas mais difíceis (pedido do usuário): Liu Kang → três Shao Kahn; Johnny Cage → Johnny Cage Boss e Stone Johnny Cage juntos; Kano → três Banshee e três Green Tarkata (até 6 chefes por estátua; estado em 0xDD800 até +0x500); o Shokan bate 2× no jogador. Medido no save do usuário.
- **06/12 (3):** 20 inimigos cortados testados como chefe de estátua (pelo usuário): funcionam Banshee, Ninja Wraith, Chan Chan e Green Tarkata; o Wind Boss trava; tabela em `PLANO_PERSONAGENS.md`.
- **06/12 (2):** a câmera de luta volta ao normal depois de vencer os inimigos das estátuas (save do usuário). A estátua do Goro solta um Shokan só.
- **06/12:** estátuas voltam a soltar inimigos depois da luta secreta do Ermac (o gatilho 3 guardava que já tinha disparado; save do usuário em frente ao Goro). Medido: três Shokan e o Shao Kahn.
- **03/12, noite (5):** a estátua da Sonya solta três Jax e a do Goro três Shokan (o Goro de verdade ocupa duas unidades de modelo e não cabe na sala: a estátua dele **travava o jogo** desde a versão anterior; o Kintaro 58 também trava); as frases de luta citam Lagando (a do Raiden: "Raiden and Lagando send Earthrealm warriors for you!"); os chefes nascem em volta do jogador; o Kano foi testado (`PLANO_AJUSTES.md` A9).
- **03/12, noite (4):** a estátua do Raiden solta Johnny Cage, Jax e Sub-Zero juntos e a da Sonya três Sub-Zeros (pedidos do usuário). Cada lutador diferente vai numa vaga da lista de modelos (fila `{vaga, lutador}`), e os originais voltam depois da luta. A 3ª conversa mostra uma frase de luta, trocável no `mksm.ini` (`FRASE_*`). Medido em saves da Warrior Shrine (`PLANO_AJUSTES.md` A9).
- **03/12, noite (3):** estátuas da Warrior Shrine: três interações com a estátua do Liu Kang soltam o Shao Kahn (modelo posto na fila do `modelstream`, definição de aparecimento 15 trocada, gatilho 3 religado e `callspawn` por fora; medido); Goro, Kano e Johnny Cage pelo mesmo caminho; as estátuas continuam respondendo depois da luta do Ermac. Funções dos comandos do roteiro no `PLANO_AJUSTES.md` (A9).
- **03/12, noite (2):** R1 + bola dos 12 sem golpes = bola de fogo do Liu Kang (sugestão do usuário, no lugar do giro do Kung Lao); no Ko-op com o Kung Lao jogando, o parceiro de fora do Versus ganha o gerente do Liu Kang com as finalizações do Kung Lao (medido: fatality e Multality saem de outro gerente); o golpe de inimigo emprestado de lutador carregado escondido continua sem acertar (a colisão nem acontece; pistas no `MODDING.md`); o Liu Kang não tem IA de inimigo no jogo, o que barra a luta da estátua dele (A9).
- **03/12, noite:** o Kintaro 81 e o Ermac chefe largam a arma com o R2 (a negação do R2 próprio deles, que existe por causa do golpe movido para R1 + R2, pegava também as listas de segurar item); A6 fechada pelo critério do usuário (a animação do L1 com a barra cheia basta nos grandes).
- **03/12, tarde (`PLANO_AJUSTES.md`):** o Raiden começa o jogo (o Raiden da história ficava de pé na sala: o roteiro achava o jogador pelo bloco 72; agora ele fica escondido); golpes no ar para os de fora do Versus (a lista do pulo é a vaga `+0x0C`; aponta para a do Kung Lao); Multality e Brutality do Kung Lao para Baraka, Reptile, Kitana e Johnny Cage (medido no Johnny: "MULTALITY", inimigos mortos); a sala da fatality espera a fatality de verdade de quem consegue; golpe de inimigo emprestado de lutador carregado escondido não acerta (o do Versus acerta), então a Sonya e o Noob ganharam a bola de fogo do Liu Kang de fábrica; um doador por sala (o segundo travava a carga); trocas valendo também na Mileena, na Jade, no Ermac chefe e no Kintaro 81. Ferramentas: `MKSM_SALA` (jogo novo direto numa sala: `0x61` tem um Oni), `scripts/teste_fatality.sh`, vida pela estrutura de `obj+0x210` no `ler_savestate.py`. O R2 com arma arremessou a arma no save do usuário (não reproduzido); faltam a fatality no Goro e no Shao Kahn e as estátuas da Warrior Shrine.
- **03/12 (testes do usuário, `testes.docx`):** jogo zerado com o Johnny Cage (100%) e Warrior Shrine 100%; funcionaram a barra enchendo e a fatality emprestada ("muito bom"), o agarrão nos grandes (Kintaro e Shao Kahn), o agarrão que espera, o L1 livre, o agarrão correndo, o portão do arremesso e a mira do item com o Shao Kahn, e os especiais em R1 + botão ("dá para melhorar"). Falharam ou faltam: os golpes do Jax na Sonya aparecem mas não acertam; faltam golpes no ar (pulo + botão) nos de fora do Versus; R1 + bola do Kung Lao fica ruim em alguns corpos (Noob Saibot); o Raiden não começa o jogo (outro Raiden no mapa); a arma pega com o R2 não sai da mão; Multality do Johnny Cage não existe ("golpe errado"). Pedidos: tirar a abertura automática da sala da fatality, golpes à distância para quem não tem, lutas nas estátuas da Warrior Shrine (como a do Ermac). Plano: `PLANO_AJUSTES.md`.
- **02/12, tarde:** trocas de golpe entre lutadores (`GOLPE_<quem>_<botão>=<doador>_<botão>`), com doadores carregados como jogadores 4 e 5 escondidos (áreas `0x61`/`0x62` em `0x3000000`/`0x3800000`); Sonya com R1 + triângulo e R1 + bola do Jax (medido); fatality para os dois no Ko-op (`hookCanFinish`); a lista do Kung Lao da reserva pela vaga registrada pelo jogo; quem está nos jogadores escondidos guardado na RAM em `0xDC000` (`PLANO_PERSONAGENS.md`, último capítulo).
- **02/12, manhã (2):** com o Kung Lao na reserva (Ko-op com outro lutador, ou jogador 2 do save que não é ele), os sem golpes ficavam sem os golpes emprestados: a lista dele não entra na tabela e o pacote tem índices no lugar de endereços; agora o `hookFrame` acha a lista na reserva e troca os índices (`findKungLaoListIn`, `resolveNodeIndices`; medido no Ko-op Sonya + Raiden; substituídos à tarde pela lista que o jogo registra na vaga do índice 2, `donorList`). Inimigo do mesmo tipo: `ownTwin` pula os nós que pedem um segurado que o inimigo não tem (testado com um enxerto falso na lista dos Onis).
- **02/12, manhã:** a barra de fatality não enchia com os golpes próprios de quem não é do Versus (o ganho por acerto é o byte `+0x66` do registro da animação, 0 nas de inimigo); agora 10 por acerto (`giveBarGain`), só para quem está com o gerente de golpes finais emprestado (sem gerente, a barra cheia trava a sala da fatality). Os sem golpes ganham também os especiais do Kung Lao em R1 + quadrado, triângulo e bola, com o nível da loja (medidos no Raiden). As duas Multalities do Kung Lao vêm com o gerente emprestado (Jade). `PLANO_PERSONAGENS.md`, "Conferência de 02/12".
- **02/12, madrugada (conferência):** testes 462/3 (de dentro de `PS2Recomp/`), replays R4 iguais; levantamento dos 59 de fora do Versus com o executável final: todos seguiram depois de golpes, R2 e R1, sem laço nem aviso; Liu Kang, Kung Lao e Sub-Zero sem enxerto; fatality do Kintaro refeita com o executável final (nível e barra gravados no save state: Oni morto, barra a 0, EXP 0→550). Corrigido: os inimigos também passam pelo casador, e um inimigo do mesmo tipo do jogador perdia o golpe próprio de R2 (o agarrão enxertado casava antes e era negado); agora vai para a fila o golpe próprio do mesmo botão (`ownTwin`, com autoteste; falta ver em jogo). Documentação: o L1 é a entrada da fatality, não finaliza chefe; o golpe do L1 do Baraka Boss foi para R2 + quadrado. Depois: as 9 fatalities do Kung Lao funcionam no Kintaro e a 1ª na Jade (só com a moeda da fatality, `save+0x4BE0` ≥ 1, como no jogo); agarrão do Kung Lao pega no corpo do Goro; R1 + bola da Jade solta o golpe do L1 dela; as duas Multalities do Kung Lao também vêm com o gerente emprestado (funcionam na Jade; no Kintaro 81 ninguém morre) (`PLANO_PERSONAGENS.md`, "Conferência de 02/12").
- **01/12, à noite (4):** fatality para os lutadores de fora do Versus: com o Kung Lao fora da partida, o gerente de golpes finais dele (`0x5BB8C8`, bloco em `+0`) passa ao jogador de fora do Versus (o 1 antes do 2) e o `hookFrame` grava o pedido das setas (`0x5BAF20 + 0 = obj+0x68`) com 40 quadros da pose `0x1EF`, que o jogo não grava para quem não é do Versus. Testado com o Kintaro 81 num Oni (nível e barra postos por fora): L1, FINISH HIM, →→→→□, fatality do Kung Lao e +550 de EXP. Falta o usuário: barra enchendo com combo deles e as outras fatalities em outros corpos (`ROTEIRO.md` L7, `PLANO_PERSONAGENS.md`).
- **01/12, à noite (3):** os 12 lutadores sem golpes usam quadrado, triângulo e bola do Kung Lao (cópias dos nós sem condição dele, com os combos dele; testado na Sonya com capturas); o L1 fica livre fora da fatality (golpe do L1 do Baraka Boss, Kitana Boss e Sub-Zero Boss em R1/R2 + botão); R1 + bola da Mileena/Jade/Ermac chefe corrigido (copiava a finalização). Pesquisa: o L1 de "finalizar" é a entrada do FINISH HIM e só funciona para quem tem gerente de golpes finais (os 8 do Versus); fatality para os outros fica no `ROTEIRO.md` L7.
- **01/12, à noite (decisão do usuário):** R2 agarra em todos; os especiais que o R2 escondia ganham cópia em R1 + botão nas vagas livres (`planR1Copies`) e, nos chefes sem vaga (Goros, Kano, Shang Tsung, Inferno Scorpion, Kintaro 58, Scorpion Boss, Sub-Zero Boss), o "R2 + botão" volta com o agarrão que espera (`grabWaitStep`: toque agarra ao soltar, 0,2 s segurando agarra, R2 + botão logo depois solta o especial). R1 + quadrado do Ermac chefe, que nunca saía, corrigido. Agarrão parado e correndo testados no Kintaro 81 num Oni; L1 de finalizar conferido até onde dá sem chefe tonto (`PLANO_PERSONAGENS.md`, último capítulo).
- **01/12, à noite (autônomo):** item, agarrão, agarrão correndo e L1 de finalizar valem para todos os lutadores fora do Versus (`foraVersus`); levantamento automático dos 59 (jogo novo com `MKSM_LUTADOR=n` e save state na primeira sala): enxertos sem laço em todos com lista; Ermac chefe e Johnny Cage Boss não ganhavam nada (lista "segurando" própria) e agora ganham; o L1 de finalizar nunca entrava (conferência de animação em par numa animação que não é em par) e agora entra; os 12 sem golpes ganham o R2; Ko-op com o mesmo lutador não fecha mais laço na lista; como o jogo testa um nó documentado em `MODDING.md` §5. Teste de instalação do zip do Linux 1.4 do zero: passou (~3 h 40, jogo abre a 60 quadros/s; `ROTEIRO.md` §6).
- **01/12, à tarde (autônomo):** agarrão do Kintaro 81 corrigido (a tentativa do Kung Lao não acerta no corpo dele; agora usa a do golpe de segurar dele com o arremesso em par do Kung Lao); agarrão correndo nos lutadores de fora do Versus (o do Kung Lao, na lista de correr); guarda contra laço nas listas de golpes enxertadas (com autoteste); `scripts/ler_savestate.py`; `ROTEIRO.md`. Tudo a testar pelo usuário (`ROTEIRO.md`, R5).
- **Em aberto:** o `PLANO_AJUSTES.md` (o que os testes de 03/12 pediram), os testes que o usuário deixou para depois (`ROTEIRO.md` R5: trocas pelo `mksm.ini`, Ko-op Sonya + Raiden, fatality do jogador 2, fatality no Goro e no Shao Kahn, Ko-op Kintaro 81 + Kung Lao), força do arremesso do item, balanceamento do RPG (D3), luta contra o Sub-Zero lenta (~33–44 quadros/s, `PLANO_CORRECOES.md` §6). Notas da 1.4 (publicada em 01/12, em inglês): `notas/release_1.4.md`; prioridades no `ROTEIRO.md`.
- **Depuração:** save state F5/F6 (ligado por padrão; `MKSM_SAVESTATE=0` desliga) e `MKSM_LUTADOR=81[,1]` (força os lutadores em toda sala montada).

## Resumo em 17/11/2026

- **Nome do projeto: ShaolinMonks RPG.** A janela se chama "Mortal Kombat Shaolin Monks RPG" e usa o dragão do ícone do save (`mc0/BASLUS-21087/game.icn`) como ícone.
- **67 lutadores** na escolha do jogo novo (L2/R2 na tela de dificuldade), testados um a um pelo usuário e em ordem de qualidade: monges e Versus (os únicos com fatality nos dados), com especiais (Shao Kahn, Goro, Kano, Shang Tsung, Inferno Scorpion, Ermac chefe, Kintaro), só golpes (Mileena, Jade, Jax, versões Boss do Versus, inimigos), bugados e sem golpes. Tabela e quem ficou de fora: `PLANO_PERSONAGENS.md` §2c.
- **Ko-op:** o controle 2 tem botões próprios (R3 nele abre a aba Controles dele; a defesa contínua no direcional para cima saiu em 27/12); a aba RPG mostra só o jogador que abriu a janela.
- **Visual:** escolha de lutador e HUD do RPG no estilo do jogo (fonte serifada do sistema em versalete, quadro azul com moldura, barra de XP, aviso de nível novo). O indicador some junto com o HUD do jogo (`0x4D8C20`) e não pisca mais em PC lento.
- **Testes do jogo:** um por vez (dois abertos travam no carregamento ~1 em 4); roteiro até a luta no `ARQUITETURA.md` §6.
- **Distribuição:** release v1.1 no GitHub com `ShaolinMonksRPG-Windows.zip` (kit WinLibs; compila no próprio Windows, sem instalar nada e sem internet) e `ShaolinMonksRPG-Linux.zip` (compila sem internet); instaladores de dois cliques (`Instalar.bat`, `Instalar.sh`). O do Linux foi testado do zero e sem rede; o do Windows, no Wine até o runtime (o recompilador nativo gera o mesmo C++ do Linux).
- **Compatibilidade:** o Windows abre sem Vulkan ou com Vulkan 1.0 e desenha pela CPU; a pasta do Linux roda em CPU sem AVX2 (i7-3770 testado pelo usuário). Todas as telas do runtime seguem os botões e teclas mapeados.
- **Pendências principais:** jogar do começo ao fim (N14/N15), testar o instalador num Windows de verdade, portões de Brutality/Multality com lutadores fora dos 4 clássicos, desempenho dos trechos pesados (N22). A animação parada do Goro fica como está (decisão do usuário).

## Resumo em 16/11/2026

- **Modo RPG implementado** (`PLANO_RPG.md`, `src/lib/mksm_rpg.cpp`): ligado com L3/F2 no Hard de um jogo novo, níveis pelo XP ganho, seis atributos, Desafio RPG, perfil por jogador no Ko-op, aba RPG na janela de opções, nível acima do EXP, tag nos slots do Load Game, dados em `rpg_mc0_slot<n>.ini`. Falta medir em luta (XP, dano causado, Vida, Regeneração, gravar e carregar) e o equilíbrio com o usuário.
- **Windows:** `scripts/build_windows.sh` compila com MinGW-w64 e monta `portatil/MKSM-windows`; roda no Wine. Linux portátil: `scripts/empacotar_linux.sh`.
- **N20 (desempenho):** cutscene 50,6 → 55 quadros/s de média, gameplay ~60.

## Resumo em 15/11/2026

- **Jogável:** abertura e filmes, menus, Goro's Lair (cutscene e gameplay) com imagem como a do original, som e saves. O resto das fases ainda não foi jogado (N14).
- **Imagem:** o renderizador novo por lotes, em 2x com uma thread de desenho, é o padrão desde a N13 (`PS2X_GS_HW=0` volta ao antigo, exato), com mipmap por pixel desde a N04. Menu "Gráfico" (R3 nos menus, F1 a qualquer hora) com resolução interna, 16:9, FXAA, filtro, mistura de campos e renderizador, gravando no `mksm.ini` (N21).
- **Velocidade:** velocidade certa em tudo, sem câmera lenta. Numa GTX 1050, gameplay a ~55–60 quadros/s; dois trechos da cutscene caem para ~35 por alguns segundos nos dois renderizadores (limite da VU1 e do EE, N20). Placa integrada Intel HD 630: ~49 quadros/s com a predefinição "Leve" (números de hoje e predefinições novas na seção de 28/12); sem Vulkan, volta sozinho ao renderizador antigo na CPU.
- **Testes:** `ps2x_tests` com todas as suítes, rodando de dentro de `PS2Recomp/`: 463 passam e 3 falhas conhecidas (`PLANO_DESEMPENHO.md`, R3).
- **Onde ver o resto:** `PLANO_DESEMPENHO.md` (plano ativo, seções 6 e 8), `ARQUITETURA.md` (como funciona), `PLANO_RPG.md` (modo RPG), `MODDING.md` (endereços).
- As seções "Bloqueio atual" e "Histórico" abaixo são de antes do jogo ficar jogável e ficam como registro. "Ambiente", "Estrutura", "Reproduzir do zero", "Rodar e ler logs" e "Fatos do ELF" continuam valendo.

## Objetivo

Gerar uma versão nativa (Windows e Linux) do Mortal Kombat: Shaolin Monks (PS2, USA, SLUS-21087 v1.02) recompilando o ELF para C++ com [PS2Recomp](https://github.com/ran-j/PS2Recomp) (clone sem fork, commit `e563698`). O código da CPU vira C++, mas o runtime ainda emula GS, VU, DMA e IOP. Não é port com renderizador reescrito (isso é o OpenShao, que só roda a versão de Xbox). O PS2Recomp avisa que VU e GS têm desempenho ruim, então jogável não é garantido.

Usuário: Weremir (handle "Lagando"), tem a cópia legítima do jogo.

**Regra legal:** ISO, ELF, `extraido*/`, `output/` (C++ gerado), binários e logs **nunca** vão para o GitHub. Só patches, `sm.toml`, scripts e documentação. Não ajudar a obter ROMs.

**Repositório:** público em `https://github.com/lagando/MKSM` (SSH: `git@github.com:lagando/MKSM.git`).

## Resumo em 11/11/2026

- **Goro's Lair jogável a ~59,5–60 quadros/s** num i7-7700HQ com GTX 1050 (era ~20 no começo de novembro). A janela mostra ~54–55 imagens novas por segundo: o worker do GS e a GPU são a folga que resta.
- O que mais pesou nas últimas rodadas: CLUT carregada na GPU, JIT da VU0 e da IOP, cache das tabelas decodificadas da VU1 e, por fim, **cada thread pesada fixada num núcleo físico** (54 → 59,5).
- Em aberto: os raios de luz (5A.24 do `PLANO.md`, várias hipóteses descartadas com medição), filmes CRI, outras fases.

## Estado atual

| Etapa | Estado |
|---|---|
| Extrair ISO, compilar ferramentas, analisar ELF, gerar `sm.toml`, recompilar (13.651 arquivos, 236 MB), compilar runtime (~3h30, 97 MB) | Feito |
| Bind `libcdvd` (loop em `0x385D80`) | Resolvido: override `mksm-cdvd`, 10 binds guest→HLE |
| Tela magenta | Resolvida: `PMODE`/`SMODE2` e layout de `sceGsDispEnv` |
| **Threads do jogo** | **Resolvido**: `CreateThread` com prio 0 retornava -403 (`KE_ILLEGAL_PRIORITY`). Fix no `EeScheduler.cpp:426`: `params.priority < 0` em vez de `< 1`. Agora ids 2 a 5, `Start -> 0`, `activeThreads=5` [medido, run19] |
| Primeiros `sceCdRead` de dados | Ocorrem: `lbn=0x100000` (`FILELIST.DIR`, 2 setores), `0x100011` (cabeçalho do `GAMEDATA.WAD`, `0x1d` setores), `0x10002d` (1), `0x10002e` (7), `0x100038`, `0x100035`, `0x100036`, `0x1a0328`, `0x1a14c9`, `0x1a33ac`. São pseudo-LBNs dentro da faixa de `GAMEDATA.WAD` (`0x100011` + `0x308b7`) [medido, run22/run24] |
| **Streaming (estágio 5)** | **Avançou**: `func_413878` percorre 16 slots × 0x44 a partir de `0x54FB60`, chama `func_413788` nos ativos; o jogo leu `FILELIST.DIR`, setores do `GAMEDATA.WAD` e o catálogo dos `.SFD` [lido, dis; medido, run24] |
| **Subsistema identificado** | O objeto `0x54FB60` é o **handle CRI ADXF** (`adxf_GetStat`, `adxf_ReadNw`, `adxf_Stop`, `adxf_GetNumReadSct` — strings em `0x5A45xx`/`0x5A47xx`). A tabela de 16 slots **é** a tabela de handles (passo `0x44`) [lido, run25] |
| **Máquina do loader** | `func_2123C8` (poll) **funciona e completa ciclos** 2→3→0 (`status` 2 = lendo, 3 = fim, 1 = parado) continuamente sem travar o heap [medido, run26] |
| **Injeção do callback (HLE)** | `slot[3] = 1` quando `status == 2` e `slot[3] == 0` (`ps2_runtime.cpp`). Continua ativa [medido, run26] |
| **Desbloqueio do Heap / WAD 64-bit** | **Resolvido na run26**: Corrigido branch `BGEZ` de 64 bits em `GetAsyncFileSize` (`0x211900`) e retorno das syscalls `WakeupThread`/`ResumeThread`. Cursor `obj14` não vira mais lixo e buffers de heap (`0x1EDB180`, `0x1E4D940`) alocam perfeitamente [medido, run26] |
| Filme CRI | Roda sem falha, mas tela preta: falta ponte MPEG e relógio de áudio |
| Frontend | Diálogos de save com texto e controle, com `MKSM_SKIP_INTRO=1` (run37); parte do texto quebrada |
| Menu | **Alcançado** (run38, com `MKSM_SKIP_INTRO=1`) |

Chance subjetiva (reavaliar a cada bloqueio): menu 45 a 60%, jogável 5 a 15%, jogo inteiro sem bugs graves menos de 5%. Maior risco: GS/VU numa Intel HD 630.

Para criar mods (personagens, fases, música, menus, trapaças), veja o [`MODDING.md`](MODDING.md).
Plano de ação para velocidade (GPU, RAM e testes mais rápidos): [`PLANO_DESEMPENHO.md`](PLANO_DESEMPENHO.md).
Mapa do sistema (threads, locks, fluxo de um quadro, armadilhas do jogo, gravação/replay de quadros): [`ARQUITETURA.md`](ARQUITETURA.md). IAs: comecem pelo [`CLAUDE.md`](CLAUDE.md).

## Bloqueio atual (run147)

**Goro's Lair jogável na tela:** a corrupção da fase era o fluxo VIF1 desalinhado. Um `DIRECT` com tag IMAGE engolia os VIFcodes seguintes como imagem, e daí vinham MSCAL com endereço absurdo, XGKICK de lixo, microprogramas presos e geometria sumindo. Corrigido, a fase renderiza com HUD, pausa e mapa, e o jogo chega a 2,4%. A VU1 agora roda cada microprograma até o fim, como o VIF real exige. A fase roda a ~20 quadros completos/s (caminho rápido para os sprites do bloom, +35%). O quadrante branco também foi resolvido (run133): o stub `sceGsSetDefClear` estava vazio, então o clear de cor e Z que o `sceGsPutDrawEnv` manda a cada quadro saía zerado, e o rascunho do bloom virava o Z do quadro seguinte. Velocidade (run147): a medida real é vsync/s. O jogo roda a 30 fps no PS2 e aqui fazia 14–19 vsyncs/s na fase. Feedback do bloom em paralelo, spans de triângulo, timers em lote e IOP com `-O3` deram +10–14% no total e ~+24% na fase. Telas verdes de transição corrigidas (seção 5A.21). Detalhes nas seções 5A.15 a 5A.21 do `PLANO.md`.

### Antes (run101)

O jogo passa do loader, entra no filme CRI (`ApStart`, `0x26F918`) e roda 175 s sem falha (`vs=2931`, `dma=11441`). A tela preta é o filme: o decoder nunca recebe vídeo (seção 5A.5 do `PLANO.md`). Com `MKSM_SKIP_INTRO=1` o jogo pula a intro e mostra o primeiro painel real, agora com texto e controle: aviso de autosave, checagem do cartão e o menu No/Yes do save. **Menu principal alcançado na run38.** As listras coloridas são a tela de uma carga longa, não um bug (seção 5A.7). Seleção de personagens em ~2 min, sem piscar e com a imagem preenchendo a janela (seção 5A.9). Texto e magenta corrigidos (seção 5A.10). Desenho paralelo em 4 threads (seção 5A.11). **A primeira fase 3D já renderiza** (seção 5A.12), com branco estourado e textura rasgada. A VU1 agora é recompilada para x86-64 (seção 5A.14), e o limite voltou a ser o desenho. Depois da primeira cena o jogo carrega outra área, com muitas telas corrompidas no caminho. Falta também o filme. Correções da fase: delay slot no fim de função no recompilador (causa do salto para `0x55e25c`) e `sceDmaRecvN` para SPR. O fix `GPR_S64` agora está em todo o código gerado. Detalhes na seção 5A do `PLANO.md`.

## Histórico do bloqueio anterior (run25)

### Histórico curto: run22 → run24 → run25

- **run22**: a máquina ficava no **estado 1**; o HLE terminava a leitura (`status` 2→1) mas `func_2123C8` nunca retornava 0 nem -1.
- **run24**: a injeção de `slot[3] = 1` no runtime destravou o poll e o jogo passou a ler dados reais, mas o cursor `obj14` virava lixo (75777). A conclusão daquela run ("`status` nunca chega a 3") estava **incompleta**.
- **run25**: com um observador novo (`[run:trans]`, que loga **toda** mudança de `status`/`loopState`/`slot[3]`/`obj8`) ficou claro que a máquina **funciona e completa vários ciclos 2→3→0** antes de travar. O travamento final é outro: `status = 1` **com** `loopState = 2`.

### O que o run25 mediu [medido, run25]

Ciclo saudável (repetiu ~5 vezes nos primeiros 60 s):

```
[run:trans] st=2 loopState=2 obj3=1 obj8=0x549190   <- pedido de leitura aceito
[run:trans] st=3 loopState=2 obj3=1 obj8=0x0 cnt=29 <- READEND; callback consumido
[run:trans] st=0 loopState=0 obj3=0 obj8=0x0        <- handle fechado/zerado
```

Transição que antecede o travamento:

```
[run:trans] st=2 loopState=2 ... obj8=0x549190
[run:trans] st=3 loopState=2 ... obj8=0x0 cnt=1 pc=0x4180f0
[run:trans] st=1 loopState=2 obj3=0 obj8=0x0 cnt=0 pc=0x379220
```

E depois disso, **50 s sem nenhuma transição**: `loopState=2`, `loopCursor=0xc34a80`, `objw0=0x101` (`status=1`), `obj3=0`, `obj8=0`, `cnt=0`, `obj4` (`stm`) `=0x53ce10`, `objC=0x2d047`, `obj14=75777`, `pc=0x379220`, ~60 fps de janela mas `vs` quase parado.

Observação lateral: entre os ticks 30 e 540 (~9 s) o PC fica em `0x2130a0` com `loopState=0`; esse spin **se resolve sozinho** e não é o bloqueio.

### Por que `0x379220` não é o bug [lido, dis]

`0x379220` é o **delay slot** de `jal func_378A30` (0x379218). O PC amostrado pertence ao laço externo `0x379218–0x37925c`, que chama a máquina de estados e testa `[0x755AB8] & 1`. O spin é apenas sintoma: enquanto `func_2123C8` devolver "continua", o laço repete.

### Protocolo ADXF, agora sem ambiguidade [lido, dis]

O objeto em `[0x4FADEC]` é o handle **CRI ADXF** `0x54FB60` (o mesmo endereço da tabela de 16 slots × `0x44`): é um array de handles, e o slot 0 é o handle do loader. Strings que confirmam: `adxf_GetStat` (`0x5A4798`), `adxf_ReadNw` (`0x5A45A8`), `adxf_Stop` (`0x5A4608`), `adxf_GetNumReadSct` (`0x5A4768`).

Campos do handle (`0x54FB60` + `i*0x44`):

| Offset | Nome | Papel |
|---|---|---|
| `+0x00` | active | `1` = handle criado |
| `+0x01` | **stat** | `1`=STOP, `2`=READING, `3`=READEND, `4`=READERR |
| `+0x03` | cb flag | flag "processar" que a injeção HLE escreve |
| `+0x04` | stm | ponteiro do decoder (ADXT-like) |
| `+0x08` | sj/callback | objeto de callback pendente (`[+8][4]()` é chamado no fim) |
| `+0x0C` | total | tamanho total em setores |
| `+0x14` | cursor | setores já entregues |
| `+0x20` | cnt | **setores lidos da última transferência** (`adxf_GetNumReadSct`) |
| `+0x2C` | bufsize | `512` |

Funções:

- `func_26F6E0` (via `func_370A98`) = wrapper do jogo para `adxf_GetStat`:
  `s = adxf_GetStat()`; se `s == 4` ou negativo → `-1`; senão `cnt = adxf_GetNumReadSct()` → `[0x678444]`, `[0x678448] = cnt*100/[0x678440]`, e retorna `1` **somente se `s == 3`** (senão `0`).
- `func_413268` = `adxf_ReadNw`: `restante = adxf[0xC] - adxf[0x14]`; se o pedido for menor, usa o pedido; se der `0` → grava `adxf[1] = 3` e retorna; senão zera `adxf[0x20]`, prepara o stm e grava `adxf[1] = 2`.
- `func_413690` = `adxf_Stop`: se `adxf[1]` não for 1 nem 3, finaliza, grava `adxf[0x20]` = bytes lidos, chama `func_413088` (despacha `adxf[8][4]()`) e grava **`adxf[1] = 1`**.
- `func_413128` (via `func_4130F8`) = fecha/destrói o handle: se `adxf[1] == 2` chama `adxf_Stop`; libera `stm` (`adxf[4]`), `memset(adxf, 0, 0x44)`.
- `func_2123C8` (o poll):
  - `loopState == 0` → retorna `0` (nada a fazer);
  - `loopState == 1` → `func_370A70` (`adxf_ReadNw`) e grava `loopState = 2` **sem olhar o retorno**;
  - `loopState == 2` → `func_370A98` (GetStat); se `== 0` retorna (continua esperando); senão `func_370AE8` (fecha handle) e `loopState = 0`.

### Onde está o impasse

O loader só sai do estado 2 quando `status == 3` (ou 4/erro). Se o handle ficar em **`status == 1`** (STOP), `func_26F6E0` devolve `0` para sempre → espera eterna. É exatamente o estado final do run25.

Como `func_2123C8` ignora o retorno de `adxf_ReadNw`, qualquer falha de início (ou parada prematura) vira **deadlock silencioso** em vez de erro. Hipóteses ainda em aberto, ambas compatíveis com o log:

1. O wrapper `func_26F640` (bytes→setores) está pedindo **0 setores** ou um tamanho inconsistente com o cursor (`adxf[0xC]=0x2d047` < `adxf[0x14]=75777`), e `adxf_ReadNw` sai por READEND/erro — e alguém chama `adxf_Stop` em seguida.
2. O callback de conclusão (`adxf[8][4]()`, despachado por `func_413088`/`func_413690`) **para/fecha** o handle antes de o poll observar o `3` (o log mostra `obj8` sendo consumido na mesma transição em que `status` cai para `1`).

### Próximos passos, em ordem

1. **Trace de chamadas no runtime** (dá para pendurar em `dispatchGuestBranch`): logar `0x413268` (`adxf_ReadNw`), `0x413690` (`adxf_Stop`), `0x413128` (fecha handle) e `0x412BA0`/`0x413208` com `a0..a3`, valor de retorno (`$v0`) e `adxf[1]` depois. Objetivo: ver **quem** chama `adxf_Stop` no ciclo ruim e com que argumentos.
2. Logar também `func_26F640` (wrapper bytes→setores) para ver o tamanho pedido e o LBN de cada pedido.
3. Conferir `[0x678440]` (total de setores): no run24 era lixo (`4293920598`), o que estraga `pct` e pode confundir o próprio jogo.
4. **Fix A (fiel ao SDK)**: quando `adxf_ReadNw` falhar/for parado, deixar `adxf[1] = 4` (READERR) em vez de `1`; o loader sai com `-1` e o jogo segue o fluxo de erro em vez de travar.
5. **Fix B (injeção mais restrita)**: só escrever `slot[3]` quando o handle tiver `stm` válido, `status == 2` e callback pendente — hoje a injeção dispara o despachante mesmo em handle parado.

### Despachante de streaming e máquina do loader (referência) [lido, dis]

**Despachante `func_413878`** (e o servidor `func_413208`/`func_413128`):
- Percorre **16 handles** a partir de `0x54FB60` com passo `0x44`. Se `byte0 == 1` (ativo), chama `func_413788(handle)`.
- `func_413788` lê `status = handle[1]`:
  - `status == 2` → `func_417778(handle[4])`, atualiza `handle[1]`. Se o novo status for 3/4, chama `func_413088` (dispara `handle[8][4]()` — o callback pendente).
  - `status == 1` e `handle[3] == 0` → **retorna imediatamente, não faz nada**.
  - `status == 1` e `handle[3] == 1` → `func_4176D0(handle[4])`; se retornar 1, processa (`func_417778`, atualiza `cnt`, chama `func_413088`, `handle[3] = 0`).
- Quem deveria setar `handle[3] = 1` é o callback do CDVD; como ele não rodava, o runtime passou a injetar o flag.

**Máquina de estados `func_378A30`** (bit ocupado em `[0x755AB8]`, estado em `[0x755ABC]`, tabela em `0x592790`):

| Estado | Handler | O que faz |
|---|---|---|
| 0 | `0x378A90` | Init: `func_211878` (requisição), `func_212380`, calcula fim/tamanho |
| 1 | `0x378BF8` | Poll: `func_2123C8`. `0` → estado 2; `-1` → estado 0; outro → repete o estado 1 |
| 2 | `0x378C3C` | `func_467670` (`sceCdRead`) no slot `0x755AC8` → estado 3 |
| 3 | `0x378CA8` | Se `[ptr+0x24]`, chama o callback → estado 4 |
| 4 | `0x378CDC` | Finaliza/reset → estado 0 |

O estado do loader que trava (`loopState`, em `[0x4EF7E0]`) é interno à `func_2123C8` (0 = ocioso, 1 = inicia `adxf_ReadNw`, 2 = espera `status == 3`), e não o `[0x755ABC]` da tabela acima.

## Ambiente do autor

CachyOS (Arch), KDE Wayland, shell **fish**, Konsole. i7-7700HQ, 15,5 GB RAM, 15 GB swap, GTX 1050 Mobile (runtime usa Intel HD 630 via Mesa). GCC 16.2.1, CMake, Ninja, 7zip, Python 3. `/` está ~80% cheio: tudo em `linux_arquivos` (ext4). Ghidra e JDK instalados mas sem uso ainda (Ghidra 12 pode exigir Java 21+; `env JAVA_HOME=/usr/lib/jvm/java-27-openjdk ghidra`).

### Armadilhas do fish (já causaram erro)
- Sem heredoc (`<< EOF`). Para criar arquivo use a ferramenta Write ou `nano`.
- Curinga sem match dá erro: use aspas simples (`--include='*.cpp'`).
- Não use `\n` em `sed` nem em Python dentro de aspas simples ao inserir C++ (vira quebra real, já quebrou o `Thread.cpp` duas vezes). Prefira apagar por número de linha (`sed -i 'N,Md'`) ou editar com a ferramenta Edit.
- O terminal quebra linhas longas coladas: comandos Python longos de uma linha podem falhar com `assert`.

### Armadilhas do `PS2_IF_AGRESSIVE_LOGS`

Macro em `ps2_log.h:189`:
```c
#define PS2_IF_AGRESSIVE_LOGS(code) \
    /* if(AGRESSIVE_LOGS) { code; } */
```
Aceita **1 argumento** (`code`). Por isso:
- **Nunca** colocar `{a, b, c}` com vírgulas dentro — o pré-processador conta como N argumentos e falha (`passou 5 argumentos, mas usa apenas 1`).
- Para zero-init de vetor use `uint32_t jt[5]{};` (sem vírgula), não `{0, 0, 0, 0, 0}`.
- `for (int i = 0; i < 5; ++i)` é OK (`;` não conta).
- Toda declaração (`uint32_t x = ...;`), `for`, `if` deve ficar **antes** do `RUNTIME_LOG(...)`, nunca dentro da cadeia de `<<`.

## Estrutura

Raiz: `/run/media/valk/linux_arquivos/projetos/ShaolinMonks/`

```
Mortal Kombat - Shaolin Monks (USA).iso   original, não mexer
extraido/              ELF + SYSTEM.CNF (7z parcial)
extraido_full/         ISO extraída (~3,5 GB). O runtime usa a pasta do ELF como cdrom0
output/                C++ gerado (não vai pro git); rodar `dis`/grep daqui, da raiz
patches/               snapshot do PS2Recomp (regenerar antes de publicar)
scripts/               extract.sh, recomp.sh, build.sh, run.sh
sm.toml                config do recompilador
PS2Recomp/             repo upstream (não commitado no MKSM; submódulo virá)
  out/build/ps2xRuntime/ps2EntryRunner     binário do runtime
  ps2xRuntime/src/lib/game_overrides_mksm.cpp   override libcdvd (entra via target_sources(ps2EntryRunner))
  ps2xRuntime/src/lib/ps2_runtime.cpp      telemetria [run:tick] (~linhas 2400-2600)
  ps2xRuntime/src/lib/Kernel/Syscalls/Thread.cpp   Create/Start (+ logs [thread:], backup .bak)
  ps2xRuntime/src/lib/Kernel/EeScheduler.cpp       createThread:423, thread principal nasce prio 0 (:144)
  ps2xRuntime/src/lib/Kernel/Syscalls/Helpers/State.h   códigos KE_* (KE_ILLEGAL_PRIORITY=-403)
  ps2xRuntime/src/lib/Kernel/Stubs/{CD.cpp,GS.cpp,MPEG.cpp,IPU.cpp,Helpers/Support.h}
  ps2xIOP/src/                             emulador do IOP e serviços HLE
  run*_raw.log, ps2_log.txt                logs (recriados a cada run)
```

Fora do projeto: `~/mksm-backup/` (cartão de memória antigo, não confirmado como save), `~/.config/fish/functions/dis.fish`.

## Reproduzir do zero (resumo)

O `scripts/instalar.sh` faz isto. Manualmente:

```
# 1. extrair (o sm.toml espera o ELF em extraido/)
7z x "sua.iso" -oextraido_full && mkdir -p extraido && cp extraido_full/SLUS_210.87 extraido/

# 2. PS2Recomp no commit fixado + patches deste repositório
scripts/aplicar_patches.sh

# 3. configurar para GCC (SSE4.1 e sem LTO)
cd PS2Recomp
cmake -S . -B out/build -G Ninja -DCMAKE_BUILD_TYPE=None -DCMAKE_CXX_FLAGS="-msse4.1 -O1 -g0" -DPS2X_NATIVE_ARCH=OFF -DPS2X_OPTIMIZE_RUNTIME_LIB=ON -DPS2X_ENABLE_RUNNER_UNITY_BUILD=OFF -DPS2X_ENABLE_RUNNER_PCH=OFF

# 4. recompilar o ELF (o sm.toml já vem pronto: não rode o ps2_analyzer, ele o reescreve)
cmake --build out/build -j2 --target ps2_recomp && cd ..
./PS2Recomp/out/build/ps2xRecomp/ps2_recomp sm.toml
cp output/*.cpp PS2Recomp/ps2xRuntime/src/runner/ && cp output/*.h PS2Recomp/ps2xRuntime/include/

# 5. build completo (horas; ~5 GB por job)
cmake --build PS2Recomp/out/build -j2 --target ps2EntryRunner
```

Notas: LTO vem de `ps2xRuntime/cmake/ReleaseMode.cmake` (só em Release/RelWithDebInfo), por isso build type `None`. Se aparecer `Killed`/`signal 9` é falta de memória. Edição de um arquivo do runtime = build incremental de minutos.

## Rodar e ler logs

Sempre a partir de `PS2Recomp/`, com o ELF da pasta da ISO extraída (o runtime só aceita o ELF em `argv[1]`, não lê env):

```
cd PS2Recomp
cmake --build out/build -j2 --target ps2EntryRunner 2>&1 | tail -n 5
timeout 200 script -qfc "./out/build/ps2xRuntime/ps2EntryRunner ../extraido_full/SLUS_210.87" runNN_raw.log
tr '\r' '\n' < runNN_raw.log | grep -a "run:tick" | tail -3 | cut -c1-1700
```

`script` é necessário (sem pty o buffer de 4 KB se perde no `timeout`). Use `grep -a`. `timeout 200` e `tail` evitam a última linha truncada. Não deixe o jogo rodando com logs de thread ligados: enche o disco.

Campos do `[run:tick]`:

| Campo | Onde | O que é |
|---|---|---|
| `pc`, `ra`, `sp`, `gp` | registradores debug | PC/Ra/Sp/Gp do guest |
| `dispfb1`, `display1`, `dispfb2`, `display2`, `pmode`, `smode2` | `gs.*` | estado do GS |
| `caller` | `[sp]` | endereço que chamou o leaf atual |
| `loopState`, `loopCursor` | `0x4EF7E0`, `0x4EF7EC` | máquina de estados do loader |
| `obj`, `objw0` | `*0x4FADEC` | ponteiro + word0 do handle ADXF |
| `status` | `obj[1]` (byte) | `1`=STOP, `2`=READING, `3`=READEND, `4`=READERR |
| `obj3` | `obj[3]` (byte) | flag "processar" (não setado = travado) |
| `obj4`, `h8..h5C` | `obj[4]` e `obj[4]+offsets` | `stm` (decoder) e campos internos dele |
| `obj8`, `obj8b`, `objC`, `obj14`, `obj1C` | `obj[+0x8/0xC/0x14/0x1C]` | callback pendente, total (setores), cursor (setores), fim |
| `obj24`, `obj28`, `obj2C`, `obj30` | `obj[+0x24..0x30]` | contadores/parâmetros do handle |
| `jt0..jt4` | `0x592790 + i*4` | tabela de estados da `func_378A30` |
| `busyPtr`, `busyCb`, `busyRes` | `0x755AC8`, `+0x24`, `+0xC` | slot do poll, callback armado, byte count |
| `cnt` | `obj[0x20]` | contador de progresso (0 = travado) |
| `srvCalls`, `srvN`, `srvRuns` | `0x533490/0x534124/0x5341B0` | contadores do servidor de VSync |
| `guard`, `usercb` | `0x53423C/0x534240` | guarda e callback do servidor |
| `cb` | `0x4FADF0` | callback do loop principal |
| `flag4ba0`, `vs` | `0x4F4BA0`, `0x678450` | flags do loop e contador de VSync (congela = travado) |
| `busy`, `busySt` | `0x755AB8`, `0x755ABC` | máquina `func_378A30` (bit ocupado + estado) |
| `idleFlag` | `0x5341D8` | thread 2 idle |
| `lk`, `lkSt`, `l8`, `lC`, `hook` | `0x53D504`... | área de lock/servidor |
| `r8`, `rC`, `r10`, `r14`, `guard5dc` | `0x5504C8`... | registradores do servidor 0x5343xx |
| `pct` | `0x678448` | progresso |
| `activeThreads` | scheduler | threads ativas (5 = OK) |
| `dma`, `gif`, `gsw`, `vif` | contadores | I/O |

O painel de registradores do depurador ImGui não é confiável com o jogo rodando.

`[run:trans]` (novo no run25) loga **uma linha por mudança** de `status`, `loopState`, `slot[3]`/`slotSt` ou `obj8`, com `pc` no momento. É a forma mais barata de ver a ordem real dos eventos do ADXF (o `[run:tick]` só amostra a cada 30 frames). Para desligar, remova o bloco `PS2_IF_AGRESSIVE_LOGS` que começa com "HACK MKSM (diagnóstico run25)" em `ps2_runtime.cpp`.

Variáveis úteis: `MKSM_SKIP_INTRO=1` pula a intro; `MKSM_AUTO_PAD=xs` aperta Cross e Start em ciclo (`d` = baixo); `PS2X_SCREENSHOT_DIR=<pasta>` grava capturas; `PS2X_TRACE=1` liga o rastreador em `ps2_log.txt` (bem lento); `PS2X_PROFILE=<s>` grava `ps2_profile.txt`.

## Diagnóstico: comandos úteis (da raiz do projeto)

```
dis 0x4145a8 40                       # função recompilada que contém o endereço (omite alguns delay slots)
dis 0x413878 100                      # despachante de streaming (16 slots × 0x44 em 0x54FB60)
dis 0x413788 100                      # trata o slot (status 1/2)
dis 0x378A30 150                      # máquina de estados do loader
dis 0x378BF8 80                       # state 1 (poll) — o que trava
dis 0x2123C8 100                      # função do poll (loopState interno)
dis 0x26F6E0 120                      # wrapper do jogo p/ adxf_GetStat (3=done, 4=-1)
dis 0x413BE8 40                       # adxf_GetStat (retorna handle[1])
dis 0x413268 120                      # adxf_ReadNw (grava status 2 ou 3)
dis 0x413690 140                      # adxf_Stop (grava status 1 e despacha callback)
dis 0x413128 120                      # fecha/destrói handle (memset 0x44)
dis 0x4130F8 40                       # wrapper com lock do fecha-handle
grep -l "0x44C808u" output/sub_*.cpp  # quem chama (só jal direto)
grep -n -m1 ">> sub_00415380" PS2Recomp/ps2_log.txt   # primeira aparição no rastreador
grep -c "PS2_FUNCTION_LOG_TRACKER" output/sub_XXXX.cpp   # usa rastreador? (0 não vale)
```

Função fish `dis` (em `~/.config/fish/functions/dis.fish`, `funcsave dis`):

```
function dis
    python3 -c 'import glob,re,sys; t=int(sys.argv[1],16); fs=[(int(re.search(r"sub_([0-9A-Fa-f]+)_",f).group(1),16),f) for f in glob.glob("/run/media/valk/linux_arquivos/projetos/ShaolinMonks/output/sub_*.cpp")]; s=max(x for x in fs if x[0]<=t); L=[l.rstrip()[:100] for l in open(s[1]) if l.startswith("    // 0x")]; print(s[1]); print("\n".join(L[:int(sys.argv[2])]))' $argv
end
```

Regras de leitura do rastreador: `grep -c` conta **linhas** (cada chamada gera `>>` e `<<`, dividir por 2). Wrappers gerados com `#ifdef _DEBUG` (ex.: `sub_00480BE0`, `sub_00480D48`) **não** aparecem no rastro. Preferir `fprintf` temporário no runtime a depender do rastreador.

## Fatos do ELF e runtime (úteis para qualquer próxima investigação)

- ELF stripped, entrada `0x11c070`, segmento `0x100000-0x780898`. Endereços valem só para este ELF.
- Dois conjuntos de funções de thread: stubs de syscall puro (`0x47FC60` CreateThread, `0x47FD70` iReferThreadStatus, `0x47FDD0` syscall `0x37`...; passo 0x10 por número de syscall, [memória]) e a biblioteca do SDK (`InitThread@0x480AF0`, `iWakeupThread@0x480BE0`, `StartThread@0x480D48` em `stubs` do `sm.toml`, trocadas por HLE). O jogo usa `StartThread@0x480D48` e `iWakeupThread@0x480BE0`.
- Códigos de erro: `KE_ILLEGAL_PRIORITY=-403`, `KE_UNKNOWN_THID` e outros em `Syscalls/Helpers/State.h`. -407 é o retorno de `SuspendThread` em id inválido.
- Pseudo-LBN: `kCdPseudoLbnStart=0x00100000` (`Support.h:7`). A ISO tem `0x1A0B10` setores, então haveria colisão se `cdImage` fosse configurado; nesse caso subir para `0x00800000`. Hoje `cdImage` nunca é configurado e só pseudo-LBNs de `sceCdSearchFile` resolvem.
- `FILELIST.DIR` é texto (286 bytes). 16 arquivos catalogados: `FILELIST.DIR`, `WADCRC.BIN`, `GAMEDATA.WAD`..`WAJ`, 7 `.SFD` em `FRONT\MOVIES`.
- A tela magenta era o fallback do runtime (`UploadFrame`), não desenho do jogo.
- `ps2_runtime` é `STATIC` sem `WHOLE_ARCHIVE`: overrides precisam entrar em `target_sources(ps2EntryRunner PRIVATE ...)`.
- O jogo tem módulo de FMV próprio (`sceMpeg*` chamados só de `0x446xxx`-`0x44Axxx`) que **nunca** foi chamado até agora. O objeto `0x4FADEC` **não** é player de vídeo: é o handle do **CRI ADXF** em `0x54FB60` (confirmado pelas strings `adxf_*` e pelo layout de `0x44` bytes).
- Servidor de VSync `0x4153A0` (dentro do arquivo `sub_00415380`): roda a cada VSync, percorre 3 slots de handles (`~0x5341BC/C0/C4`, flags `~0x534168/6C/70`, endereços aproximados), chama `0x414938(handle)` (consulta `iReferThreadStatus`, se status for 4 ou 0xC [memória] chama `iWakeupThread`). Os handles agora são ids válidos de thread.
- Duas tabelas de slots de streaming: `0x54FB60` (16 slots × 0x44, despachante `func_413878`, estágio 5 — a do nosso objeto) e `0x53C504` (0x28 entradas, `func_418178`, estágios 3/7). `func_418220` só salta para `func_41D5C8` (outro subsistema). [lido, dis]
- Estado da máquina `func_378A30` em `[0x755ABC]`, bit ocupado em `[0x755AB8]`, ponteiro de slot em `[0x755AC8]`. Tabela de handlers em `0x592790` (5 entradas). [medido, run22]

## Referência Externa: OGmidway/mksm-recomp

O repositório [OGmidway/mksm-recomp](https://github.com/OGmidway/mksm-recomp) (outubro/2026) é um projeto irmão dedicado à recompilação do mesmo executável (`SLUS_210.87`) via PS2Recomp. Ele já alcançou o **boot completo, vídeo de intro Midway, tela de autosave, menu principal, seleção de personagens (Liu Kang / Kung Lao), diálogo de dificuldade e entrada na fase da caverna (Goro's Lair)**.

### Principais Lições e Soluções para os Nossos Bloqueios:

1. **Deadlock do Heap / Loading em 0x379220**:
   - **Pilha de IRQ (`EeScheduler.cpp`)**: O tratador de IRQ usava o SP do guest (`0x1FFFF90`) em vez de deixar o scheduler alocar pilha isolada (SP=0). Isso sobrescrevia dados da pilha do `malloc` (`s1` em `0x1FFFEC0`), corrompendo o cálculo de fim de heap (`alloc_blocks` em `0x64E998`), fazendo a alocação do loader assíncrono em `0x20F058` falhar e retornar buffer nulo em `0x4EF7EC`.
   - **Branches 64-bit com Sinal no Recompiler**: Branches como `BGEZ/BLEZ/BLTZ/BGTZ` geravam `GPR_S32(ctx, rs)` em vez de `GPR_S64`. Na entrada 35 do `GAMEDATA.WAD` (bit 63 setado, bit 31 limpo), isso fazia o decodificador tomar o ramo errado e requisitar um tamanho inválido (`0x803aa002`), travando o loader.
   - **Retorno de Syscalls `WakeupThread` e `ResumeThread`**: O código do MKSM exige que essas chamadas retornem o **ID da thread acordada** (não 0). Retornar 0 mantinha flags de sincronização ativas eternamente.

2. **CRI ADX e Vídeo SFD**:
   - O projeto possui um perfil IOP dedicado (`ps2xIOP/src/modules/mk_cri.cpp` e `mk_sfsv.cpp`) gerenciando as filas de descritores de áudio do CRI DTX (`0x90000200`) e comandos de som do driver SNDF (`0x53465356`).
   - A reprodução de vídeo SFD (`opening.sfd`) é ligada ao decodificador MPEG via ponte no anel de blocos de 2048 bytes do CRI (`mkConsumeCriVideoBlocks`).

3. **Nomes de Símbolos Reais (Ghidra/Protótipo)**:
   - Identificados os símbolos originais: `0x378A30` = `Async_DataLoad`, `0x2123C8` = `AsyncLoadStatus`, `0x211878` = `GetAsyncFileSize`, `0x64E998` = `alloc_blocks`, `0x4EF7E0` = `async_load_info`, `0x755AB8` = `async_info`.
   - Flag de bypass do intro nativa do jogo: escrever `1` temporariamente em `0x513a04` durante `0x1d32e0` pula os vídeos direto para o menu.

4. **Desafios Futuros para Gameplay e Renderização 3D**:
   - **Clear do GS (`sceGsPutDrawEnv`)**: Enviar pacotes `NLOOP+1` via GIF DMA para evitar acúmulo de branco e sobreposição de frames anteriores.
   - **VIF DIRECT**: Impedir que comandos VIF consumam dados de textura como código executável.
   - **Pad DMA (`0x651F00`)**: O jogo lê botões diretamente da área DMA de trabalho; `scePadRead` precisa replicar o estado nos dois bancos para o controle responder.
   - **Scratchpad (`toDmaPhys`)**: Endereços `0x80000000` representam o Scratchpad (`0x70000000`), essencial para os emissores de partículas e efeitos.
   - **Culling no Havok (`VCLIP` / `VSUB`)**: Correções de ordem de bits em planos de corte e preservação de `VF0.w = 1.0f`.
   - **Funções de Debug Nativas**: O binário retail retém a câmera livre (`0x1AA558`), congelamento (`0x1AA5B8`) e god mode (`0x1AAAD8`).

---

## Publicar uma versão (roteiro, 01/12; armadilhas do zip em 10/12)

Repositório: `https://github.com/lagando/MKSM` (SSH `git@github.com:lagando/MKSM.git`). Os links de download do README apontam para `releases/latest/download/ShaolinMonksRPG-Windows.zip` e `-Linux.zip`: mantendo esses nomes nos arquivos do release, os links passam sozinhos para a versão nova. Nada do jogo vai nos zips (os scripts abortam se acharem ISO, ELF ou `.gsr`).

1. **Notas:** `notas/release_<versão>.md` (modelo: as anteriores). Revisar com o usuário.
   - **Online (23/12):** se a lógica do jogo mudou desde a versão publicada anterior (golpes, RPG, trocas de fábrica, o que mexe na RAM do jogo), suba o `kProto` em `online/mksm_online.cpp`: assim uma versão velha e uma nova não conectam (a janela avisa) em vez de conectar e dessincronizar.
2. **Patches em dia:** `scripts/atualizar_patches.sh /run/media/valk/linux_arquivos/projetos/ShaolinMonks/PS2Recomp`; árvore limpa e tudo commitado no branch de onde o zip sai. Confira um arquivo mudado: `cmp patches/ps2_vu1_jit.cpp ../PS2Recomp/ps2xRuntime/src/lib/vu/ps2_vu1_jit.cpp` (caminho a partir do checkout principal). O zip leva o PS2Recomp do clone + `patches/`, não a árvore do PS2Recomp: patch velho = zip velho.
   - **De onde rodar (armadilha, 10/12):** os scripts empacotam o `git archive HEAD` da árvore onde eles estão. O checkout principal (`/run/media/valk/linux_arquivos/projetos/ShaolinMonks`) costuma ficar num `main` local velho e sujo; o trabalho está no worktree (`.claude/worktrees/<nome>`, branch `personagens-golpes`). Rode o script **do worktree** com `MKSM_RAIZ` apontando para o checkout principal (onde ficam os builds `PS2Recomp/out/build` e `out/build-win`); o zip sai em `$MKSM_RAIZ/dist/`. Antes, `git log -1` no worktree: é esse commit que vai no zip.
3. **Zip do Linux** (~5 min): `MKSM_RAIZ=/run/media/valk/linux_arquivos/projetos/ShaolinMonks bash scripts/montar_pacote_linux.sh` → `dist/ShaolinMonksRPG-Linux.zip`. Precisa do `PS2Recomp/out/build/_deps` (build configurado uma vez). Não leva PGO nem executável: o `Instalar.sh` compila.
4. **Zip do Windows** (~10 min): `MKSM_RAIZ=/run/media/valk/linux_arquivos/projetos/ShaolinMonks bash scripts/montar_pacote_windows.sh /run/media/valk/linux_arquivos/kit_windows/dl/winlibs.zip` → `dist/ShaolinMonksRPG-Windows.zip`. Usa do `PS2Recomp/out/build-win` os shaders, o zip do FFmpeg e o perfil do PGO (`pgo/*.gcda`). Shader mudou: `scripts/build_windows.sh` antes.
   - **Perfil do PGO (armadilha, 10/12):** o `Instalar.bat` compila com `vendor/pgo`, copiado de `build-win/pgo`. Perfil velho compila (`-Wno-coverage-mismatch`), mas o GCC joga fora o perfil de toda função que mudou, e o zip sai sem PGO justamente no código novo (ex.: o JIT da VU1). Compare a data: `ls -l --time-style=+%d/%m build-win/pgo/*vu1_jit*` contra o último commit que mexeu em código quente do runtime (`git log -1 --format=%cd -- patches/`). Se for mais velho, refaça antes do zip: `bash scripts/pgo_windows.sh /run/media/valk/linux_arquivos/projetos/ShaolinMonks` (~15–30 min, treina no Wine; a sessão gráfica precisa estar desbloqueada) e depois `scripts/build_windows.sh` da mesma raiz (atualiza `portatil/MKSM-windows`). Mudança no `ps2_runtime.h` recompila o código gerado antes (horas).
5. **Conferir** (recomendado): descompactar o zip do Linux numa pasta nova, pôr o ISO em `coloque_o_jogo_aqui` e rodar `Instalar.sh` sem internet (2–4 h: recompila tudo); abrir o jogo e chegar à primeira luta. O do Windows, o usuário no Windows dele (`Instalar.bat`, algumas horas) ou o `.exe` do `build-win` no Wine.
6. **README:** tamanhos dos zips na tabela "Download" (README.md e README.pt-BR.md).
7. **Release no GitHub** (usuário; não há `gh` nesta máquina): na página Releases, "Draft a new release", tag `v<versão>` no `main`, título "ShaolinMonks RPG <versão>", texto do `notas/release_<versão>.md`, anexar os dois zips de `dist/`, publicar. Com `gh` instalado e logado pelo usuário: `gh release create v<versão> dist/ShaolinMonksRPG-*.zip -t "ShaolinMonks RPG <versão>" -F notas/release_<versão>.md`.
8. **Links:** `curl -sI https://github.com/lagando/MKSM/releases/latest/download/ShaolinMonksRPG-Linux.zip` responde 302 para o arquivo da versão nova (idem o do Windows).
9. **Guardar:** mover os zips para `dist/v<versão>/` (como `dist/v1.3`, `dist/v1.3.1`).

Etiquetas estranhas no repositório (não apagadas): `v1.3.1,` (com vírgula, aponta para a 1.3.1) e `versao-32mb` (último commit antes da RAM de 64 MB).
