# Plano: Ko-op online (refeito em 11/12)

Pedido do usuário (11/12): dois jogadores pela internet, P2P, **sem mexer em roteador** e **mais rápido que o Parsec**. Formato dos outros planos: tarefas na ordem, cada uma com o que fazer, como verificar e quando está pronta.

## 1. Decisão: os dois PCs rodam o jogo (lockstep), não transmissão de vídeo

O plano de 04/12 começava pela transmissão de vídeo (o anfitrião roda o jogo e manda a imagem, como o Parsec). Com o pedido novo isso não serve: seria, no máximo, um Parsec caseiro. O Parsec já usa codificador de hardware e rede otimizada; não há como ficar claramente mais rápido fazendo a mesma coisa.

O único jeito de ser mais rápido é **não mandar imagem**: os dois PCs rodam o jogo inteiro e trocam só os botões de cada quadro (lockstep com atraso de entrada, como os emuladores de luta antigos).

**Atraso que cada um sente, além do jogo local** (internet no Brasil, mesma região, ida e volta de 30 ms e variação de 10 ms):

| Etapa | Parsec (convidado) | Lockstep (os dois) |
|---|---|---|
| botão até o outro PC | 15 | — |
| anfitrião processa o quadro | 0–16 | — |
| capturar e codificar | 5–10 | — |
| imagem de volta | 15 | — |
| decodificar e mostrar (vsync) | 5–20 | — |
| atraso de entrada combinado | — | 2 quadros = 33 |
| **total** | **~45–75 ms, só o convidado** | **~33 ms, igual para os dois** |

Com ida e volta de 60 ms o lockstep sobe para 3 quadros (50 ms) e o Parsec para ~75–105 ms. Além do atraso, o lockstep tem imagem e som perfeitos (cada PC desenha o seu, sem compressão) e usa ~20 kbit/s de rede em vez de 5–15 Mbit/s.

**Rollback (GGPO)** fica fora: precisa salvar e recarregar o estado inteiro (~80 MB, com a VRAM do GS na GPU) e re-simular vários quadros dentro de um quadro, e o jogo mal fecha 60 quadros/s nas lutas pesadas.

**O preço do lockstep** (decisões do usuário, §8):
- Os dois precisam ter o jogo (o ISO) e **a mesma versão** do ShaolinMonks RPG. O convidado do Parsec não precisava de nada.
- O mais lento dos dois PCs dita o ritmo: se um cai para 50 quadros/s, os dois caem.
- Tudo depende de **determinismo**: os dois PCs, com os mesmos botões, têm de chegar exatamente à mesma memória a cada quadro. Hoje o runtime **não é** totalmente determinístico (§3). A fase O1/O2 prova ou derruba isso antes de qualquer código de rede.

Se o determinismo não der certo, o plano B (§7) é a transmissão de vídeo, e aí a recomendação honesta é continuar no Parsec.

**Por que não mandar só posições, golpes e inimigos** (ideia do usuário, 11/12): parece mais leve, mas é o contrário. Os botões são o mínimo possível (2–3 bytes por quadro por jogador); posição, animação e vida de cada lutador e inimigo dão dezenas de bytes por objeto. E o estado do jogo não é só isso: IA, temporizadores, projéteis, itens, gatilhos da sala, câmera, sorteios, aparecimento de inimigos e troca de sala. Corrigir só uma parte deixa o resto divergir (inimigo fantasma, porta que abre num PC e não no outro), e cada tipo de objeto teria de ser mapeado no jogo, um trabalho de engenharia reversa enorme. Além disso, se o anfitrião é quem decide, o golpe do convidado tem de ir e voltar antes de aparecer: o atraso do Parsec de novo. A ideia entra de outro jeito, na correção de dessincronia (§5): em vez do estado inteiro, só as páginas da RAM que diferirem.

## 2. Como fica para o usuário

1. Os dois instalam o mesmo zip e põem o próprio ISO.
2. Anfitrião: **F1 → Online → Hospedar**. Aparece um **código de convite** (texto curto, botão "copiar"). Manda pelo WhatsApp/Discord.
3. Convidado: **F1 → Online → Entrar**, cola o convite. Aparece um **código de resposta**, que ele manda de volta.
4. Anfitrião cola a resposta. Em poucos segundos conecta (sem abrir porta, sem configurar roteador), o anfitrião manda o estado do jogo e os dois começam juntos, no Ko-op, o convidado como jogador 2.
5. No canto: ping, atraso em quadros, e um aviso se houver dessincronia (o jogo se corrige sozinho, com uma pausa curta).

