# Guia de modificação do Mortal Kombat: Shaolin Monks (recompilado)

Tudo o que já sabemos e que serve para criar mods: personagens, fases, música, menus, vídeos e regras do jogo. O jogo agora roda como código C++ nativo, o que dá dois caminhos:

1. **Mudar dados:** arquivos do disco (`GAMEDATA.WAD`, filmes, sons).
2. **Mudar código:** substituir qualquer função do jogo por uma função C++ nossa, sem tocar no ELF.

Etiquetas usadas, iguais às do `PLANO.md`:
- **[medido]**: visto rodando.
- **[lido]**: lido no código ou nos dados.
- **[hipótese]**: ainda não confirmado.

Endereços são do **SLUS_210.87 (NTSC-U, v1.02)**; outras versões têm outros endereços.

> **Regra legal:** mods distribuem só patches, scripts, ferramentas e dados criados por você. Nunca o ISO, o ELF, arquivos extraídos (`extraido*/`) ou o C++ gerado (`output/`). Cada pessoa usa o próprio disco.

---

## 1. Como o jogo é carregado (onde entrar)

| Peça | Onde | O que é |
|---|---|---|
| ELF do jogo | `extraido_full/SLUS_210.87` | código do EE, recompilado em `output/sub_*.cpp` (um arquivo por função) |
| Raiz do "CD" | pasta do ELF (`extraido_full/`) | o runtime lê os arquivos **direto do disco do PC** [lido, `ps2_runtime.cpp`: `cdRoot = elfDirectory`] |
| Lista de arquivos | `FILELIST.DIR` | texto: `WADCRC.BIN`, `GAMEDATA.WAD`..`WAJ`, 8 filmes `.SFD` |
| Dados do jogo | `GAMEDATA.WAD` + `.WAE`..`.WAJ` | um arquivo lógico de ~2,8 GB partido em 7 pedaços de 400 MB |
| CRC dos dados | `WADCRC.BIN` (28 KB) | o jogo tem `FreeWadCRCBuffer` e `FreeTextCRCBuffer`; mexer no WAD pode exigir atualizar ou desligar a checagem [hipótese] |
| Filmes | `FRONT/MOVIES/*.SFD` | CRI Sofdec: MPEG + áudio ADX |
| Módulos IOP | `IOP/*.IRX` | áudio CRI ADX (`CRI_ADXI`), driver de som `SNDFI`, cartão, controle |
| Extras | `CLASSIC/MK2.SR` | o MK2 de arcade desbloqueável (ROMs dentro, ex. `mk2eerom.rom`) |
| Extras | `SURREAL/` | demo de *The Suffering 2* (outro ELF, `SLUS_211.89`) |

Como o CD é uma pasta, **trocar um arquivo é só sobrescrever o arquivo em `extraido_full/`**. Não precisa refazer ISO.

### Ferramentas do projeto

```bash
scripts/run.sh log.txt 120
```

```bash
cd PS2Recomp && MKSM_SKIP_INTRO=1 ./out/build/ps2xRuntime/ps2EntryRunner ../extraido_full/SLUS_210.87
```

- `MKSM_SKIP_INTRO=1`: pula os filmes de abertura (flag do próprio jogo em `0x513A04`).
- `MKSM_AUTO_PAD=xs`: aperta X/Start sozinho, para testes automáticos.
- `PS2X_SCREENSHOT_DIR=pasta`: grava a tela a cada 600 quadros.
- `PS2X_PROFILE=N`: espera N s, amostra 20 s e escreve `ps2_profile.txt`.
- Disassembly MIPS de qualquer endereço do ELF:

```bash
llvm-objdump -d --triple=mipsel --mcpu=mips3 --start-address=0x383560 --stop-address=0x383668 extraido_full/SLUS_210.87
```

- O código gerado traz o assembly original em comentário: `grep -n "0x2cd6dc" output/sub_*.cpp`. Endereços constantes já aparecem resolvidos (`FAST_WRITE32(0x4F6E98u, ...)`), então `grep 0x4F6E98u output/*.cpp` acha quem escreve num endereço fixo.

---

## 2. Mudar código: substituir funções do jogo

Esta é a ferramenta mais poderosa do mod. O runtime tem uma tabela "endereço do jogo → função C++". Dá para trocar qualquer entrada:

```cpp
// PS2Recomp/ps2xRuntime/src/lib/game_overrides_mksm.cpp
void sub_001D32E0_0x1d32e0(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime); // original

void minhaVersao(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
{
    // antes: ler/alterar argumentos em ctx ($a0 = getRegU32(ctx, 4) ...)
    sub_001D32E0_0x1d32e0(rdram, ctx, runtime);   // chama o original (opcional)
    // depois: valor de retorno em $v0 (setReturnS32(ctx, x))
}

// dentro de applyMksmOverrides(PS2Runtime &runtime):
runtime.replaceFunction(0x1D32E0u, minhaVersao);
```

- Exemplo real: o `skipIntro` nesse mesmo arquivo liga a flag `0x513A04`, chama a função original e restaura a flag.
- `ps2_game_overrides::bindAddressHandler(runtime, endereço, "nomeDoStub")` liga um endereço a um stub HLE já existente (lista em `ps2_call_list.h`).
- `sm.toml` → `stubs = ["nome@0xENDERECO", ...]`: troca na hora de gerar o código. Exige rodar a recompilação de novo (`scripts/recomp.sh`).
- A RAM do PS2 é `rdram` (32 MB). Ler e escrever é `memcpy(rdram + endereço, ...)`.
- Convenção de chamada (EABI do PS2): argumentos em `$a0..$a3, $t0..$t3` (regs 4–11); do 9º em diante na pilha, em `sp+0`, `sp+8`, `sp+0x10` (8 bytes cada). Retorno em `$v0` (reg 2). Float em `$f12`/`$f0`.

**Cuidado:** a substituição vale para chamadas feitas por `jal`/ponteiro que passam pela tabela. Funções que o recompilador colocou inline dentro de outras não são afetadas.

### Achar quem escreve um valor (técnica usada no bloom)

Para descobrir quem grava um endereço:
1. Proteger a página do host (`mprotect(PROT_READ)` em `rdram + endereço`).
2. No `SIGSEGV`, logar o `RIP` e o backtrace, liberar a página e ligar o passo único (flag TF).
3. No `SIGTRAP`, proteger de novo.
4. `addr2line -f -e ps2EntryRunner <offset>` dá o nome `sub_XXXXXXXX`, ou seja, a função do jogo.

