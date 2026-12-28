# Plano: RPG no online, conexão simples e Windows mais rápido (27/12)

Pedido do usuário (27/12): no Windows o jogo ainda engasga um pouco; quando alguém do Linux hospeda e o amigo é do Windows, fica "conectando" para sempre (quer uma conexão mais simples, e que o jogo peça a permissão do firewall de novo até a pessoa aceitar); e no online não dá para pegar as habilidades do RPG.

Formato dos outros planos: tarefas na ordem, uma por vez, cada uma com o que fazer, como verificar e quando está pronta. Ao terminar, marque `[x]` aqui e no `ROTEIRO.md` e anote o que mediu.

## 0. Situação em 28/12: feito e publicado na 2.2, falta o teste com um amigo

**Pedidos que mudaram o plano (27/12):** o código comprido não é problema (some só a volta do código de resposta); o desempenho é para **PC fraco**, porque no do usuário já roda bem; nas primeiras telas só o anfitrião aperta; o L3 do jogador 2 também liga o RPG; sai a defesa automática do jogador 2 no direcional para cima; poder extra só no L3, escolhido na árvore; uma opção abaixo do Mínimo e uma no meio.

| Tarefa | Situação |
|---|---|
| M1–M4 RPG no online e saída limpa | Feito e testado com dois jogos |
| M5–M8 Conexão | Feito e testado com dois jogos; falta em dois PCs de verdade |
| M9 PC fraco (era o turbo do notebook) e M10 cortes no desenho | Feito e medido |
| M11 Queda ao carregar um save state | Feito |
| M12 Publicar | Medido no Linux, PGO dos dois sistemas, pastas portáteis e zips prontos, 2.2 publicada (28/12). **Falta o usuário:** o teste com um amigo |

**Respondido no Linux do usuário (28/12, tarde):** o Linux não perdeu, ganhou 9% na luta mais pesada (70,9 → 77,3 sem limite) e 5% no R5; replays e testes iguais; online, RPG e saída conferidos. Dois defeitos só do Linux apareceram e foram corrigidos: o instalador compilava o motor em `-O1` (+19% para quem instala pelo zip) e, sem Vulkan, as quatro faixas de desenho dividiam um núcleo (1.113 → 74 ms por quadro). Números: `ESTADO.md`, "28/12 (tarde)".

## 1. Regras

- **O Linux nunca perde desempenho** (`PLANO_WINDOWS.md` §1). O que for só do Windows fica em `#ifdef _WIN32`.
- **Versão:** a M1 e a M3 mudam o que viaja pela rede. O `kProto` sobe de 7 para 8 **uma vez só**, e a versão nova sai para os dois sistemas no mesmo dia (a 2.1.1 e a nova não jogam juntas; o aviso na tela já existe).
- Nada em header incluído pelo `ps2_runtime.h`. Texto novo na tela passa por `tr()`, com a linha em inglês e em espanhol.
- **Teste do online:** dois jogos no mesmo PC com **o mesmo cartão**. O `scripts/teste_online.sh` já copia; com cartões diferentes os dois dessincronizam e o teste engana (aconteceu em 27/12).

## 2. O que foi achado (27/12, no Windows 10 de verdade do usuário, com a 2.1.1)