A troca de dois códigos existe para **não precisar de servidor nosso**. Se incomodar, a tarefa O7 troca por um código só, com um ponto de encontro gratuito.

## 3. O que hoje impede o determinismo (achado no código em 11/12)

O relógio do EE já é contado em ciclos (`EeScheduler::accountCycles`), o IOP roda na mesma thread em lotes de ciclos, a VU1 e o GS em thread são sincronizados antes de o EE ler qualquer coisa deles, e o JIT da VU1 é idêntico ao interpretador bit a bit. Isso é uma boa base. As fontes de diferença encontradas:

| # | Onde | O que varia | Conserto no modo online |
|---|---|---|---|
| 1 | `EeScheduler.cpp` (~linha 440, "Frame skip") | Se o EE atrasa mais de 4 ms do tempo real, o relógio do jogo pula até o próximo evento. Depende da velocidade do PC. | Desligado: os eventos só por ciclos (como `PS2X_UNCAPPED`), e o tempo real só segura o EE na espera do vblank (não muda o estado). |
| 2 | `ps2_pad.cpp` | O controle é lido ao vivo, na hora em que o jogo pede. | Os botões vêm de uma fila por **leitura do pad** (k-ésima leitura = quadro k), como o `MKSM_PAD_CLOCK=reads` já faz para os roteiros. |
| 3 | `Kernel/Stubs/CD.cpp:553` `sceCdReadClock` | Devolve a hora do PC (o jogo pode usar como semente de sorteio). | Hora fixa, a do anfitrião no começo da sessão, andando com os quadros. |
| 4 | `mksm_rpg.cpp` (~linha 2278) | O nível do RPG na tela de load é lido do cartão com cache de 1 s de relógio. | Ler na hora do pedido, sem relógio. |
| 5 | `mksm_rpg.cpp` (`setFacing`, `faceNearestEnemy`, `throwStep`) | `std::sin`/`cos`/`atan2` da biblioteca do sistema: podem diferir na última casa entre Linux e Windows. | Funções próprias (as mesmas nos dois). |
| 6 | Estado guardado em C++ (`g_aim`, `g_throw`, `g_grabWait`, estátuas...) | Não está na RAM do jogo, não vai no save state. | Zerar tudo ao carregar o estado inicial, nos dois PCs; o que precisar sobreviver vai para a RAM do jogo (como já se faz em `0xDC000`). |
| 7 | Menu Gráfico (bloom grava `0x4F6E70+0x28`), janela do RPG (R3: distribuir pontos), `mksm.ini` (`RPG_*`, `GOLPE_*`) | Escrevem na RAM do jogo por fora do controle. | Configurações do anfitrião valem para os dois; ações da janela do RPG viram "eventos de entrada" na fila do lockstep; F5/F6 desligados. |
| 8 | Leituras do GS para a RAM (download de VRAM) | A imagem desenhada pela GPU pode variar entre placas e drivers. | Medir (O1): se só cai em RAM que não é lógica, tirar do hash; se influir, usar o caminho por CPU nesse ponto. |
| 9 | Vozes do SPU2 misturadas na thread de áudio | Se o driver de som do IOP lê estado das vozes (fim de voz) tocado pela thread de áudio, o IOP vê valores no tempo real. | Medir (O1); se divergir, avançar o estado das vozes pelos ciclos do IOP e deixar a thread de áudio só ler. |
| 10 | Boot (`ARQUITETURA.md` §5: diverge 1 vez em 4) | Alguma entrada do boot depende do tempo. | Não importa: a sessão começa do save state do anfitrião, carregado nos dois. |
| 11 | Compilação | `-march=native` e contração de ponto flutuante (FMA) mudam resultados de float entre máquinas. | Online só com o build portátil (sem `-march=native`) e `-ffp-contract=off`; o executável tem de ter o mesmo id nos dois (o save state já confere). |
| 12 | Cartão de memória | O autosave grava no cartão de cada um. | No convidado, grava numa cópia da sessão; o do anfitrião é o que vale. |
| 13 | Filmes (Sofdec, FFmpeg do PC) | Os quadros decodificados vão para a RAM. | Medir; se diferirem, tirar o buffer do filme do hash (o vídeo não muda a lógica). |