O código completo desta técnica está na seção 5A.16 do `PLANO.md` (foi removido do runtime depois do uso).

---

## 3. Símbolos e endereços conhecidos

### Depuração e trapaças (o jogo ainda tem o código de debug)

| Nome | Endereço | Notas |
|---|---|---|
| `gGodMode` | `0x4C7778` | global; `GodModeToggle` `0x1AAAD8`, `SetGodModeText` `0x1AAE10` (textos `0x666`/`0x667`) [lido, OGmidway] |
| `G_Free_Camera` | `0x511378` | câmera livre; `SelectFreeCam` `0x1AA558`, `SelectFreezeCam` `0x1AA5B8` |
| `DebugMenuSetup` / `DebugMenuUpdate` | `0x1AAE80` / `0x1A88D8` | menu de debug original; `DebugMenuWin` `0x4C73A0` |
| `gMenuSystem` | `0x5D1DE0` | sistema de menus; `SelectWindowId` `0x5D2724`, `ActiveWindowId` `0x5D2728` |
| `gObjectNum` | `0x50C134` | contagem de objetos |
| `gTest_no_particle_update` | `0x6BEE10` | desliga partículas |
| Tamanho do jogador | `0x33C0` bytes por jogador | [lido, OGmidway] |

Strings de menus de debug presentes no ELF: `Debug Menu` (`0x577D70`), `Level Select` (`0x573A30`), `Warp Player Menu` (`0x577F50`), `Fatality Level Menu`, `Moves List Menu`, `setfatalitylevel`. Endereço de memória = posição no arquivo + `0xFF000` (os números antigos desta linha eram posições no arquivo).

Seleção de sala do menu de debug [lido, dis + medido 09/11]:
- Tabela `{nome, sala}` de 8 bytes em `0x4B0DD0`: Ermac `0x6C`, Reptile `0x90`, KMJ `0xC3`, Baraka `0x0F`, Goro Battle `0x2F`, Scorpion `0xA0`, Final `0x49`, WuShi `0x67`, Evil Monastery `0xC0`, Tombs `0x1E`, Forest `0x80`. Os itens do menu (`Level Select`, `Room Select`, ...) vêm logo antes, em `0x4B0DA4`.
- O menu é montado em `func_1406D8`; a entrada do controle é `func_13F738`. Ao escolher, ele grava `[0x4D8C08] = 1`, `[0x5E2FC4] = [0x6427B0] = sala` e chama `func_1BB8A8(sala)` (inicia a sala).
- No jogo normal, `func_1BB8A8(0x60)` é chamada no boot (de `0x1296FC`) e ao começar o jogo (de `0x1310AC`, ~46 s com `MKSM_AUTO_PAD`): `0x60` é o Goro's Lair.
- A cutscene de abertura do Goro's Lair (~56 a ~120 s ao vivo) não sai com Start (testado com toques a cada 5 s).

### Memória, arquivos e carga

| Nome | Endereço |
|---|---|
| `Memory_Initialise` / `Memory_AllocBlock` / `Memory_SetBlock` | `0x20ECD0` / `0x20F058` / `0x210B28` |
| `alloc_blocks` (128 × 104 bytes) | `0x64E998` |
| `StartAsyncLoadFile` / `AsyncLoadStatus` / `GetAsyncFileSize` | `0x2123A0` / `0x2123C8` / `0x211878` |
| `Async_DataLoad` (máquina de carga, pedidos de 52 bytes) | `0x378A30` |
| `async_load_info` / `async_info` / `file_info` | `0x4EF7E0` / `0x755AB8` / `0x651E30` |
| `cPxFileInterface_*` (carga/status/fecha) | `0x370A70` / `0x370A98` / `0x370AE8` |
| Handle CRI ADXF (16 slots × `0x44`) | `0x54FB60` |
| Descompressão EWDF dos itens do WAD | `0x466690`, `0x4667F8` [lido, OGmidway] |
| Registro de callbacks de carga | `0x379078` (56 callbacks constantes; `tests/find-async-callbacks.py` no OGmidway) |

### Vídeo e GS

| Coisa | Valor [medido] |
|---|---|
| Resolução de desenho | 640×224 por campo (entrelaçado); XYOFFSET da cena 1728,1936 |
| Framebuffers | página `0x00` e `0x46` (CT32, largura 640), alternando |
| Z-buffer | página `0x8C`, Z24, teste `GREATER` (maior = mais perto) |
| Rascunho do bloom | mesma página `0x8C`, 320×128 (XYOFFSET 1888,1992) |
| Cópias de profundidade | `0x12C` (meia resolução) e `0x14C` |
| Parâmetros do bloom | `0x4F6E70`: `+0x1C` ganho das passadas, `+0x28` limiar (`0xFF` = bloom desligado) |
| Configuração visual da fase | `0x1E5858` copia 0x2C bytes do arquivo da fase para `0x4F6E70` |
| Efeito "flash" | `0x2CD700` (liga) / `0x2CD6C0` (restaura) / `0x2CD830` (rampa) |
| Espera do quadro (30 fps) | `0x274688` gira até o contador de vsync em `0x67B79C` andar 2; um mod de 60 fps começa aqui (e na lógica que assume 2 vsyncs por quadro) |
| Ambiente de desenho + clear por quadro | `sceGsPutDrawEnv` `0x383668`, montado por `sceGsSetDefClear` `0x383560` |

Mod fácil: **intensidade do bloom**. Gravar outro valor em `0x4F6E70+0x28` depois que a fase carrega (por exemplo, substituindo `0x1E5858` por uma versão que chama a original e corrige o valor). `0xFF` desliga o bloom; valores maiores cortam mais o escuro e deixam só o brilho forte.

---

## 4. Fases

- **Nomes e IDs:** a tabela de mapas fica em `0x480910..`, com "This is map N" e o nome. Exemplos: 176 = `Goro's Lair`, 172 = `The Pit`, 173 = `The Dead Pool`, 177 = `The Tower`, 178 = `The Living Forest`, 181 = `The Ice Falls`, 182 = `Kahn's Arena`, 183 = `Wu-shi Arena`, 192 = `Evil Monastery - Map 1`, mais os mapas de Survival/Vs/Practice [lido].
- **Carga:** cada fase é um conjunto de entradas do WAD. O jogo processa por tipo: `ProcessLoadedRegionWad`, `ProcessLoadedObjectTextureWad`, `ProcessLoadedWuppetsWad`, `New_Particle_Add_Subwad_To_Globals` (nomes no ELF) [lido].
- **Áudio da fase:** `InitLevelAmbientSounds` e os bancos `SOUND_BANK_ARENA`, `SOUND_BANK_ARENA_MUSIC` e `SOUND_BANK_ARENA_VO`.
- **Para fazer:** mapear o ID do mapa → entradas do WAD. O caminho é logar os pedidos de `Async_DataLoad` (ID do arquivo = índice no WAD + 30) enquanto cada fase carrega. Com isso dá para trocar texturas e regiões de uma fase, ou apontar um mapa para os dados de outro.
- **Fase nova de verdade:** precisa de um exportador para o formato de região/objeto do engine Paradox, que ainda não foi estudado. Começar trocando texturas (mais simples) e só depois geometria.