| O que se vê | Causa | Como sei | Tarefa |
|---|---|---|---|
| No online, a habilidade não entra | O número do nó viaja em **1 byte** (até 255), e a árvore tem 744 nós. Do 256 em diante o pedido chega errado e é recusado sem aviso | **Reproduzido:** com os mesmos botões, o Kung Lao pegou 3 nós (18 → 15 pontos) e o Liu Kang nenhum (18), com a tela dizendo "X: pegar (1 ponto)" | M1 |
| O convidado aperta L3/F2 na tela de dificuldade e o RPG não liga | O código só olha o L3 do jogador 1, mas a tela mostra "L3: Modo RPG" nos dois PCs | Código (`mksmQuadroDeterministico`) | M2 |
| Dois PCs com lutadores novos ou `arvore_rpg.txt` diferentes | Ninguém compara: cada jogo segue com o seu e os dois saem de sincronia | Código. Quando os dois começam diferentes, a correção não dá conta: 3 tentativas de 15 s com o jogo parado, nenhuma terminou, e depois uma dessincronia nova a cada ~3 s | M3 |
| "Quando um fecha o jogo, crasha no outro" (O8) | O aviso de saída está num `std::atexit`, mas o jogo termina com `_Exit`, que pula o `atexit`: o aviso **nunca sai** | **Reproduzido:** o anfitrião congela 30 s (29.996 ms), depois segue sozinho a 48 quadros/s, porque o ajuste de ritmo (4 ms a mais por quadro) nunca é zerado. Aqui não caiu | M4 |
| "Conectando" para sempre | Várias causas com a mesma tela: o anfitrião desiste em 120 s e joga sozinho; não colou o código de resposta; colou o código errado, ou o convite é de uma sessão antiga (os dois ignorados sem aviso); firewall; CGNAT dos dois lados | Código; o firewall do Linux já tinha sido visto em 23/12 | M5, M6, M7, M8 |
| Permissão do Windows respondida errado | O Windows cria a regra **bloqueando** e só troca para "permitir" se a pessoa clicar. Fechou ou cancelou: fica bloqueado e ele nunca mais pergunta | Registro do firewall deste PC (23/12): regra "Bloquear" às 14:55:36, "Permitir" às 14:55:39 | M6 |
| Luta pesada lenta no Windows | (1) A CPU não entra em turbo: 2,78 GHz fixos com qualquer carga; no Linux, o mesmo PC faz 3,5–3,6. (2) A thread que manda os desenhos para a placa (`GSHwWorker`) vive em 100%: 17,9 ms por quadro, e para 60 quadros/s precisa ficar abaixo de 16,7 | Medido (§6) | M9, M10 |

**O que já funciona, não mexer:** dois jogos nativos do Windows em Ko-op com RPG, mesmo cartão: 6.825 quadros, 113 conferências de memória, 0 dessincronias. A rede deste PC aceita conexão direta (NAT comum, porta 47800 mantida depois de 65 s parada). A regra do firewall do jogo instalado está certa.

## 3. Parte A: RPG perfeito no online

### [x] M1 Pegar qualquer habilidade
- **Feito (27/12):** o número do nó vai em 2 bytes; o autoteste confere a ida e volta dos 744. `kProto = 8`. Dois jogos em Ko-op com RPG: os dois pegam nós na árvore, 77 conferências de memória, 0 dessincronias.
- **Refazer a árvore (28/12):** o convidado pega dois poderes, refaz a árvore, pega de novo e usa o do L3; as duas telas mostram os mesmos pontos e o mesmo poder, 73 conferências, 0 dessincronias. O anfitrião refazendo passa pelo mesmo caminho (`aplicaAcao`), mas não foi testado.
- **Fazer:** o pacote já tem o segundo byte livre, então o tamanho não muda.
  1. `ps2_runtime.cpp`, `rpgTakeNode`: `mksm_online::acao(mksm_online::kAcaoNo, node & 0xFF, node >> 8)`.
  2. `mksm_online.cpp`, `aplicaAcao`: `mksm_rpg::takeNode(jogador, e.b[7] | e.b[8] << 8)`.
  3. `kProto = 8`, e no autoteste a ida e volta dos nós 0 a 743.
- **Verificar:** `COOP=1 SEG=170 ENV_ANF="PS2X_SCREENSHOT_EVERY=60 PS2X_SCREENSHOT_DIR=<pasta que já existe>" scripts/teste_online.sh SAIDA MKSM_RPG_AUTO_ARM=1 MKSM_RPG_TEST_XP=20000 MKSM_GFX_SCRIPT=125f,126.5u,128x,130c`. Nas fotos do anfitrião, o número ao lado do nível tem de cair nos **dois** jogadores (hoje fica "+18" no Liu Kang).
- **Pronto quando:** Liu Kang, Kung Lao e um lutador novo (92 em diante) pegam nós nas quatro regiões e no centro, com 0 dessincronias.