## 4. Rede sem configurar roteador

- **Conexão direta por UDP com perfuração de NAT (ICE):** cada lado descobre o próprio endereço público num servidor STUN público e gratuito (Google, Cloudflare), os dois trocam os endereços pelo código e mandam pacotes um ao outro ao mesmo tempo. Funciona na maioria das redes domésticas sem abrir porta. **IPv6 primeiro:** boa parte das operadoras no Brasil (Vivo, Claro, TIM) já entrega IPv6, que nem tem NAT; quando os dois têm, conecta direto.
- **Quando a perfuração falha** (CGNAT dos dois lados, rede de celular, NAT simétrico): um relé TURN. Como o lockstep manda só botões (~20 kbit/s), os planos gratuitos de relé bastam com folga (ex.: Open Relay da Metered, 20 GB/mês, uma sessão de 2 h gasta ~20 MB). O relé acrescenta só o desvio da rota.
- **Biblioteca:** `libjuice` (C, pequena, licença MPL-2.0, compatível com a GPL do projeto): ICE com STUN e TURN, IPv4 e IPv6, Linux e Windows. Criptografia: `monocypher` (um arquivo C, domínio público): chave no código de convite, cada pacote cifrado e autenticado.
- **Código de convite:** endereços candidatos + chave, compactados e em base32 (~60–100 caracteres). O de resposta, igual.
- **Onde mora o código:** `ps2xRuntime/src/lib/online/` (arquivos novos em `patches/arquivos.txt`; nada em `ps2_runtime.h`, para não recompilar o código gerado). `libjuice` e `monocypher` como fontes no `vendor/` dos zips (sem internet na instalação, como as outras bibliotecas).

## 5. O lockstep em si

- **Quadro = leitura do pad.** O jogo lê o controle uma vez por passo de lógica; a k-ésima leitura é o quadro k nos dois PCs, qualquer que seja a velocidade.
- **Atraso de entrada D:** o botão apertado no quadro local k é usado no quadro k+D nos dois PCs. Cada pacote leva os botões dos últimos 8 quadros (pacote perdido não trava nada) e o número do último quadro recebido do outro.
- **Espera:** ao chegar na leitura k, o EE só segue com os botões dos dois jogadores para k. Faltando o do outro, a GameThread espera (não muda o estado do jogo). D escolhido pela medida de ida e volta: `D = teto((ida_e_volta/2 + variação) / 16,7 ms)`, mínimo 1, máximo 6.
- **Ritmo:** quem está à frente desacelera um pouco (pula a espera do vblank por 1 ms a menos/mais), para os dois ficarem lado a lado e a espera não dar trancos.
- **Início:** o anfitrião salva o estado (o save state de depuração, ~80 MB) e manda comprimido (DEFLATE, que a raylib já tem: `CompressData`); os dois carregam o mesmo estado e zeram o estado em C++ (§3, item 6).
- **Dessincronia:** a cada 60 quadros os dois trocam um hash da RAM do EE (sem as áreas do §3 que forem só imagem). Se diferir, os dois comparam hashes por página de 4 KB (8 mil páginas, ~64 KB) e o anfitrião manda só as páginas diferentes, comprimidas (normalmente poucos KB, sem pausa perceptível). Se ainda divergir, manda o estado inteiro (pausa de alguns segundos). O log grava as páginas que diferiram, para corrigir a causa.
- **Queda:** sem pacote do outro por 3 s, o jogo pausa e mostra "Reconectando"; 30 s depois, encerra a sessão e o anfitrião continua sozinho.

## 6. Tarefas, na ordem