## 5. Personagens

- **Strings:** `scorpion`, `liu_drgn`, `liu1_fat`/`liu2_fat` (fatalities), `fnd1_jax`, `kitanaDone`/`kitanafree`, `DoBarakaMonkStr`, `Baraka Battle`, `Goro Battle`, `Reptile Battle`, `Scorpion Battle` [lido].
- **Som por personagem:** `SOUND_BANK_PLAYER_1/2`, `SOUND_BANK_ENEMY_1..4`, `SOUND_BANK_SCORPION`, `SOUND_BANK_CHAR`.
- **Estrutura do jogador:** `0x33C0` bytes por jogador (`0x5E3780 + 0x33C0 × n`, `+0x68` = número do jogador). Campos ainda pouco mapeados.
- **Endereços do modo RPG (16/11, `PLANO_RPG.md`):**
  - Bloco do save na RAM: ponteiro em `0x4D8B80` (`func_1DA4B8`). `+0x4BA4 + (j−1)×0x60` saldo de XP do jogador j; `+0x88` modo (0 sozinho, 1 co-op); `+0x8C` vida atual (float); `+0x90` blocos de vida × `+0x94` vida por bloco = vida máxima; `+0xD4` dificuldade (1 Normal, 2 Hard); `+0xE0` upgrades de vida (0–4); `+0xC8` sala; `+0x4BE0` quantos tipos de golpe final as moedas já liberaram (0 no começo do Goro's Lair, 1 depois da moeda da fatality, 2 com a da Multality) e `+0x4BE4` os bits deles (1 fatality, 128 Multality, 2048 Brutality: 129 no `johnny_multality_cheia.bin`, 2177 no `johnny_brutality.bin`); a barra cheia é 400 × esse nível (400, 800, 1200); o L1 exige `+0x4BE0` ≥ 1 (02/12).
  - XP: `func_174C30(j, saldo)` grava e `func_174BF0(j)` lê; o comando de script `addexperience` (`func_167630`) soma por elas.
  - Objetos dos jogadores: `[0x6826A8]` (1) e `[0x6826AC]` (2). Vida `obj+0x398`, máxima `obj+0x3A0` (inteiros). `func_284FE0(obj, dano)` desconta (dano ≤ 0 cura; 10000 mata); `func_286DB8(obj, vida)` grava limitando à máxima. `func_183978` copia a vida dos objetos para o save a cada quadro.
  - Tabela de vida por bloco: `0x4EBC58 + 0x14 × upgrade + 4 × (modo + 1)` (200/300/... sozinho, 400/... co-op).
  - Dificuldade: `func_1DAF90(d)`; jogo novo chama de `0x130908`, carregar de `0x1304E8`/`0x141A00`. Diálogo "Select Difficulty" aberto: `0x5CC634 = 1`, `0x5CC608 = 2`, `0x5BE708 = 1`; cursor `0x6FA678` (0 Hard, 1 Normal).
  - Tela Load Game: `0x5B9990 = 0x5D5448 = 9` (itens da lista). Linhas a 33% + 5,8% por slot da altura da imagem.
  - Liberações do Konten: bits em `0x5D8280` (`CharLocked(n)` testa o bit n; `unlockchar(n)` = `func_1C1A20`). Lutadores do Versus nos bits 80–91 (`0x5D8288`, máscara `0x0FFF0000`), mesmo número do personagem em `estrutura do jogador + 0x1E0E` (Liu Kang 0, Kung Lao 1, Johnny Cage 90). Dano de golpe: `func_1CBF48(atacante, vítima, base)` (armadura por tipo de golpe, força do atacante em `obj+0x3C0`) chama `func_284FE0(vítima, dano, objeto do atacante)`. Inimigos da história usam slots de personagem a partir do 3 (número 15 nos monges do Goro's Lair). Personagem de cada jogador na fase: `save+0xCC` (1) e `save+0xD0` (2), lidos por `func_1CEE00` → `func_2F6BA0`; números na tabela do `PLANO_PERSONAGENS.md` §2b.
  - HUD do jogo na tela: `0x4D8C20` = 1 (0 nas cenas, no Game Over e no carregamento; `0x4D8C1C`, `0x4D8C24`, `0x4D990C`, `0x511394` e `0x51ABCC` fazem o contrário). Achado comparando 21 cópias da RAM de uma partida.
  - Nomes por número: tabela de 0x80 bytes por personagem (só o texto do HUD) em `0xC6E500` na RAM durante a fase (vem com a fase; conferir o endereço em outra). Fatality: animações só dos monges e dos lutadores do Versus (`liu1_fat`, `kun1_fat`... nos `GAMEDATA.WA?`); nível de fatality do jogador j em `save+0x4BE0+(j−1)×0x60` (inteiro) e um float em `save+0x4BB8+(j−1)×0x60`, somados pelo comando de roteiro `setfatalitylevel` (`func_128308`). Lista completa e situação de cada número: `PLANO_PERSONAGENS.md` §2c.
  - XP do combate: `func_1744A0` soma direto em `save+0x4BA4` (e `+0x4BA0`, `+0x4BA8`), sem `func_174C30`. Partida carregada: `0x50BC14` (0 nos menus, 1 na partida). Seleção de personagem e de arena na tela (história, Ko-op e Versus): `0x5CC61C` = 0, do X no menu até o cancelar, e 2 no resto. Marcas de fim de jogo: `0x5D82B4` (zerou com Kung Lao: libera o Sub-Zero na seleção da história), `0x5D82B8` (com Liu Kang: Scorpion), `0x5D82BC` (com um dos dois).
  - Arquivo do save `mc0/BASLUS-21087/BASLUS-21087` (198.876 bytes): cabeçalho `0x1328` e 9 slots a cada `0x5430` bytes; os primeiros `0x5400` de cada um são o bloco do save da RAM.
- **Barra de vida do HUD (11/12, `func_183978`):** float `0x4BBB5C` = topo do rastro amarelo; `0x4C0F30` = vida do quadro anterior (no Ko-op, a soma dos dois jogadores); `0x4C0EC4` = quadros seguidos com a vida parada (o rastro só desce acima de 60, a 7,5% da diferença por quadro, `0x4C0EC0`). Inicialização em `func_185130`.
- **Listas de golpes por estado (24/11):** tabela `0x5CCF88 + bloco×0x6C` (bloco = `obj+0x1E0E`), um ponteiro por estado; `func_16A750` escolhe e grava em `obj+0x24C`. `+0x00` parado, `+0x38` correndo (só os do Versus têm). **Mapa das 27 vagas (03/12, lido em save state; o significado das marcadas com ? falta confirmar no jogo):** no Kung Lao, `+0x04` quadrado e `+0x08` X (um nó cada), `+0x0C` (vaga 3) **golpes no ar** (medido em 03/12 com o casador: pulo + quadrado do Liu Kang `0xF4`, bola `0x108`, triângulo `0x13A`; no Kung Lao 21 nós, os especiais do ar em R1 + botão e quadrado `0x1C1`, triângulo `0x19C`, bola `0x1A4`; fora do Versus, só o nó vazio), `+0x30` (vaga 12) quadrado `0x1DA`, triângulo `0x1E0`, bola `0x1D8`, R2 `0x1E2` (uso a conferir), `+0x2C` (vaga 11) 17 nós de animação 0 com botões e direções, `+0x34`/`+0x3C`/`+0x40`/`+0x44`/`+0x48`–`+0x60` as listas "segurando item" (cada uma com o nó de R2), `+0x64` (vaga 25) 41 nós com direção (`0x20F`, `0x21A`, `0x215`, `0x217`) e `+0x68` (vaga 26) `0x216`; vagas 9 e 10 vazias. Os de fora do Versus com golpes próprios (Shao Kahn, bloco 64) só têm `+0x00`–`+0x0C`; as listas de item, de correr e da cabeça são enxertos, e as vagas 4–8, 11, 12, 25 e 26 ficam 0 (`PLANO_AJUSTES.md` A2). Cada golpe: `+0x8` bits (andando/correndo pelo analógico), `+0x14` botão (`0x80` quadrado, `0x10` triângulo, `0x20` bola), `+0x20` próximo golpe do combo, `+0x24` irmão. O comparador `func_16CE20` testa com `func_16C788` e põe o golpe na fila `0x62EC78 + jogador×0x28` (`func_16C968`); `func_16B138` tira da fila e toca.
- **Nós de golpe em detalhe (26/11, `PLANO_PERSONAGENS.md`):** `0x38` bytes: `+0x00` animação (`0xFFFF` = só abre a sublista; nas sublistas há um byte alto: visto `0x01` nas do agarrão, `0x03` e `0x0A` na do L1 de finalizar; significado não confirmado), `+0x08` condições (`0x10000` = com R1, `0x800000`/`0x100000`/`0x200000`/`0x1000000` = em cima de cabeça/outros itens), `+0x14` botão (`0x80` quadrado, `0x10` triângulo, `0x20` bola, `0x2` R2, `0x4` L1, `0x8` R1; direções `0x1000`–`0x8000`), `+0x20` sublista, `+0x24` próximo, `+0x2C` chave da sublista (tipo de inimigo; `0x18AE` = alvo agarrado, `0x18AC` = chefe pronto para morrer). Entrada da tabela: `+0x44` (vaga 17) = lista "segurando cabeça", vagas 13, 15, 16, 18–24 = outros itens. Casador: `func_16C968(objeto, nó)` → 1 se o controle casa.
- **Barra de fatality por acerto (02/12):** o acerto (`func_2FEDB8`) chama `func_1757D0(atacante, tipo)`, que soma o contador de combo (`func_175878` → `*(func_1DB0A8())+0xC4`) e lê o byte `+0x66` do registro da animação que acertou: é quanto a barra sobe (Liu Kang: 5 a 40 por golpe; Kung Lao `0x1A7` 10, `0x193` 20, `0x19E` 40). Se for 0, não chama a `func_17BB50`, que só soma do 2º acerto do combo em diante (`func_174B90`: contador > 1). As animações de inimigo (golpes próprios do Kintaro, Goro, Jade, chefes...) têm 0. O ponteiro `*(obj+0x2C00)+0x60` é o mesmo para todos os lutadores.
- **Nível dos especiais (02/12):** nos nós de especial, `+0x08` traz o R1 (`0x10000`) e o número do especial (`0x10000000` R1 + quadrado, `0x20000000` R1 + triângulo, `0x40000000` R1 + bola, `0x80000000` R1 + R2); `+0x0C` `0x200` + um bit de `0x01` a `0x10` = a versão do nível 1 a 5 (cinco nós por especial). `func_1B89E0(jogador, +0x08)` devolve o nível comprado na loja: byte em `func_1DA528() + jogador×0x1C + especial + 0xE0` = `save + 0x1C4 + jogador×0x1C + especial` (jogo novo: 1, 1, 1, 2); com `0x5139C8` = 1, todos no nível 1.
- **Vida, dono da animação e objeto escondido (03/12):** a vida de qualquer personagem fica na estrutura apontada por `obj+0x210` (a do jogador 1 é a de `[0x6826A8]`): `+0x398` atual, `+0x3A0` máxima. No registro da animação, o byte `+0x11` é o dono (número do lutador: `0x4A` Jax, `0x0F` Oni, `0x01` Kung Lao). As de lutador do Versus trazem os dados de acerto no registro (`+0x2C`, e o ganho de barra em `+0x66`); as de inimigo não, e acertam pelos eventos da animação. **Emprestadas de um lutador carregado escondido (jogador 4):** a medida de 03/12 dizia que não acertam, mas foi feita sem o modo determinístico (o Oni chegava num lugar diferente a cada rodada); medido de novo em 23/12 com `MKSM_DETERMINISTICO=1`, o triângulo do Jax emprestado tira 100 de vida do Oni e o da Jade, que bate com a arma (um osso que o corpo de quem recebe não tem), não acerta (`PLANO_AJUSTES.md` A4). `obj+0x70` = 1: objeto escondido (o Kung Lao jogador 2 do single, o Raiden da história depois de sair).
- **Textos, modelos e aparecimento (03/12, Warrior Shrine):** tabela de textos `[0x5E3768]` (`0xC36B00`), um ponteiro por número de texto; os textos são ASCII, com `\n` para quebrar a linha (estátuas: Sonya `0x74`, Raiden `0x75`, Liu Kang `0x76`, Goro `0x77`, Kano `0x78`, Johnny Cage `0x79`, Ermac `0x7A`–`0x7C`). Lista de modelos da fase em `0x64E958`: `+0x10` quantos, `+0x24` → vagas de 20 bytes, `+4` o lutador (Warrior Shrine: Ermac, Stone Johnny Cage, Order of Light Monk). Fila do `modelstream` em `0x6F8398`: `+0` escrita, `+4` leitura, `+8` 4 posições `{vaga, lutador}`; o carregador `func_30B418` tira o modelo da vaga, some com os objetos daquele lutador e limpa o índice de jogador vaga + 2 (`func_1200A0`, `func_1CC8F0`: os índices 2–4 são também os dos jogadores escondidos). Unidades de modelo por lutador na tabela `0x4D698C + n×48` (`+0`: Goros 47 e 57 ocupam 2, os outros 1); a `func_309DE8` procura unidades seguidas livres (status `+0x10 & 6 == 4` em `[0x64E958 + 0x1C] + k×20`, `func_20E9B0`) em passos do tamanho do lutador e devolve "nenhuma" como um índice além da capacidade (`+8`); aí a carga espera para sempre (na Warrior Shrine a unidade 3 tem status 0). Definições de aparecimento em `0x6FB570 + n×0xAC0`: pontos em `+0x18 + k×0x78` (`+0` lutador, `+0x18`/`+0x1C`/`+0x20` X/Y/Z inteiros, Y é a altura) e `+0xAB8` quantos pontos (16 bits); `func_3272F8(0x6FB570, n, -1, 0)` solta a definição (um estado só, em `0x6FB570 + 0x21984`). Gatilhos do roteiro: `[0x525260]` + índice×`0x110`, objeto em `+0xC`, com centro em `+4`/`+8`/`+0xC` e raio em `+0x10`; o 3º valor do `activatetrigger` é o índice. Câmeras: lista em `[0x4B2180]` (`+284` número da primeira, `+28 + i×4` objetos); `+652` do objeto = ligada (o comando `cameraoffon` do roteiro, `func_161550`, grava ali; a câmera de luta das estátuas é a 0x40). Nomes dos lutadores em `0xC6E500 + n×0x80` (77 é o Order of Light Monk).
- **Salas para `func_1BB8A8` (03/12, `MKSM_SALA`):** `0x60` começo do Goro's Lair, `0x61` tutorial de defesa (um Oni; a fatality não abre), `0x62` três Onis (o quadrado sai aqui, no `0x61` não; com a Sonya parada no começo, analógico para a direita por ~1,4 s chega aos Onis, e para cima cai nos espinhos), `0x0F` luta do Baraka, `0xC3` Kitana, Mileena e Jade, `0xC0` uma cutscene ("The Portal").
- **Golpes finais por lutador do Versus (03/12):** nos 8 gerentes, Liu Kang, Kung Lao, Scorpion e Sub-Zero têm Multality (tipo 2) e Brutality (tipo 3); Baraka, Reptile, Kitana e Johnny Cage não. Nas Multalities e na Brutality, `+8` é a animação normal de quem bate (Kung Lao: `0x1F4`, `0x1F6`, `0x20D`) e `+0x18` é 0; nas fatalities, `+8` é 0 e `+0x18` o código da carga sob demanda.
- **Acerto (03/12):** a `func_2FEDB8(atacante, vítima, tipo)` é chamada pela `func_302220` (volta em `0x3024C0`) depois da colisão. (23/12: o que vem a seguir foi medido sem o modo determinístico; com ele, o golpe do Jax emprestado acerta, ver o item anterior.) Num golpe de inimigo emprestado de um lutador carregado escondido (jogador 4), a colisão nem acontece: o registro da animação é igual ao da carga normal (só o `+0x4A`, preenchido pela carga normal, difere, e copiá-lo não resolve), e um objeto falso com o bloco do dono e o `+0x258` dele também não. A carga normal de um jogador grava ainda uma estrutura por jogador em `0x684460 + índice×0x2120` (`func_2A4448`).
- **Gerentes de golpes finais trocados de lugar (03/12):** as entradas de um gerente funcionam em outro (o do Liu Kang com as do Kung Lao e o bloco do Johnny Cage: fatality e Multality saem); a carga sob demanda das fatalities vem do código em `+0x18` da entrada.
- **Jogadores escondidos (02/12):** `func_1CE6E8(jogador, lutador, a2, a3, t0, t1 = área)` carrega um lutador; com jogador 3, 4 ou 5 e uma área criada nos 32 MB extras (cópia da entrada da área `0x21` com outro lugar), ele fica carregado sem entrar na fase. A vaga `0x6FB148 + (jogador − 1)×8` guarda o registro da primeira animação e a raiz da lista em pé registrada (com endereços); para esses o jogo não grava a tabela `0x5CCF88`. O pedido do pacote usa a tabela `0x6FA698 + n×16` (as vagas `0x9`–`0x13` ficam livres depois das cargas; o Kung Lao escondido usa a `0xC`, os jogadores 4 e 5 a `0xD` e a `0xE`). `func_3205E0(índice)` registra as animações lendo o bloco no objeto `0x5E6B40 + índice×0x33C0`, que para os escondidos é um objeto de inimigo (o gancho põe o lutador e devolve); `func_120430(índice)` também indexa por jogador (`0x6B5120 + índice×0x54`). Um lutador carregado assim usa de ~0,8 MB (Jax) a ~3,3 MB (Kung Lao).
- **Lista de golpes no pacote (02/12):** carregado e ainda não registrado (o Kung Lao da reserva, área `0x60`), o pacote traz os nós com `+0x20` (sublista) e `+0x24` (próximo) como índices: 1 = o primeiro nó (a raiz da lista em pé), 0 = nenhum. Ao registrar a lista de um jogador, o jogo os troca por endereços (raiz + (índice − 1) × `0x38`) e grava a tabela `0x5CCF88 + bloco×0x6C`; para a reserva não faz isso (a entrada do bloco 1 fica 0). Conferido nó a nó contra a lista do Kung Lao jogador 2 (207 nós nas duas).
- **Inimigos também usam o casador (02/12):** o `func_16C968` é chamado com objetos de inimigo e nós da lista do bloco deles (Onis do `savestate_kintaro_perto_inimigo.bin`: `0x327` triângulo, `0x328` bola, `0x326` quadrado, `0x329` quadrado+triângulo, nós de sublista com botão 0). A IA aperta botões e o jogo casa na mesma lista do bloco; por isso um enxerto na lista de um jogador aparece para os inimigos do mesmo lutador.
- **Teste de um nó, em detalhe (01/12):** `func_16CE20` percorre a lista ativa (`obj+0x24C`) e, para cada nó: `func_16C788` confere os botões, com `+0x14` (u16) = os botões apertados **neste quadro**, exatos (menos a máscara `+0x1A`, ignorada), `+0x16` = os que têm de estar segurados e `+0x18` = os que não podem estar (`+0x0C` `0x800`/`0x1000` = toque curto/longo, só nos botões de face, conferido ao soltar). Depois `func_16B950` confere `+0x08` contra os botões segurados (`obj+0x278`): `0x100` direita, `0x200` esquerda, `0x400` cima, `0x800` baixo, `0x1000` quadrado, `0x2000` X, `0x4000` triângulo, `0x8000` bola, `0x10000` R1, `0x20000` R2, `0x40000` L1, `0x80000` L2; e `+0x0C`: `0x2000` = há quem finalizar (`func_125AF0`), `0x1`–`0x10` = nível (`func_1B89E0`), `0x20` = estado do alvo (`+0x2350`). O primeiro nó que passa vai para a fila (`func_16C968`, um anel de 10 por jogador em `0x62EC78`) e a sublista dele vira a lista ativa. Apertados = segurados agora e não no quadro anterior (`obj+0x260`): não há memória de toque. **Formato (01/12, noite):** `obj+0x260` (apertados) e `obj+0x278` (segurados) estão no formato do controle, o mesmo do `+0x14` (`0x1` L2, sempre tirado pelo casador; `0x2` R2, `0x4` L1, `0x8` R1, `0x10` triângulo, `0x20` bola, `0x40` X, `0x80` quadrado, `0x1000`–`0x8000` direcional); o `func_16B950` traduz os bits do `+0x08` (`0x10000` R1 → `0x8`, `0x20000` R2 → `0x2`, `0x1000` quadrado → `0x80`…). `+0x14` = 0 não quer dizer "nada apertado": o nó passa no teste de botões com qualquer coisa apertada. `func_16C968(objeto, nó)` só põe na fila (devolve 1; 0 se `obj+0x2769` trava a entrada); um gancho que devolve 0 não faz o casador procurar outro nó: ele zera os apertados, volta a lista ativa de antes (`0x16CF7C`) e sai. `func_125AF0` recebe o índice do objeto (`obj+0x68 − 1`; jogador 1 = 0), não o endereço. A lista de correr (`+0x38`) só fica ativa ~0,5 s depois de `obj+0x3360` chegar a 118 (correndo). **Consequências:** um golpe "R2 + botão" (`+0x08` `0x20000`, comum nos chefes) pede o R2 já segurado quando o botão desce, e um nó de R2 sozinho (o agarrão) sai no quadro em que o R2 desce, antes dele; numa sublista, um nó sem botão (os arremessos do agarrão) entra na fila no primeiro quadro e os nós com botão depois dele nunca saem.
- **Animações:** registro global `rd32(0x6B3008) + anim×4` (quantidade em `0x6B3000`), `+0x2A` = animação do agarrado (> 0 só em arremesso em par). Tabela por lutador `0x62EEA8 + n×0x370` (vaga 45, `+0xB4` = defesa: `0x22` é a de jogador, que o jogo conta como defesa). Arremesso em par: `func_16D710(0x5CF7A0, atacante, anim, &vetor)` confere o par e chama `func_16F760` → `func_16D370` → `func_306078`; o alvo vem de `atacante+0x1E10` (índice do objeto, `objeto+0x68 − 1`).
- **Arquivo de animações `.rtt` (23/12, lido no da Sonya):** `+0` = `0x10`, `+4` = tamanho total; em `+0x10`, uma tabela de deslocamentos u32 (contados de `+0x10`) que termina em 0, um por animação. Cada animação começa com u16: tipo (`0xB`), número de quadros, número de trilhas, e o resto do banco de quadros (formato ainda não decifrado, `PLANO_KLEBER.md` K7). A primeira animação de cada lutador vem fixa no ELF em `0x4E8388 + lutador×4` (Jax 74: `0x794`; Sonya 75: `0x79C`; 76: `0x79E`), e as do `.rtt` dele seguem dali. Tamanhos: Sonya (entrada 6674) 14.688 bytes com 2 animações (`0x79C` parada em pé, 90 quadros, 35 trilhas; `0x79D` ajoelhada com a mão no chão, 100 quadros, 38 trilhas: pose de cena, vista na tela); Jax 83 KB com 8; Burning Monk (6684) 10; Liu Kang 1,48 MB. A tabela de animações por ação da Sonya (`0x62EEA8 + 75×0x370`) só usa a `0x79C` e as comuns: **ela não tem golpes próprios escondidos**. 38 `.rtt` do WAD não são de lutador (nomes terminados em `im.rtt`).
- **Eventos das animações e estado do golpe (23/12, `ARQUITETURA.md` §5, "Eventos de golpe emprestado"):** registro `+0x2C` = primeiro evento e `+0x2E` = quantos, na tabela de eventos do lutador (`obj+0x258`, 0x12 bytes cada; ex. no quadrado do Kung Lao `0x1A7`: `9, 40, 0x193, 6, 0x501...` = do quadro 9 ao 40 pode encadear a `0x193`). `func_2E1150(obj)` processa os eventos do quadro da animação que toca (`obj+0x24`); `func_2E6198` devolve um evento; `func_321320(índice, dados)` grava a tabela no registro do lutador. Animações comuns a todos = faixa do "lutador" `0x5C` (dono `0x5C` no registro). No objeto do lutador: `obj+0x84` altura (menor = mais alto), `obj+0xD4` velocidade vertical (a gravidade soma 7 por quadro; o acerto no ar dá −83), `obj+0x24C` lista ativa, `obj+0x250`/`+0x254` lista e nó do golpe que saiu (`func_16CAF0`). Som: o `…_sf.dat` de cada pacote (o `liukang_sf.dat`, entrada 5922) é um pacote de som `ps2_DTPK`.
- **Carga de lutador:** `func_1CE6E8(jogador, lutador, …, t1 = área)` põe os arquivos na fila; `func_3195F8(…, vaga, …)` pede o pacote de golpes (jogador 1 na vaga 3, jogador 2 na 4; `0xC` livre); `func_3205E0(índice, …)` registra as animações lendo o lutador do objeto do jogador. Áreas de memória: tabela `0x64E998` (`ARQUITETURA.md` §5, "RAM de 64 MB").
- **Personagem jogável novo (15/12):** entra num número novo (92 em diante) sem trocar nenhum do jogo: o runtime empresta a linha de uma vaga e aponta as entradas do índice do WAD para os arquivos do lutador novo enquanto ele está na sala (`PLANO_LUTADORES_NOVOS.md`; receita no `GUIA_PERSONAGEM_NOVO.md`). Golpes, animações e fatality são os do corpo escolhido.
- **Escolha de lutador:** 73 do jogo e os lutadores novos registrados, com L2/R2 na tela de dificuldade do jogo novo (`kFighters` em `ps2_runtime.cpp`; o número vai para `save+0xCC`/`0xD0`).

## 6. Música e som

- **Música:** CRI **AIX** (ADX intercalado com várias faixas; `AIXP_GetNumSong`, `Ps2/Cri/Music.cpp`, `InitMusicPlayback`/`DeInitMusicPlayback`). Opções do jogo: `musicenable`, `musicintensity`, `musicoverride` [lido]. A música muda de "intensidade" em combate, o que explica as várias faixas no mesmo AIX.
- **Efeitos e vozes:** driver `SNDFI.IRX` (RPC `0x53465356`/`0x534E4446`), com bancos `SOUND_BANK_*` (17 tipos) dentro do WAD.
- **Trocar música, opção A (dados):** gerar um ADX/AIX com as mesmas faixas e taxa e substituir a entrada no WAD. Isso exige o empacotador do WAD (seção 8) e talvez o `WADCRC.BIN`.
- **Trocar música, opção B (código, mais fácil):** no runtime, o áudio CRI passa pelo nosso IOP HLE (`ps2xIOP`, perfil `mk_cri`). Dá para interceptar o pedido de música e tocar um `.ogg`/`.flac` do PC no lugar, sem mexer em nenhum arquivo do jogo.
- **Estado atual:** o áudio do runtime ainda não foi validado (ver `PLANO.md`). Faça mods de música só depois que o áudio original tocar certo.

## 7. Menus e interface

- **Engine dos menus:** Flash próprio da Paradox (`Paradox/Flash/AnimMenuGUI.cpp`, `AnimMenuMan.cpp`). Os menus são animações com texto, carregadas do WAD.
- **Telas conhecidas:** `FE Menu`, `Frontend Menu`, `Load Menu`, `Save Menu`, `Start Button Menu`, `Select Button Menu`, `Moves List Menu`, `VS Match Over Menu`, `Pause` (`GameDisplay/PauseMenu.cpp`), `Konten` (`fe_MainOptionKotentMenu.cpp`).
- **Textos:** procurados por ID e CRC (`FreeTextCRCBuffer`; god mode usa os IDs `0x666`/`0x667`). Uma tradução PT-BR pode trocar a tabela de textos do WAD ou interceptar a função que devolve o texto por ID. Esta segunda forma é mais segura e não mexe nos dados.
- **Melhorias fora do jogo (no runtime):** a janela já redimensiona; ainda dá para fazer filtro de escala, widescreen e um menu de opções do runtime (o `ps2_debug_panel.cpp` já tem uma UI ImGui que serve de base).
- **Widescreen:** precisa mudar a projeção da câmera no código do jogo e o corte no GS. Ainda não foi mapeado.

## 8. O arquivo `GAMEDATA.WAD`

Formato "PWF " [lido; parte vem da decodificação do OGmidway, conferida aqui]:

```
0x00  "PWF "                 assinatura
0x04  0x804F8000             (flags/versão, não decodificado)
0x08  2                      (versão?)
0x0C  7139                   número de entradas
0x10  0x19000000             tamanho de cada pedaço (419.430.400 bytes: WAD, WAE, ..., WAJ)
0x14  0x800                  tamanho do setor
0x20  entrada[7139]          8 bytes cada; ID do arquivo = índice + 30
```

- **Entrada comprimida (bit 63 = 1), 2959 entradas** [medido em 14/12 com `scripts/wad.py`, todas leram]:
  - bits 0–21: setor do início (× 0x800 = offset no arquivo lógico);
  - bits 22–40 (19 bits): tamanho do EWDF inteiro + 8. **O jogo trava no boot se não bater** (a carga fica esperando): ao trocar uma entrada, grave o tamanho novo;
  - bits 41–62: tamanho do buffer de saída (um pouco acima do descomprimido; o dado novo não pode passar dele).
  - **EWDF:** `"EWDF"`, tamanho descomprimido (u32), tamanho do cabeçalho (u32), um valor de 32 bits (não é CRC32 dos dados nem é conferido: trocar o conteúdo com ele igual funciona) e o fim do nome do arquivo (`nt.P2N`, `bin`), depois **DEFLATE puro** (`zlib` com `wbits=-15`; o `0x466690` monta as tabelas de Huffman fixas). O jogo aceita o DEFLATE do `zlib` nível 9.
  - Ex.: ID 35 = `0x803AA0026D400028` → offset `0x14000`, EWDF de 2477 bytes (+8 = 2485), saída `0x1D50` (descomprimido `0x1D49`).
  - Tipos (fim do nome): 964 `.WAD` (WAD dentro do WAD), 694 `.P2N`, 613 `.bin`, 324 `.DAT`/`.dat`, 120 `.rtt`, 109 `.mtr`, 61 `.DT2`.
- **Entrada simples (bit 63 = 0), 4180 entradas** [lido, plausível]: 32 bits baixos = offset em bytes; 32 bits altos = tamanho em bytes. Ex.: `0x1000000A7800` → `0xA7800`, 4096 bytes.
- O offset lógico ÷ `0x19000000` dá o pedaço (0 = `.WAD`, 1 = `.WAE`, …) e o resto dá a posição dentro dele (os pedaços têm tamanhos diferentes; o `.WAI` tem 55 MB).
- **Ferramenta:** `scripts/wad.py list|extract|replace` (`PLANO_KLEBER.md` K0). O `replace` monta uma pasta `extraido_mod/` com links para o jogo e cópias só do `.WAD` (índice) e do pedaço da entrada; o dado novo vai **no lugar** da entrada (tem de caber até a próxima). **Acrescentar no fim de um pedaço não funciona:** o runtime acha o arquivo de cada setor pelo layout da ISO, e o fim do `.WAJ` é o começo do `MIDWAY.SFD`.
- **`WADCRC.BIN`** (7139 × 4 bytes, um valor por entrada; não é CRC32 dos dados): não é conferido no boot (zerar o da entrada 31 não mudou nada).
- **`.P2N` (textura):** cabeçalho de `0x80` bytes: `"P2N"`, largura em `+0x10`, altura em `+0x14`, bits por pixel em `+0x18` (8), tamanho dos pixels em `+0x24`, tamanho da paleta em `+0x28` (`0x400`, 256 cores RGBA, alfa 0–`0x80`), tamanho total em `+0x40`; a paleta vem em `0x80` e os pixels depois. A 31 é a fonte do menu (256×256); pintar a paleta de vermelho deixou o "PRESS START" vermelho (14/12). Conversor: `scripts/p2n.py` (P2N ↔ PNG). **Nas texturas de lutador o alfa é o brilho:** a passada de reflexo soma a própria textura como mapa esférico pesada pelo alfa gravado na tela (`ARQUITETURA.md` §5); alfa < 4 some no teste de alfa.
- **Tabelas de pacote (15/12):** `0x4D6988 + lutador × 0x30` (+ variante × `0x24`): `+0xC` modelo, `+0x10` texturas (`…ES.WAD`), `+0x1C` `…LES.WAD`, `+0x14..` variantes (roupas). `0x4D5E2C + lutador × 0x20`: `.rtt` (animações), `.DAT`, `.DT2`, `.bin`, `_sf.dat`, extra, sinal, −1. Lidas por `func_1CE6E8`; os arquivos saem por `func_379078(ID, …)`. 91 lutadores (0–90).
- **Pacote de um lutador (14/12, `PLANO_KLEBER.md` K1):** um bloco de entradas seguidas: `…LES.WAD` (WAD interno), `…ES.WAD` (WAD interno com as texturas P2N), `…PS2.bin` (o modelo, começa com `"2EMP"`), duas tabelas pequenas sem compressão e `…nim.rtt` (as animações). Homem de Terno 5977–5984, Kabal 6647–6654, Goro 2º 6487–6496 (com `…ERG.DT2/DAT` e `oro_sf.dat`). Os WADs internos têm o mesmo cabeçalho "PWF ", com setor de `0x80` e entradas simples.

## 9. Vídeos

- **Arquivos:** `FRONT/MOVIES/*.SFD` (CRI Sofdec): `MIDWAY`, `ESRB`, `OPENING`, `BLITZ`, `GAUNTLET`, `END006`, `END011`, `FINAL`.
- **Trocar um vídeo:** gerar um SFD (MPEG-1/2 + ADX) e sobrescrever o arquivo; o FFmpeg lê SFD, mas para *gerar* precisa das ferramentas CRI ou de um muxer próprio.
- **Alternativa mais simples:** interceptar no runtime e tocar um `.mp4` do PC.
- **Estado:** o filme ainda não toca no nosso runtime (`PLANO.md`, seção 5A.5).

---

## 10. Ordem sugerida para começar a modificar

1. **Trapaças e debug** (só código, risco baixo): god mode (`0x4C7778`), câmera livre, ativar o `Level Select` e o `Warp Player` originais.
2. **Ajustes visuais:** bloom (`0x4F6E70+0x28`), filtro de escala, depois widescreen.
3. **Ferramenta do WAD** (`list`/`extract`/`replace`), testando primeiro com uma textura de menu.
4. **Tradução PT-BR** interceptando a busca de texto por ID.
5. **Música trocada pelo runtime** (opção B da seção 6), quando o áudio original estiver validado.
6. **Trocar um personagem** (texturas → modelo → som → golpes), mapeando a estrutura de `0x33C0` bytes.
7. **Fases:** primeiro trocar texturas e dados de uma fase existente; criar fase nova só com o formato de região entendido.

## 11. Referências

- `PLANO.md`: histórico técnico completo; a seção 5A cobre a fase 3D, o GS e o bloom.
- `ESTADO.md`: estado atual e o protocolo CRI ADXF.
- OGmidway/mksm-recomp: `games/mk-shaolin-monks/ghidra/verified-symbols.tsv` (símbolos conferidos por hash), `docs/PROTOTYPE.md` (protótipo, WAD e debug) e `docs/SFSV-RPC.md` (som).
- PCSX2 GameDB, `SLUS-21087`: `autoFlush: 2` (bloom) e `halfPixelOffset: 5`. Indica o que o hardware real faz de diferente.

- **Objetos e tabelas por lutador dos jogadores (16/12):** objeto do jogador `0x5E6B40 + índice×0x33C0` (índice = jogador − 1): `+0x20` animação atual, `+0x24` a seguinte, `+0x68` jogador (1 a 5), `+0x84` altura (negativa para cima), `+0x1E0E` lutador, `+0x24C` lista ativa, `+0x27D4` conjunto de animações (lutador + 1; 0 = o próprio). Os índices 2 a 4 são objetos de inimigo. Tabelas gravadas na posição do lutador **lido no objeto**: listas `0x5CCF88 + lutador×0x6C` (27 vagas por estado), `0x4E84F8`/`0x4E8948` (conjunto de animações, `func_169A10`), estrutura de monge (`func_120430`: 0 → `0x4ACDA0`, 1 → `0x4ACDC8`, 34 → `0x4ACDF0`, 69 → `0x4ACE18`). Por jogador: `0x4E8388 + índice×4` = primeira animação (a guarda; `func_169A10` e `func_1F29D0`), `0x6FB148 + índice×8` = registro da primeira animação e raiz da lista registrada. Registro de animações `0x6B3000` (quantidade) / `0x6B3008` (tabela); no registro, `+0x11` = dono (lutador). `func_1ABCB0` é o interpretador de eventos (animações e roteiros); o comando que troca o conjunto chama a `func_169A10`. Ver `ARQUITETURA.md` §5, "Jogadores escondidos".
- **Argumentos da carga de lutador (16/12):** `func_1CE6E8(a0 = jogador, a1 = lutador, a2, a3 = vaga de personagem, t0 = área de vídeo, t1 = área de memória)`. A montagem da sala (`func_1CEE00`) passa a3 = 1/2, t0 = `[0x4E5094]`/`[0x4E5098]` (`0x14`/`0x15`, "PLAYER ONE/TWO VRAM") e t1 = `func_1E6B38(índice)`. a3 de 3 a 8 e de 10 em diante têm outros caminhos (`0x584918`, tabela `0x6F8398`). Duas cargas com a mesma vaga: a última fica com o esqueleto animado dela.