### [x] M2 Qualquer um dos dois liga o RPG
- **Feito (27/12):** o L3 (F2) dos dois vale na dificuldade, também sem online. O estado da ligação foi para o rodapé da tela. Testado: o convidado liga e o RPG acende nos dois.
- **Fazer:** em `mksmQuadroDeterministico` (`ps2_runtime.cpp`), guardar também o botão anterior do jogador 2 e aceitar o L3 dos dois (o `b2` já chega na função). Junto: a linha "Anfitrião · ping · atraso" fica em cima do "Nível" do jogador 1 quando o RPG está ligado; com RPG, desenhar embaixo da tela.
- **Verificar:** o convidado aperta F2 (e L3 no controle) na dificuldade Hard: a palavra RPG acende nos dois PCs.
- **Pronto quando:** ligar e desligar funciona dos dois lados, e as duas telas mostram o mesmo.

### [x] M3 A árvore e os lutadores novos do anfitrião vão junto
- **Feito (27/12):** o pacote da sessão leva `arvore_rpg.txt` e a pasta `mods` (os lutadores só quando são outros, pela conferência do conteúdo), gravados em `online_sessao/`; os arquivos do convidado não mudam. A conexão passou para antes de o jogo ler qualquer configuração (`loadELF`). A correção de dessincronia manda as páginas aos poucos (todas de uma vez transbordavam a fila) e desiste na quarta seguida, com aviso na tela.
- **Fazer:** hoje o convidado recebe o cartão e os perfis do RPG. Acrescentar em `montaSessao`/`aplicaSessao` o `arvore_rpg.txt` (se existir) e a pasta `mods` (1,5 MB, poucos segundos de internet), gravados em `online_sessao/`, sem tocar nos do convidado.
  - Lutadores: apontar `MKSM_MODS` para lá. Eles já são lidos depois da conexão.
  - Árvore: é lida **antes** da conexão (`install` → autoteste). Precisa ser lida de novo depois da sessão, da pasta `MKSM_RPG_DIR` primeiro.
  - Correção que falha duas vezes seguidas: parar de tentar e dizer na tela que os dois jogos estão diferentes (hoje ela trava 15 s de cada vez, sem fim).
- **Verificar:** convidado com a pasta `mods` vazia e outra `arvore_rpg.txt`; anfitrião com dois lutadores novos.
- **Pronto quando:** nesse caso os dois jogam com 0 dessincronias e a mesma árvore, e os arquivos do convidado continuam iguais.

## 4. Parte B: conexão simples

### [x] M4 Um sai, o outro continua (é a O8 do `PLANO_ONLINE.md`)
- **Feito (27/12):** `mksm_online::encerrar()` no fim do `PS2Runtime::run`. O jogo que fecha sai em 0,3 a 1,8 s, e o outro segue sozinho a 60 quadros/s, com o aviso na tela. Falta ver no Linux do usuário, onde o anfitrião "caía": aqui não caiu nenhuma vez.
- **Fazer:**
  1. Trocar o `std::atexit` por uma função `mksm_online::encerrar()`, chamada em `PS2Runtime::run` quando o laço da janela termina, **antes** do `gameThread.join()`: manda o aviso de saída 3 vezes, marca a sessão como encerrada e acorda quem espera (senão, fechar um jogo que já está esperando o outro também demora até 30 s).
  2. Sessão encerrada: `esticaNs = 0`.
  3. Na tela: "O outro jogador saiu: o jogo segue só com você"; e, passados 3 s sem pacote, "Sem resposta do outro PC há N s" (hoje só vai para o log, e o jogo parece travado).