### [x] O1 Medidor de determinismo (decide o caminho)
- **Fazer:** modo de diagnóstico que grava o hash da RAM do EE (e, separado, VU0, scratchpad e RAM do IOP) a cada leitura do pad num arquivo, rodando a partir de um save state com um roteiro de botões pelo relógio de leituras (`MKSM_PAD_CLOCK=reads`, `MKSM_AUTO_HOLD`). Um script compara dois arquivos e mostra o primeiro quadro diferente e os endereços que diferem (com os nomes conhecidos do `MODDING.md`).
- **Verificar:** rodar duas vezes o mesmo roteiro, de 5 min, em três saves (primeira luta, luta do Sub-Zero, Jade com a cabeça) e listar cada divergência com a causa provável (tabela do §3).
- **Pronto quando:** se sabe quais itens do §3 de fato pesam e onde aparecem. Não precisa rodar o jogo junto com o usuário.
- **Feito (14/12): o medidor.** `MKSM_DET_LOG=<arquivo>` grava, a cada leitura do controle 1, os hashes de quatro regiões: os 32 MB do PS2, os 32 MB a mais do runtime, o scratchpad e a RAM do IOP (`online/mksm_determinismo.cpp`, chamado do `ps2_pad.cpp`). `MKSM_DET_DUMP_AT=<leituras>` grava `det_ee_<k>.bin` e `det_iop_<k>.bin` nessas leituras. Com o medidor ligado, o load de um save state zera a contagem de leituras. `scripts/determinismo.py log_a log_b` mostra, por região, a primeira leitura diferente e a partir de qual a divergência fica de vez; `--ram dump_a dump_b` lista as faixas diferentes, com o nome das áreas conhecidas.
- **Achados (14/12):**
  - **Load de save state não serve de início (ainda):** duas rodadas do mesmo save ficaram iguais em tudo menos os contadores de quadro (`0x67B79C`, `0x678450`, `0x533490`...), um vblank à frente numa delas, e daí o tempo do jogo (`0x5B2018`) divergiu; também com `PS2X_UNCAPPED=1`. **Causa não confirmada:** o load é no ponto quieto do escalonador (`ARQUITETURA.md` §9, sem código recompilado na pilha), então não é a pilha do host; candidatos: a contagem de leituras zerada numa leitura que já estava a caminho (o pedido do load chega por outra thread), o som (abaixo) ou algo do IOP fora do save. **Para o O3:** achar a causa antes de usar o save como estado inicial da sessão (ou salvar e carregar num ponto fixo, como a leitura do controle).
  - **Do boot, com `PS2X_UNCAPPED=1`** (sem o pulo de quadro, item 1): uma rodada ficou igual até a leitura 1900 (passando pelo menu até a primeira sala); as diferenças eram as do item 3, a hora do PC (`0x563528`, guardada do `sceCdReadClock`), e as datas dos arquivos do cartão (`0x6593C0`, item 12). Os dois agora ficam fixos com `MKSM_RELOGIO=<segundos desde 1970>` (`CD.cpp`, `MemoryCard.cpp`).
  - **O som (item 9) pesa, e muito.** O handle CRI ADXF (`0x54FB60`, streaming do ADX) mudava numa leitura diferente em cada rodada. O `sceCdRead` do runtime é síncrono; quem varia é o consumo do som: o jogo pede mais dados quando a thread de áudio, em tempo real, gasta o buffer. Do boot até a primeira sala jogando (roteiro com botões, 4000 leituras): com o som, a RAM divergiu de vez na leitura 2683; com `PS2X_AUDIO=0`, as duas rodadas terminaram iguais (duas vezes). **Próximo (O2):** o estado que o IOP vê do som (fim de bloco, vozes) avançar pelos ciclos do IOP, e a thread de áudio só ler.
  - **Diferenças de passagem sem som:** na carga da primeira sala (leituras ~1830–1990) e de vez em quando, uma palavra em `0x771684` (contador, `0x66` contra `0x67`) fica uma unidade defasada e volta. Não muda o jogo, mas o hash do lockstep acusaria: achar a origem no O2 (ou tirar do hash).
