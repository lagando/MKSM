# Áudio: estado atual e plano (05/11)

> **Histórico (05/11).** Este plano levou ao som atual: os bancos de som do IOP, o SPU2 com reverb aproximado e os filmes tocados direto do `.SFD` funcionam (README, "Status"). O mapa atual de bancos e RPCs está no `ARQUITETURA.md` §8.

## Como está hoje

- **SPU2 não é emulado.** No IOP (`ps2xIOP/src/emulator/core/iop_memory.cpp`), as escritas nos registradores do SPU2 (`0x1F900000`–`0x1FA00000`) só vão para um mapa. Uma DMA para o SPU2 (canais 4 e 7) só marca o status e dispara a interrupção depois de um atraso; os dados não vão para lugar nenhum. Não existe RAM de som nem vozes, e nada sai.
- **`PS2AudioBackend`** (`ps2xRuntime/src/lib/ps2_audio.cpp`) é um tocador de amostras VAG por RPC, feito para outro jogo. O MKSM nunca o chama.
- O raylib já abre o dispositivo de áudio (`InitAudioDevice` em `ps2_runtime.cpp`).

## Como o MKSM faz som

Tudo passa pelos módulos reais do IOP, rodando no interpretador:

| Módulo | Papel |
|---|---|
| `LIBSD.IRX` | biblioteca da Sony para o SPU2 (`sceSd*`): registradores, transferências |
| `SDRDRV.IRX` | driver de som da Sony: efeitos sonoros tocados por vozes a partir da RAM de som |
| `CRI_ADXI.IRX` | ADX da CRI: decodifica música e falas no IOP e manda PCM ao SPU2 por **AutoDMA** |
| `SNDFI.IRX` | camada de som do jogo por cima dos anteriores |

**Medido (live, 75 s):** o ADX usa AutoDMA nos dois núcleos (`ADMAS` = 1 no núcleo 0 e 2 no núcleo 1). Cada transferência tem 2 KB (`BCR` = 32 blocos de 16 palavras), o que dá 512 quadros estéreo de 16 bits, ou 10,7 ms a 48 kHz.

**Corrigido:** o atraso dessa DMA era de 1.024 ciclos, ~384× mais rápido que o tocar real. O driver ADX decodificava áudio sem parar, e isso era a maior parte do custo do IOP. Agora a DMA com AutoDMA ligado leva 768 ciclos do IOP por quadro, o tempo real. Isso também é a base para tocar o som de verdade.

## Passo 1 feito: música e falas (05/11)

- `IopMemory` guarda o bloco (`MADR`, tamanho) de cada DMA com AutoDMA e o entrega ao *sink* quando a DMA termina (`finishSpuDma`, chamado ao despachar a IRQ 0x24/0x28). Interface: `ps2xIOP/include/ps2x/iop/spu2_stream.h`.
- `ps2xRuntime/src/lib/ps2_spu2_stream.cpp` separa o bloco (por KB: 256 amostras esquerdas, depois 256 direitas), guarda num anel de 0,5 s por núcleo e mistura os dois núcleos numa `AudioStream` do raylib (48 kHz estéreo, callback na thread de áudio).
- `PS2X_AUDIO=0` desliga; `PS2X_SPU2_DUMP=<arquivo>` grava a mistura em PCM cru (16 bits estéreo, 48 kHz).
- **Formato conferido na gravação crua:** 256+256 por KB é o único arranjo contínuo (os outros dão saltos ~10× maiores nas fronteiras). Música no menu, silêncio no carregamento e outra música na fase.
- **Ainda não ouvido por uma pessoa.** Dois pontos para escutar:
  - nas emendas de cada bloco de 256 amostras o sinal dá um degrau ~2× maior que o passo normal (sem trocar canal nem deslocar amostra). Pode ser do próprio ADX ou um estalo a ~187 Hz;
  - quando o jogo roda abaixo de 60 campos/s (fase), o tempo emulado anda mais devagar que o real e o som chega mais devagar que toca: o anel esvazia e entra silêncio. Corrigir com reamostragem pelo ritmo de chegada, se incomodar.

## Primeira escuta (05/11)

Relato: zumbido agudo nas telas; sem som ao escolher opção e dar start (efeitos, esperado: vozes não emuladas); na fase dá para reconhecer o som, mas muito picotado.