- **Verificar:** dois jogos; fechar cada lado pela janela, e uma vez matar o processo.
- **Pronto quando:** fechando pela janela, o outro segue em menos de 1 s e a 60 quadros/s, nos dois sentidos, Linux e Windows. Se no Linux ainda cair de verdade, o `coredumpctl info` do dia diz a função.

### [x] M5 A tela de espera diz o que falta
- **Feito (27/12):** espera sem prazo; código errado, convite de outra sessão, outra versão, sala fechada e ninguém respondendo têm cada um o seu texto; `online.log` ao lado do `mksm.ini`; o `Jogar-online.bat` entra no pacote do Windows. Junto: o jogo agora abre em pasta com acento no nome, e com a porta ocupada usa outra (o código já leva o número certo).
- **Fazer:** em `iniciar()` (`mksm_online.cpp`):
  1. Tirar o limite de 120 s: espera até a pessoa fechar, e o jogo nunca começa sozinho no modo online.
  2. Código colado errado: dizer na tela ("esse não é o código de resposta desta sala"). Convite de sessão antiga: o anfitrião responde, e a tela do convidado diz para pedir um novo.
  3. Convidado sem nenhum pacote em 10 s: mostrar o que conferir (o anfitrião colou a resposta? a janela dele está aberta? firewall?).
  4. Gravar as linhas `[online]` em `online.log`, ao lado do `mksm.ini`, nos dois sistemas. O `Jogar.bat` joga a saída fora, e sem isso não dá para saber por que falhou na casa de um amigo.
  5. `scripts/montar_pacote_windows.sh:52` só põe `Jogar.bat` e `LEIA-ME.txt` no pacote: pôr também o `Jogar-online.bat`, que o LEIA-ME manda usar.
- **Pronto quando:** cada causa do §2 mostra uma tela diferente, e o `online.log` conta a história.

### [x] M6 Firewall: pedir de novo até aceitar (ideia do usuário)
- **Feito (27/12), no Windows** (`online/mksm_firewall.cpp`): Enter (ou X) chama a pergunta de administrador, e a tela volta até a pessoa aceitar; Backspace segue assim mesmo. **Falta só o clique no "Sim"** num PC de verdade: quem responde à pergunta de administrador é a pessoa, então aqui ela não foi testada.
- **No Linux, não precisou:** com o ponto de encontro (M7), o anfitrião também manda pacotes para o convidado, e um firewall comum (o `ufw` de fábrica) deixa a resposta entrar sem abrir porta. Testado com `MKSM_ONLINE_TESTE_NAT=1`, que imita essa regra. O aviso do `jogar-online.sh hospedar` continua, para quem entra pelo endereço.
- **Fazer, no Windows,** na tela de espera e **antes** de abrir a porta (assim a pergunta do Windows nem aparece):
  1. Conferir as regras deste `MKSM.exe` (`HNetCfg.FwPolicy2`; ler não precisa de administrador).
  2. Se há bloqueio, ou falta "permitir UDP" na rede em uso: "O Windows está bloqueando o jogo na rede. X: liberar (o Windows vai pedir permissão)".
  3. X: um pedido só de administrador (`ShellExecuteExW`, `runas`) que apaga as regras deste executável e cria uma de entrada, UDP, para todas as redes.
  4. Conferir de novo. Respondeu "Não" ou fechou: a tela volta e pede outra vez, até aceitar. Uma saída, "O: jogar assim mesmo", para quem não tem a senha de administrador (senão a pessoa fica presa).
- **No Linux,** a mesma tela quando o `ufw` ou o `firewalld` está ligado, com `pkexec` no lugar do pedido do Windows. Ler a regra pede senha: lembrar no `mksm.ini` que já foi liberado.
- **Verificar:** num Windows, apagar a regra, abrir para hospedar e responder "Não" (tem de perguntar de novo) e depois "Sim" (segue, com a regra em rede pública e privada).
- **Pronto quando:** ninguém precisa abrir a configuração do firewall na mão, nos dois sistemas.