- **Achados (22/12): as causas, todas achadas e consertadas no modo determinístico (O2).** Método: duas rodadas (ou os dois processos do lockstep), um registro de trocas de thread e interrupções com o ciclo do EE, e a RAM gravada no ciclo do primeiro evento fora do lugar (`ARQUITETURA.md` §6). (a) **O handle ADXF `0x54FB60` não mudava pelo consumo do som:** um "HACK MKSM" antigo simula o `sceCdCallback` da CRI **na thread da janela**, ligando o byte 3 dos 16 handles a cada quadro dela; cada PC ligava num ponto diferente, e a thread de som da CRI (a 4) andava ±32 ciclos, o que mudava o resto. (b) As vozes do SPU2 andavam na thread de áudio, em tempo real, e o driver do IOP lê ENVX, NAX e ENDX. (c) Na espera ociosa do escalonador, o timer do EE e o vblank eram escolhidos pelo relógio do PC: com o jogo atrás do relógio, a interrupção do timer 2 caía no ciclo do vblank seguinte num PC e na hora certa no outro. (d) Os eventos vencidos saíam em lotes por horário do PC (vblank e alarme do kernel em ordens diferentes). (e) A janela também gravava na RAM do jogo os textos traduzidos, os lutadores liberados e o fator do widescreen, e mudava o estado que o jogo lê (tela de dificuldade, "em partida", habilidades L3/R3). (f) **Save state:** o arquivo não guarda os ciclos do EE ainda não passados ao IOP (`m_iopPendingCycles`) nem o `cycleDebt` do IOP; o load agora zera os dois (duas cargas do mesmo arquivo andam iguais; falta medir). (g) `0x771684`: um contador que, no boot, uma rodada incrementava umas leituras antes da outra; depois de (a)–(e), não apareceu mais. **Medido:** com som, duas rodadas do boot iguais até a leitura 8.100 (o controle sem o modo: divergia de vez na 408).

### [ ] O2 Modo determinístico (`MKSM_ONLINE`)
- **Fazer:** os consertos do §3 que o O1 confirmar, todos atrás do modo online (fora dele o jogo não muda): eventos só por ciclos, pad por fila, relógio do CD fixo, estado do RPG zerado no load, matemática própria, configurações do anfitrião, cartão da sessão, `-ffp-contract=off` no build portátil.
- **Verificar:** O1 com 10 rodadas iguais em 10, nos três saves, no Linux; depois Linux contra Windows (Wine), mesmo roteiro. Desempenho fora do modo online igual ao de antes (`PS2X_PERF=1`, luta do Sub-Zero e primeira luta).
- **Pronto quando:** hash idêntico em todas as rodadas. **Se não fechar em tempo razoável, o plano para aqui e vale o plano B (§7).**
- **Feito em parte (22/12): `MKSM_DETERMINISTICO=1`** (o online liga sozinho; fora dele o jogo não muda): sem pulo de quadro; vozes do SPU2 pelos ciclos do IOP (`spu2AdvanceCycles`, fila de até 100 ms para a thread de áudio); espera ociosa e prazos por ciclos; o callback da CRI no vblank e o que a janela gravava na leitura do controle 1, com os botões finais (`mksm_online::quadroFixo`); hora fixa (`MKSM_RELOGIO`). No online, além disso: bloom desligado, idioma e widescreen do anfitrião, L3/R3 pelo lockstep, F6 e a troca de idioma travados. **Medido no Linux:** duas rodadas do boot com som, iguais até a leitura 8.100; dois processos em lockstep, iguais leitura a leitura (abaixo, O3). **Falta:** Linux contra Windows (Wine; matemática própria no lugar de `sin`/`cos`/`atan2` do `mksm_rpg.cpp`, `-ffp-contract=off`), as ações da janela do RPG (pegar nó, refazer, trocar atalho) pela fila do lockstep, as configurações do `mksm.ini` que mudam o jogo (`RPG_*`, `GOLPE_*`, `FRASE_*`, `MKSM_VERSUS_TODOS`...) vindas do anfitrião, o cartão de memória do anfitrião no convidado (item 12) e medir o save state como ponto de partida (f).

