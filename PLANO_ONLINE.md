# Plano: Ko-op online (04/12)

Pedido do usuário: jogar o Ko-op pela internet, de preferência P2P e sem lag. Formato dos outros planos: tarefas na ordem, cada uma com o que fazer, como verificar e quando está pronta.

## 1. Qual caminho

Há dois jeitos de dois PCs jogarem a mesma partida:

| | **A. Anfitrião transmite** (estilo Parsec / Remote Play Together) | **B. Os dois rodam o jogo** (lockstep, estilo emulador de luta) |
|---|---|---|
| Como funciona | Só o anfitrião roda o jogo. O convidado manda o controle e recebe vídeo e som comprimidos. | Os dois rodam o jogo inteiro e trocam só os botões de cada quadro. |
| Banda | ~5–15 Mbit/s do anfitrião para o convidado | ~10 kbit/s |
| Lag do anfitrião | nenhum | o atraso escolhido (2–4 quadros) |
| Lag do convidado | ida e volta + codificar/decodificar (~30–60 ms em rede boa) | o mesmo atraso do anfitrião |
| Exige | codificador de vídeo (NVENC/VAAPI/x264), nada no jogo | **determinismo bit a bit**: mesma RAM nos dois PCs a cada quadro |
| Risco | baixo: não mexe no jogo | alto: o runtime hoje **não é determinístico** (`ARQUITETURA.md`: o boot diverge 1 vez em 4; VU1, GS e IOP em threads; carga de disco com tempo real) |
| Save, RPG, `mksm.ini` | só os do anfitrião valem | os dois precisam ser idênticos |

**Decisão:** fazer o **A primeiro**, porque funciona sem depender de nada que ainda não existe e o jogo é um beat-'em-up cooperativo (30–60 ms no convidado é jogável; não é luta 1×1 de quadro perfeito). O **B fica como fase 2**, só se a fase de determinismo (O6) der certo. Rollback (GGPO) está fora: exigiria salvar e recarregar o estado inteiro (80 MB) várias vezes por quadro.

**P2P:** sim, nos dois caminhos. Conexão direta por UDP com perfuração de NAT (STUN); quando o NAT não deixa (CGNAT, NAT simétrico), um relé (TURN) ou VPN de malha (Tailscale/ZeroTier) como plano B. Nada de servidor nosso obrigatório.

## 2. Como fica para o usuário (caminho A)

1. Anfitrião: menu **Online → Hospedar**. O jogo mostra um **código de sala** (ex.: `MKSM-7F3K-Q2`) que embute IP/porta públicos.
2. Convidado: abre o mesmo `ps2EntryRunner` com `--convidado` (não precisa do ISO), digita o código.
3. O convidado vira o **jogador 2**: o controle dele entra na porta 2 do anfitrião (`MKSM_AUTO_PAD`/porta 2 já existem). A tela dele mostra o vídeo do anfitrião.
4. Medidor no canto (F12): ping, quadros perdidos, banda.

## 3. Arquitetura (caminho A)

```
ANFITRIÃO                                         CONVIDADO
GameThread ─ jogo normal, 2 controles             rede UDP ─▶ decodificador ─▶ janela (Present)
Present/cópia do quadro ─▶ codificador H.264/HEVC ─▶ │
SPU2 (som) ─▶ Opus 48 kHz ──────────────────────────▶ │       som ◀─ Opus
porta 2 ◀── estado do controle (a cada 4 ms + a cada mudança) ◀── teclado/controle
```

- **Captura do vídeo:** o renderizador por lotes já faz uma cópia do quadro exibido num anel para a janela (`GSHwBackend::record`/`takeNewest`). O codificador pega dali, na resolução de saída (padrão 2×, ou 1× para economizar banda), sem esperar a GameThread.
- **Codificador:** FFmpeg (`libavcodec`) com, nesta ordem: NVENC, VAAPI/QSV/AMF, x264 `ultrafast tune=zerolatency`. Sem B-frames, GOP longo com intra-refresh, quadro a quadro (sem fila). Taxa adaptativa (começa em 8 Mbit/s, sobe/desce pela perda).
- **Som:** o mixer da SPU2 entrega amostras; Opus em pacotes de 10 ms.
- **Controle:** estado completo (16 botões + 4 eixos = 12 bytes) com número de sequência, mandado repetido (cada pacote leva os 3 últimos estados): perda não trava nada.
- **Transporte:** UDP próprio, pequeno: pacotes de vídeo fatiados (≤1200 bytes), número do quadro, FEC simples (XOR a cada 8) e pedido de quadro-chave quando faltar pedaço. Criptografia com chave tirada do código de sala (libsodium `crypto_secretbox`).
- **Conexão:** STUN público para descobrir o endereço, os dois mandam pacotes um ao outro ao mesmo tempo (perfuração). Falhou em 5 s: avisa e sugere Tailscale/ZeroTier (o código aceita IP direto) ou relé TURN configurável em `mksm.ini` (`ONLINE_RELE=`).
- **Onde mora o código:** `ps2xRuntime/src/lib/online/` (arquivos novos, entram em `patches/arquivos.txt`); nada em `ps2_runtime.h` (não recompilar o código gerado). Dependências novas: FFmpeg e libsodium (Linux: pacotes do sistema; Windows: DLLs no zip).