### [x] M7 Um código só (é a O7 do `PLANO_ONLINE.md`)
- **Feito (27/12), de um jeito mais simples** (`online/mksm_encontro.cpp`): o usuário disse que o código comprido não é problema. O convite continua (71 letras, com uma chave dentro) e o **código de resposta acabou**: os endereços do convidado chegam ao anfitrião pelos serviços públicos, cifrados com a chave do convite (AES-128-CTR e HMAC-SHA256 próprios, sem biblioteca nova). A sala é nova a cada vez. Dois jogos: conectam em segundos, só com o convite. Sem os serviços, aparece o código de resposta, como antes.
- **O texto abaixo é o plano original,** com o código curto que ficava guardado; só volta se o usuário quiser.
- **Como fica:** o anfitrião tem um código curto de sala (ex.: `K7Q2-MX4P`), guardado no `mksm.ini`. Manda ao amigo uma vez; o amigo digita ou cola uma vez, e o jogo dele lembra. Acaba o código de resposta.
- **Por que resolve quase tudo:** sabendo o endereço um do outro, os dois mandam pacotes ao mesmo tempo, e aí o roteador e o firewall comum deixam a resposta entrar.
- **Fazer:** um ponto de encontro só para trocar os endereços, que hoje já existem como candidatos (`paraFuros`). Os dois publicam e leem no mesmo tópico, tirado do código, em 2 ou 3 serviços MQTT públicos ao mesmo tempo, com o conteúdo cifrado por uma chave tirada do código (`monocypher`, já escolhida no `PLANO_ONLINE.md` §4). Conectou por UDP, sai do serviço. Os botões do jogo nunca passam por lá.
- **Medido (27/12, sem conta e sem cadastro):** HiveMQ 183 ms, EMQX 199 ms, Mosquitto 289 ms de ida e volta.
- **Reserva:** os dois códigos de hoje e o endereço continuam na mesma tela, se nenhum serviço responder em 5 s.
- **Verificar:** `scripts/teste_online.sh` com o código da sala, nos dois sistemas; com os serviços bloqueados, a reserva tem de aparecer.
- **Pronto quando:** dois PCs em casas diferentes conectam em menos de 10 s só com o código da sala.

### [x] M8 Quando a operadora não deixa (CGNAT dos dois lados)
- **Feito (27/12):** depois de 30 s com os dois endereços conhecidos, a tela diz o motivo e a saída (Tailscale nos dois PCs e uma sala nova). Os endereços de VPN já vão dentro do convite: com os dois no Tailscale, conecta sem configurar nada.
- **Fazer:** a tela diz o motivo depois de 30 s tentando com os dois endereços conhecidos, e o LEIA-ME ensina a saída grátis: os dois instalam o Tailscale (tem para Linux e Windows; o Radmin VPN não tem para Linux) e entram pelo endereço dele. Um relé próprio só se isso acontecer com os amigos do usuário.
- **Pronto quando:** uma pessoa nessa situação consegue jogar seguindo a tela.

## 5. Parte C: Windows mais rápido

### [x] M9 PC fraco: o jogo na velocidade certa (27 e 28/12)
- **Por quê:** a lógica do MKSM anda um passo por quadro desenhado. Um PC que não desenhava 60 quadros/s jogava em câmera lenta.
- **Feito:** o quadro atrasado é jogado sem ser desenhado (`ARQUITETURA.md` §4, "Pulo de desenho"); predefinições Alto, Médio, Mínimo e **PC fraco (30 imagens/s)**; menos trabalho por quadro na thread do jogo, na VU1 e no desenho; a sujeira na tela das placas Intel no Windows (barreiras) e o texto do HUD na borda do texel, corrigidos; o renderizador do processador, para PC sem Vulkan, ~3× mais rápido com os mesmos bits.
- **Medido** na luta mais pesada (`luta_kitana_mileena_jade.bin`), quadros do jogo por segundo, 2.1.1 → agora:

  | PC | Antes | Agora | Imagens/s agora |
  |---|---|---|---|
  | GTX 1050, 4 núcleos, 2x (o do usuário) | 57,7 | 60,0 | 60 |
  | Intel HD 630, 2 núcleos/4 threads, Médio | 42,5 | 60,0 | 44–51 |
  | Sem Vulkan, 4 núcleos | — | 60,0 | 13 |
  | Sem Vulkan, 2 núcleos/4 threads | 3,9 | 60,1 | 6 |
  | Menus sem Vulkan | 12–15 | 60 | 30–39 |