### [ ] O3 Lockstep na mesma máquina e na rede de casa
- **Fazer:** módulo `online/` com UDP simples (sem NAT ainda), fila de botões, atraso fixo, envio do estado inicial e hash a cada 60 quadros. Abrir por linha de comando: `--hospedar` / `--entrar 192.168.x.x`.
- **Verificar:** dois processos no mesmo PC por 30 min sem dessincronia; depois um no Linux e o outro no `.exe` pelo Wine (simula o amigo no Windows); depois com perda e atraso artificiais (`tc netem`: 60 ms, 5% de perda) sem travar. Dois PCs de verdade só quando o usuário tiver.
- **Pronto quando:** o usuário joga uma fase inteira no Ko-op com outro PC da casa, sem dessincronia.
- **Feito no código e testado no mesmo PC (22/12).** **Decisão:** a sessão começa **do boot**, não de um save state: os dois abrem o jogo já conectados e passam juntos pelos menus (o controle do anfitrião é o jogador 1; o do convidado, o 2). Assim não há estado de ~80 MB para mandar, e o save state fica para entrar no meio de uma partida, depois. Módulo `online/mksm_online.cpp`: `MKSM_ONLINE=hospedar[:porta]` ou `MKSM_ONLINE=entrar:<endereço>[:porta]` (UDP, porta 47800; IPv4, IPv6 ou nome), `MKSM_ONLINE_ATRASO=<quadros>` (padrão 2). Dá para pôr no `mksm.ini` (o `jogar.sh` exporta as linhas). O aperto de mão acontece antes de o jogo começar (até 120 s esperando o outro) e o anfitrião manda o atraso, a hora fixa, o idioma e o widescreen. Pacote: os botões ainda não confirmados (até 32 quadros, 6 bytes cada), a confirmação, o último hash e o eco do relógio (ping); reenvio a cada 8 ms numa thread de rede, que também responde nas cargas. A cada 60 quadros, hash dos 32 MB do PS2 (sem `0x771684`), comparado com o do outro: diferente = aviso de dessincronia na tela e no log (ainda sem correção automática). 3 s sem pacote: aviso; 30 s: a sessão acaba e o jogo segue com o outro jogador parado. Na tela, no canto: anfitrião/convidado, ping e atraso. **Teste:** `scripts/teste_online.sh SAIDA` (dois jogos no mesmo PC; `COOP=1`: Ko-op, Liu Kang do anfitrião e Kung Lao do convidado, cada um com a sua sequência de golpes e passos). **Medido:** Ko-op de 10 min (15.100 quadros, ~25 quadros/s cada, com os dois jogos no mesmo PC): 248 hashes conferidos, **0 dessincronias**, e as memórias dos dois (jogo, área do runtime, scratchpad e IOP) iguais em todas as 15.100 leituras; ping de 0,2–0,5 ms. **22/12, Linux contra o `.exe` no Wine (convidado), Ko-op:** 5 min, 0 dessincronias; por código de convite, idem; **20 min (39.400 quadros, 654 hashes conferidos): 0 dessincronias, 0 correções**, memórias iguais em todas as leituras; também com a abertura e os filmes tocando inteiros (FFmpeg do Linux contra o do Windows). **22/12, noite, rede simulada** (`MKSM_ONLINE_TESTE_REDE`, sem sudo: segura os pacotes recebidos e descarta uma parte), Ko-op de 4 min por linha, os dois jogos neste PC:

| Rede | Atraso escolhido | Esperas nos últimos 10 s | Dessincronias | Memória |
|---|---|---|---|---|
| nenhuma | 2 | anfitrião 235 (2,7 s: os dois jogos não cabem na CPU deste notebook) | 0 | igual em 6.250 leituras |
| 30 ms, 2% de perda | 2 | nenhuma | 0 | igual em 6.200 |
| 80 ms, 5% de perda | 4 | convidado 21 (54 ms, pior 9,9 ms) | 0 | igual em 6.200 |
| 160 ms, 10% de perda | 7 | nenhuma | 0 | igual em 6.250 |

**Falta:** o usuário com outro PC da casa.

### [ ] O4 Internet sem roteador
- **Fazer:** `libjuice` (ICE, STUN público, IPv6), códigos de convite e resposta, criptografia, relé TURN configurável (`ONLINE_RELE=` no `mksm.ini`, com um gratuito de padrão).
- **Verificar:** sem segundo PC, num só: os dois processos em "namespaces" de rede do Linux, cada um atrás de um NAT próprio (`ip netns` + `iptables MASQUERADE`), incluindo um NAT simétrico, que tem de cair no relé. Depois, quando houver: usuário e um amigo em casas diferentes, e o convidado no 4G do celular (CGNAT).
- **Pronto quando:** conecta pelo código em menos de 10 s em rede doméstica comum, sem mexer no roteador.