**Zumbido: corrigido (05/11).**
- O espectro tinha os harmônicos de 187,5 Hz (48000/256): nas emendas de 256 amostras, blocos começavam fora de fase ou repetiam as últimas 64 amostras.
- Origem: o mixer do ADX (`CRI_ADXI`, laço em `0x56500`–`0x567c8` com base `0x51e00`) soma 32 amostras por volta das filas de PCM decodificado de cada stream. A thread decodificadora estava faminta e o mixer relia dados velhos. O culpado era o atalho do IOP que cobrava 16× os ciclos de threads que não cedem: ela recebia 1/16 das instruções por segundo de tempo emulado.
- Correção: atalho removido. Depois do AutoDMA no ritmo real ele não economizava quase nada (fase 33–40 sem ele, 34–42 com ele). Emendas: salto na emenda / salto dentro do bloco de 13,9 para ~0,8–1,0; harmônicos iguais às frequências vizinhas.
- **Não funcionou antes:** manter o `CHCR` ocupado até a IRQ ou avançar `MADR`/`BCR` no fim da DMA: o driver para de mandar música. Ele alterna dois buffers de 2 KB (`MADR` 0x609C0/0x611C0) e reescreve `BCR`/`MADR` a cada disparo.

**Som picotado na fase: corrigido (05/11).** A fase roda a ~35–40 campos/s, então o som chega mais devagar do que toca. Agora cada núcleo toca com velocidade proporcional ao quanto tem na fila (cheia com 100 ms: velocidade normal; abaixo disso, mais lenta e mais grave, sem buracos; acima, até 10% mais rápida para alcançar). Medido: 0 silêncios de 10 ms na fase (antes faltavam pedaços).

**Nota de teste:** sem `MKSM_AUTO_PAD` o jogo fica na tela de título, que não tem música; o PCM sai todo zero e parece defeito, mas não é.

## Passos 2 e 3 feitos: RAM de som e vozes (05/11)

- **Por que não havia efeito nenhum:** o `sm.toml` trocava `sceSdRemote`, `sceSdRemoteInit` e `sceSdTransToIOP` do EE por stubs (`Kernel/Stubs/Audio.cpp`). O jogo manda os bancos de som e os comandos do `SDRDRV` por essas funções, e o stub só respondia "pronto". Tirados da lista, o código real faz o RPC ao `SDRDRV` no IOP e os bancos chegam à RAM de som por DMA (blocos de 32 KB no núcleo 1).
- **`ps2xIOP/src/emulator/core/spu2_voices.cpp`:** RAM de som de 2 MB (DMA sem AutoDMA e porta `STD` a partir do `TSA`), 24 vozes por núcleo com ADPCM (laços pelos flags do bloco), pitch (interpolação gaussiana de 4 pontos do hardware, tabela do psx-spx), ADSR (fórmula do SPU do PS1/PS2), volume fixo, `KON`/`KOFF`, `VMIXL`/`VMIXR` e `MVOL`. O IOP lê das vozes `ENVX`, `NAX` e `ENDX`; o resto dos registradores segue guardado como antes.
- A mistura roda na thread de áudio (`fillStream`), somada à música do AutoDMA, em tempo real do host. Com o jogo abaixo de 60 campos/s, os efeitos tocam na velocidade certa e a música desacelera um pouco.
- **Não emulado:** reverb, ruído, modulação de pitch, IRQ por endereço, varreduras de volume (tocam a meio volume).
- Teste: "SPU2 voice plays an ADPCM sample until its loop end" (`ps2x_tests iop`).

## Engasgos no menu: corrigidos (04/11)

- **Medido:** no menu o emulador às vezes fica ~300 ms sem mandar nada (o jogo esperando o GS) e depois manda tudo de uma vez. Num trecho de ~8 s ele roda a 65% do tempo real. A fila de 100 ms esvaziava; a velocidade (e o tom) caía até 0,3× ou entrava silêncio.
- **Agora:**
  - a fila mira 400 ms (anel de 2 s por núcleo);
  - o andamento segue o ritmo de chegada medido (média de ~1 s) e é corrigido pelo nível da fila;
  - o andamento muda por time stretch WSOLA, sem mudar o tom: grãos de 1.024 quadros com 50% de sobreposição, cada um colocado a ±128 quadros onde melhor continua o anterior. Andamento 1 reproduz o sinal exato;
  - depois de esvaziar, só volta a tocar com 200 ms na fila.
- **Resultado:** num trecho de 30 s com menus, nenhum esvaziamento depois da música começar (antes, 20–100 por segundo no trecho lento) e nenhum salto acima de 8.000 na gravação.
- **Limite:** na fase com a máquina ocupada (~0,2–0,3× do tempo real) o andamento chega ao piso de 0,3× e ainda há silêncios curtos.