- **Descartado, com medida:** Vulkan por software (SwiftShader, 834 ms por quadro); 4 faixas de desenho em 2 núcleos; uma thread só para os sprites pequenos do brilho.
- **Ideias que ficaram:** 4 pixels por vez e uploads de textura por bloco no renderizador do processador; um renderizador D3D11/OpenGL para placas sem Vulkan.

### [-] M9b Turbo do notebook do usuário (deixado de lado em 27/12: "no meu Windows ele funciona bem até")
- **Por quê:** é o maior ganho deste PC: 3,5 contra 2,78 GHz é 26% de velocidade, quase toda a diferença para o Linux (30%). A medida de 08/12 já tinha mostrado 2,8 GHz.
- **Fazer:** com o jogo aberto numa luta e na tomada, rodar no PowerShell: `(Get-CimInstance Win32_PerfFormattedData_Counters_ProcessorInformation -Filter "Name='_Total'").PercentProcessorPerformance`. Perto de 99 = sem turbo; 120 ou mais = com turbo. Depois, um de cada vez, medindo de novo: modo silencioso ou de economia desligado no programa da Samsung; plano de energia "Equilibrado".
- **Já descartado:** o plano do Windows permite turbo; a placa de vídeo está folgada (35%, 57–61 °C); nenhum aviso de limite do firmware no registro. Se nada mudar, o ThrottleStop mostra qual limite está ativo ("Limit Reasons").
- **Pronto quando:** o número passar de 120 jogando, ou soubermos qual limite segura.

### [x] M10 Quatro cortes na `GSHwWorker` (vale para todo mundo, nos dois sistemas)
- **Feito (27 e 28/12), indo além dos quatro:** os triângulos de mesmo estado vão juntos (`gs_run.h`), sem montar, travar, enfileirar e comparar 312 bytes por triângulo. A luta pesada caiu de 205 para 144 milhões de ciclos por quadro no total, e a `GSHwWorker` do PC do usuário de 99% para 58% do tempo. As 20 gravações do `ps2x_gs_replay` saem iguais às de antes na placa e no processador.
- **Fazer, um por vez, com A/B** (`gs_hw_backend.cpp`; % do tempo da thread na luta pesada):
  1. `appendVertices` (15,5% + 8,0% de `memcpy`): são sempre 3 ou 6 vértices de 48 bytes; copiar em linha, 16 bytes por vez, como o `Command::setPrimitive` já faz.
  2. `Renderer::draw` (6,2%): compara o estado inteiro com `memcmp` a cada primitiva (e copia quando muda); também em linha.
  3. `submitNow` (6,3% + 1,6% de trava): pega o `m_lock` a cada primitiva, com o `workerLoop` já dono dele; pegar só quando quem chama é outra thread.
  4. `resolveTextureSlow` (7,7%, e parte dos 2,6% de alocação): cria um vetor a cada chamada; reaproveitar um membro.
- **Não repetir** (já medido e recusado no `PLANO_WINDOWS.md`): fila em lotes, fixar threads, prioridade. Desligar FXAA e deinterlace também não muda nada (55,5 contra 55,3).
- **Verificar:** `ps2x_tests gs`, `ps2x_gs_replay` igual pixel a pixel, R5 no Linux antes e depois, e a medida do §6 no Windows.
- **Pronto quando:** a `GSHwWorker` ficar abaixo de 16 ms por quadro nessa luta, mesmo sem turbo, e o Linux igual ou melhor. A próxima da fila é a VU1 (14,9 ms).