- **Feito no código (22/12), sem libjuice nem servidor nosso:** o anfitrião descobre os candidatos dele (IPv4 da rede de casa, IPv6 global e o IPv4 público visto por um servidor STUN público: `stun.l.google.com:19302`, `stun.cloudflare.com:3478`, pelo próprio socket do jogo) e mostra um **código de convite** (base32 sem letras confusas, em grupos de 5, com um byte de conferência; já vai para a área de transferência). O convidado entra com `entrar:<código>` (o atalho aceita código ou endereço), descobre os dele e mostra o **código de resposta**, que o anfitrião cola na janela com Ctrl+V. Aí os dois mandam pacotes um para o outro em todos os candidatos (o anfitrião, furos a cada 100 ms; o convidado, o hello), e o primeiro caminho que responder vale (o anfitrião aceita o pedido de qualquer endereço que já mandou hello válido). Entrar pelo endereço continua valendo (rede de casa, porta aberta, IPv6). Teste sem colar: `CODIGO=1 scripts/teste_online.sh` (o anfitrião lê a resposta de `MKSM_ONLINE_RESPOSTA_ARQ`). **Falta:** NAT simétrico e CGNAT dos dois lados (precisaria de relé TURN), criptografia dos pacotes (hoje só a sessão de 32 bits no hello), e o teste em duas casas.

### [ ] O5 Atraso automático e ritmo
- **Feito em parte (22/12):** depois da sessão, o convidado mede a ida e volta (6 pings) e escolhe o atraso: a ida (metade da volta) + 8 ms de folga, em quadros, nunca menos que o do anfitrião (`MKSM_ONLINE_ATRASO`), de 1 a 8 (30 ms de volta = 2 quadros, 80 ms = 3, 120 ms = 5). Vai no pronto e nos pacotes de quadros. **Medido com a rede simulada** (O3): 30 ms com variação de 5 → 2 quadros; 80 ms com variação de 10 → 4 (a pior das 6 medidas foi 92 ms); 160 ms com variação de 20 → 7.
- **Ritmo (22/12, noite):** a GameThread mede a espera pelos botões do outro (`esperas` no log, de 10 em 10 s). Depois de uma espera, o relógio do vblank recomeça de agora, sem correr para recuperar; e o PC à frente (folga menor de botões do outro) estica cada vblank 1 ms por meio quadro de diferença, até 4 ms (`ritmo N vblanks` no log; `MKSM_ONLINE_SEM_RITMO=1` desliga). **Medido:** com os dois a 60 numa cena leve, nenhum vblank esticado e nenhuma espera (o ritmo não freia à toa). Com o convidado preso num núcleo (28 vblanks/s contra 60 do anfitrião), o anfitrião segue o convidado e espera a cada quadro, com ou sem o ritmo (diferença grande demais para esticar); o ritmo tirou os picos (pior intervalo máximo do anfitrião de 92 para 59 ms; médio 48 → 47 ms) e as memórias ficaram iguais em todas as leituras. A diferença pequena, para a qual o ritmo foi feito (o Windows a 56 contra o Linux a 60 numa luta pesada), só se mede com dois PCs. Falta mudar o atraso no meio da partida.
- **Fazer:** medir ida e volta e variação, escolher D, ajustar o ritmo dos dois lados (§5); mudar D no meio da partida só em pausa ou tela de load.
- **Verificar:** jogar com 30 e com 80 ms de ida e volta: atraso de 2 e 3 quadros, sem trancos (`PS2X_PERF`: "pior intervalo" igual ao do jogo local).