### Orçamento de lag (convidado, rede boa)

| Etapa | ms |
|---|---|
| controle → rede | 1–4 |
| ida (internet, mesma região) | 10–30 |
| jogo processa (1 quadro) | 16 |
| codificar (NVENC) | 3–5 |
| volta | 10–30 |
| decodificar + mostrar | 5–10 |
| **total** | **~45–95** |

Para cortar: codificar por fatias (manda a 1ª fatia antes de terminar o quadro), mostrar sem vsync no convidado, 1× em vez de 2×.

## 4. Tarefas (caminho A), na ordem

### [ ] O1 Controle remoto na porta 2 (sem vídeo)
- **Fazer:** módulo `online/rede` (UDP, sequência, repetição) e `online/controle`: o anfitrião aplica o estado recebido na porta 2 do pad (o mesmo ponto onde o segundo controle físico entra).
- **Verificar:** dois processos no mesmo PC (`--hospedar` / `--convidado 127.0.0.1`), o convidado só manda teclado; o jogador 2 anda no Ko-op do anfitrião. Com `tc netem` (100 ms, 5% de perda) ele continua andando sem travar.
- **Pronto quando:** o usuário controla o jogador 2 de outro PC da casa.

### [ ] O2 Vídeo
- **Fazer:** codificador no anfitrião lendo o anel de cópias do quadro; decodificador e janela no convidado (o `ps2EntryRunner --convidado` abre só a janela, sem o jogo).
- **Verificar:** latência medida com um quadrado que pisca ao apertar um botão (anfitrião desenha, convidado cronometra); meta < 60 ms em LAN. Desempenho do anfitrião: perder no máximo 2 quadros/s (medir com `PS2X_PERF=1`).
- **Pronto quando:** convidado joga em LAN sem notar diferença do local.

### [ ] O3 Som
- **Fazer:** Opus da saída da SPU2; buffer adaptativo de 40–80 ms no convidado.
- **Verificar:** sem estalos em 10 min; sincronia com o vídeo (o som de golpe junto com o acerto).

### [ ] O4 Internet: código de sala, NAT, criptografia
- **Fazer:** STUN, perfuração, código de sala, `crypto_secretbox`; plano B por IP direto (Tailscale/ZeroTier) e `ONLINE_RELE`.
- **Verificar:** dois PCs em casas diferentes (o usuário e um amigo); um teste atrás de 4G (CGNAT) para conferir que o plano B avisa direito.
- **Pronto quando:** conecta pelo código em < 10 s em rede doméstica comum.

### [ ] O5 Menu e acabamento
- **Fazer:** item "Online" no menu do runtime (Hospedar / Entrar / código), medidor no F12, taxa adaptativa, quadro-chave sob pedido, queda e reconexão (o jogador 2 fica parado enquanto cai, como controle desligado).
- **Verificar:** derrubar a rede do convidado por 10 s e voltar: a partida segue.
- **Pronto quando:** o usuário fecha uma fase inteira com um amigo online.

## 5. Fase 2 (opcional): lockstep P2P

Só vale se der para provar determinismo. Ganho: banda mínima e o mesmo atraso para os dois, sem codificador.

### [ ] O6 Determinismo (pré-requisito)
- **Fazer:** modo `PS2X_DETERMINISTICO=1`: VU1, GS e IOP em linha (sem threads, como `PS2X_VU1_THREAD=0`/`PS2X_GS_ASYNC=0`), tempo do jogo só pelo contador de quadros (vsync por quadro, não relógio), carga de disco com tempo fixo, RNG do jogo confirmado como dependente só da RAM.
- **Verificar:** rodar duas vezes o mesmo roteiro de controle (`MKSM_AUTO_HOLD`) por 10 min e comparar o hash da RAM a cada quadro; tem de bater 10 vezes em 10, e entre Linux e Windows.
- **Pronto quando:** hash idêntico. Se não bater, a fase 2 para aqui e o caminho A fica sendo o online.

### [ ] O7 Lockstep com atraso
- **Fazer:** os dois começam do mesmo save state (o anfitrião manda o arquivo), trocam os botões do quadro N+atraso, e só avançam o quadro N com os dois botões em mãos; hash da RAM a cada 60 quadros para detectar dessincronia (se divergir, o anfitrião reenvia o estado).
- **Verificar:** 30 min sem dessincronia em internet; atraso de 3 quadros (~50 ms) igual para os dois.

## 6. Riscos e decisões do usuário

- **Desempenho do anfitrião:** codificar 2× em CPU (x264) pode tirar quadros no notebook; com NVENC é quase de graça. Decisão: transmitir em 1× se não houver codificador de hardware.
- **Upload do anfitrião:** precisa de ~8 Mbit/s de subida. Abaixo disso, baixar para 720p/4 Mbit/s.
- **Legal:** o convidado não recebe o ISO nem arquivos do jogo, só vídeo e som da partida do anfitrião.
- **Para o usuário decidir:** (1) começar pelo A, como proposto? (2) Vale a pena a fase 2 (semanas de trabalho no determinismo)? (3) Tem um amigo e um segundo PC para os testes O1–O4?