### [x] M11 Queda ao carregar um save state no Windows
- **Feito (27/12):** os JITs da VU0 (thread do jogo) e da VU1 (thread própria) compilavam na mesma arena sem trava, e um gravava por cima do outro (`ARQUITETURA.md` §5). Podia acontecer jogando, também no Linux. Com a trava: 24 cargas seguidas sem queda (antes, 1 em 9), e nenhuma nos testes seguintes, que começam quase todos por uma carga.
- **O que se sabe:** 1 em 9 cargas, código `0xC0000094` (divisão inteira por zero), logo depois da carga. Pode ser a mesma da W8 (1 em 11).
- **Fazer:** carregar ~20 vezes com o jogo aberto pelo PowerShell (pelo Git Bash o Windows não registra a queda); o evento 1000 dá o endereço, e o `addr2line` dá a função.
- **Pronto quando:** 40 cargas seguidas sem cair.

### [ ] M12 Medir, publicar e testar com um amigo
- **Feito em 28/12:** notas (`notas/release_2.2.md`), README, `ARQUITETURA.md`, LEIA-ME das pastas e os commits. No caminho, dois defeitos do pacote do Windows: o `Instalar.bat` falhava no meio da compilação em pasta com espaço ou acento (o GCC do kit escreve o caminho sem aspas), e agora avisa antes de começar; e o LEIA-ME falava do `Jogar-online.bat`, que não ia no zip.
- **Feito no Linux em 28/12 (tarde):** medida (o Linux ganhou 9% na luta mais pesada), PGO dos dois sistemas, online e RPG entre Linux e Windows (Wine), pastas portáteis e zips em `dist/`. Números e os dois defeitos só do Linux que apareceram: `ESTADO.md`, "28/12 (tarde)".
- **Publicada pelo usuário em 28/12 às 19:15** (tag `v2.2`). **Falta (usuário):** o teste com um amigo.
- **Pronto quando:** o usuário (Linux) hospeda, um amigo no Windows entra só com o convite e os dois jogam uma fase no RPG: pegam e refazem habilidades, usam o L3, salvam, fecham e voltam com tudo no lugar.

## 6. Medidas de 27/12 (referência para comparar)

Luta pesada `capturas/savestates/luta_kitana_mileena_jade.bin`, na tomada, "Alto desempenho", i7-7700HQ + GTX 1050, `PS2X_PERF=1`. Sem limite = `PS2X_UNCAPPED=1`.

| | Quadros/s | CPU |
|---|---|---|
| Linux, sem limite (22/12) | 71,7 | 3,5–3,6 GHz |
| Windows, sem limite, 2.1.1 compilada no Windows | 55,7 e 55,3 | 2,78 GHz |
| Windows, sem limite, `.exe` feito no Linux | 56,1 | 2,78 GHz |
| Windows, jogando normal (limite de 60) | 54,4 (mínimo 49,8; pior engasgo 44 ms) | 2,78 GHz |

Por quadro: `GSHwWorker` 17,9 ms, VU1 14,9 ms, `GSFrontend` em 85%. Dentro da `GSHwWorker`, além do que está na M10: driver da NVIDIA 14,0%, `WriteRow` 7,9%, `refreshPending` 5,2%, `loadClut` 4,9%.

## 7. Ordem e o que depende do usuário

1. **Primeiro, consertos pequenos e certos:** M1, M2, M4. Sozinhos já valem uma versão.
2. **Depois:** M3, M5, M6.
3. **Depois:** M7, M8. M10 e M11 podem entrar em qualquer ponto, porque não mexem na rede.
4. **Fechar:** M12.

**Do usuário:** o teste com um amigo em outra casa (M12). O serviço de encontro ficou com os públicos e grátis; um servidor próprio só compensa se a M8 virar problema de verdade.