## Efeitos ásperos: interpolação gaussiana (04/11)

- Relato: o fogo do menu soava estranho. Os efeitos do menu tocam amostras de ~8 kHz (pitch `0x2B4`). A interpolação linear deixava imagens agudas fortes acima de 4 kHz, um chiado metálico. O SPU2 real usa interpolação gaussiana de 4 pontos (tabela de 512 valores do psx-spx), que filtra esses agudos. Agora as vozes usam a mesma tabela.
- Teste: a suíte `iop` confere a saída de uma amostra constante pelos pesos gaussianos (somam `0x7F80`).
- Conferido no log do menu: nenhuma voz usa ruído (`NON` = 0) e o volume de saída do reverb (`EVOL`) é 0, então nem o ruído nem o reverb explicam o som do fogo.

## Fogo estourado: pitch errado por stubs de double (05/11)

- A interpolação gaussiana não mudou o relato. A causa real: todo efeito do `SNDFI` saía com pitch `0x2B4` (8,1 kHz) em vez de `0x759` (22.050 Hz, a taxa das amostras). O fogo, com energia em ~15 Hz nessa taxa, virava um ronco subsônico.
- **Caminho:** `SNDFI` calcula o pitch como `cents_da_amostra − base` (função em `0x56f0` do módulo). As amostras têm −1347 cents (22.050 Hz). `base` é o segundo argumento do RPC de inicialização (`0xb7b8`), e o EE mandava 1731 = 1200/ln 2, sinal de `1200 × log(x)/log(2)` com `log(x)` devolvendo 1.
- **Origem:** `log`, `sqrt` e `floor` (double) estavam na lista `stubs` do `sm.toml` com stubs de `float` (ver `ARQUITETURA.md`). Tirados da lista, o código recompilado roda e o pitch sai `0x759`.
- Descartado no caminho: amostras corrompidas (cabeçalhos ADPCM todos válidos), mudança de volume ou pitch durante a nota (nenhuma), ruído e reverb (desligados no menu), o ADX (entrada limpa) e o time stretch (não acrescenta agudos numa simulação com a música real).

## Zumbido e estalos no menu: canal direito do ADX (05/11, corrigido)

- **Sintoma:** no stream que o IOP entrega por AutoDMA, o canal direito tinha saltos grandes nas amostras 0 e 96 de cada bloco de 256 (~1.000 estalos em 12 s); o esquerdo era limpo.
- **Caminho do som (descoberto):**
  1. a música é decodificada no **EE** (`sub_00435268`: decodificadores ADX mono e estéreo, com a chave de criptografia do ADX);
  2. o EE grava em dois anéis de 16 KB (esquerdo `0xA5D8C0`, direito `0xA61980`) e manda cada canal ao IOP por `sceSifSetDma` (rotina `0x4317C8`: envia `min(dados, espaço livre no IOP)` por canal);
  3. no IOP, o `CRI_ADXI` copia 256 amostras de cada anel (`0x12E700` / `0x132800`) para o buffer do mixer (`+0xA27C`), mistura (`+0x3990`, `+0x45A8`) e escreve o buffer de AutoDMA (`+0x4C70`).
- **Causa:** o canal direito recebia menos espaço livre que o esquerdo e ficava ~30 ms atrás; o mixer do IOP lê os dois canais juntos e pegava o direito ainda da volta anterior do anel. O espaço livre vem do estado que o CRI atualiza dentro de `CpuSuspendIntr`. Nosso IOP trocava de thread a cada 256 instruções mesmo nesse trecho, e a leitura do estado via o esquerdo atualizado e o direito não.
- **Correção:** `runCycles` não troca de thread enquanto as interrupções estão suspensas (`ARQUITETURA.md`). Resultado na mistura final: estalos no direito 1.004 → 0; energia acima de 8 kHz no direito 0,0955% → 0,0001%. Menu a 60 quadros/s; o jogo chega à fase.
- **Tentado e descartado:** segurar a interrupção de DMA enquanto suspensas (trava o carregamento da fase); copiar o bloco de AutoDMA quadro a quadro; lotes menores de ciclos do IOP (512 trava, 8 fica lento).
- **Achado no caminho, corrigido:** `LWL`/`LWR` seguidos no mesmo registrador perdiam os bytes do primeiro (o interpretador do IOP não repassava o valor ainda no atraso de carga). Teste em `ps2x_tests iop`.