### [ ] O6 Menu e acabamento
- **Feito (22/12): correção automática de dessincronia.** Quando os hashes divergem, o anfitrião marca um quadro um segundo à frente (vai nos pacotes de quadros); nesse quadro, os dois param na leitura do controle 1, o anfitrião pede os hashes das páginas de 4 KB do convidado (RAM do EE, RAM do IOP, scratchpad e o estado do RPG serializado) e manda só as páginas diferentes, em pedaços de 1 KB confirmados um a um; o convidado aplica e avisa. O aviso "DESSINCRONIA" some da tela quando termina. **Medido** com um byte estragado de propósito no convidado (`MKSM_ONLINE_TESTE_DESSINC=<quadro>`): Linux–Linux e Linux–Wine, 1 página copiada em ~90–140 ms, e as memórias iguais leitura a leitura do quadro da correção até o fim. `MKSM_ONLINE_SEM_CORRECAO=1` desliga (só avisa). **Limite:** corrige a memória, não o que está só na placa de vídeo ou nas filas das threads; uma causa que se repete volta a divergir (e é corrigida de novo, com aviso no log).
- **Feito (22/12, noite): aba Online na janela do F1.** Hospedar e Entrar (X duas vezes) reiniciam o jogo já no modo online: a sessão começa do boot nos dois. Entrar sem código (`MKSM_ONLINE=entrar`, também nos atalhos) pede o código de convite na tela de espera, com Ctrl+V, e aceita o que vier com espaço ou quebra de linha (quem copia do WhatsApp). Na sessão, a aba mostra o estado; sair do online é fechar o jogo. **Testado:** pelo roteiro da janela (`MKSM_GFX_SCRIPT`, passo `f` = F1), o jogo reinicia hospedando e mostra o código de convite, no build, na pasta portátil do Linux (pelo ld-linux da pasta) e no `.exe` pelo Wine (o processo novo herda a saída e o log); `CODIGO=2 scripts/teste_online.sh` (o convidado abre com `entrar` e "cola" o convite): conecta, e 3 min de Ko-op com as memórias iguais em todas as 4.650 leituras. Junto: fechar a janela na tela de espera fecha o jogo (antes, ficava 120 s esperando).
- **Fazer:** indicador de ping/atraso no canto, aviso de dessincronia e reconexão, ações da janela do RPG pela fila do lockstep (feitos em 22/12), F5/F6 desligados durante a sessão (o F6 travado; o F5 só grava um arquivo).
- **Pronto quando:** o usuário fecha uma fase inteira com um amigo online e acha mais rápido que o Parsec.

### [ ] O7 (opcional) Um código só
- **Fazer:** ponto de encontro gratuito (ex.: um Cloudflare Worker na conta do usuário) que troca os endereços pelo código de sala, para não precisar mandar a resposta de volta.

## 7. Plano B: transmissão de vídeo

Só se o O2 falhar. É o caminho do plano de 04/12 (codificador de hardware via FFmpeg, som em Opus, controle do convidado na porta 2, a mesma rede do §4). Funciona sem determinismo e o convidado não precisa do jogo, mas o atraso do convidado fica no nível do Parsec (~45–75 ms); dá para ganhar alguns milissegundos (capturar direto da GPU antes da janela, mostrar sem vsync no convidado), não para ficar claramente mais rápido. Nesse caso a recomendação é continuar no Parsec e não gastar semanas aqui.

## 7b. Enquanto o lockstep não existe (15/12)

O usuário jogou em dois pelo Parsec com o Windows de host: funcionou, com umas travadinhas (no Windows as lutas ainda
rodam ~20% atrás do Linux, `PLANO_WINDOWS.md`). O Parsec não hospeda no Linux (só Windows e Mac). Para hospedar no
Linux, que roda melhor: **Sunshine** no PC do jogo e **Moonlight** no do amigo (baixa latência; o controle do amigo
vira um controle virtual no host, que o jogo vê como mais um controle, então a escolha de dispositivo do menu R3
pode precisar de ajuste: jogador 2 = controle 2). A medir: latência e quadros com o jogo em 60 e a transmissão juntos.

## 8. Decisões do usuário (11/12)

1. **Os dois terem o jogo e a mesma versão:** aceito.
2. **Linux com Windows é obrigatório** (o usuário usa Linux; os amigos, Windows). O O2 só fica pronto com o hash igual entre o Linux e o `.exe` (Wine). A base ajuda: os dois instaladores já compilam sem `-march=native` (`PS2X_NATIVE_ARCH=OFF`), então não há FMA; falta `-ffp-contract=off` no runtime inteiro (hoje só no `gs_cpu_backend.cpp`) e a matemática própria do item 5 do §3. Compiladores diferentes (GCC do sistema no Linux, WinLibs no Windows) dão o mesmo resultado em float sem `-ffast-math` e sem contração.
3. **Segundo PC: só no futuro.** O1 a O3 se fazem num PC só (Linux + Wine); o O4 se testa com NATs simulados no Linux; o teste em casas diferentes fica para quando houver.
