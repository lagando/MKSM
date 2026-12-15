# Plano: lutadores novos além dos números do jogo

Pedido do usuário (14/12): "no futuro vou adicionar mais de 200 lutadores, ficar colocando por cima não resolve". Lutador novo ganha **um número novo** (92, 93, …), sem trocar nenhum que o jogo usa; a história fica idêntica. O primeiro é o Kleber (`PLANO_KLEBER.md`); a receita de converter cada personagem fica no `GUIA_PERSONAGEM_NOVO.md`.

Formato dos outros planos: tarefas na ordem, cada uma com o que fazer, como verificar e quando está pronta. Nada do jogo vai para o git; os pacotes dos lutadores novos são montados na máquina de cada um a partir do ISO (como o resto) ou vêm dos arquivos dos autores (modelos, texturas).

## 1. O que o jogo tem por número de lutador (o que precisa crescer)

| Tabela | Onde | Tamanho por lutador | Situação |
|---|---|---|---|
| Arquivos do pacote (IDs do WAD) | executável, `0x4D6908` | 32 bytes | acaba perto do 86 (logo depois vem outra tabela): **não dá para acrescentar**, tem de mudar de lugar |
| Animações por ação | RAM, `0x62EEA8` | `0x370` | montada na carga da fase; tamanho do bloco a medir |
| Listas de golpes | RAM, `0x5CCF88` | `0x6C` | o runtime já supõe até 256 (`donorList`); tamanho real a medir |
| Faixa de animações (registro) | RAM, `0x6B3008` + anim×4 | — | números de animação globais (0xBC2 hoje): os novos lutadores precisam de números novos também |
| Nome no HUD | textos do jogo, `0x67C + n` | 1 texto | o texto `0x67C + 92` em diante já é outro texto: os nomes novos precisam de IDs livres |
| Espera (parada) | RAM, `0x4E8388 + jogador×4` | por jogador | não depende do número |
| Objeto de luta | `+0x1E0E` (16 bits) | — | cabe; mas pode haver campos de 8 bits pelo caminho (limite 255) |

## 2. Peças do runtime

- **Camada de mod do WAD:** entradas novas (IDs acima de 7.168 = 30 + 7.138) servidas de arquivos do PC; o índice do WAD é estendido na RAM depois que o jogo o lê. Também tira o limite de "caber no lugar" das trocas.
- **Tabelas realocadas:** cópias maiores em RAM livre, e o código que lê cada tabela passa a ler a cópia (troca do endereço base nas funções que a indexam, por `replace()` ou por remendo nos `lui`/`addiu` do código gerado).
- **Registro de lutadores novos:** um arquivo de texto por lutador (nome, número, IDs do pacote, de quem usa esqueleto e golpes, região da árvore), lido pelo runtime; o painel de escolha (`kFighters`) passa a incluir os lutadores registrados.

## 3. Tarefas

- [ ] **L0 Limites:** achar onde o jogo guarda o número do lutador em 8 bits (limite 255) e o tamanho real de cada tabela do §1. Método: seguir quem lê `+0x1E0E` e quem indexa cada tabela no código gerado (`lb`/`lbu`/`sb` com o número); medir as tabelas na RAM (onde começa o que vem depois).
  - *Pronta quando:* a lista de tabelas e campos a mudar está aqui, com o limite de cada um.
- [ ] **L1 Camada de mod do WAD** (`Kernel/Stubs/CD.cpp` e a leitura do índice): entradas por ID em `mods/wad/<ID>.bin`; entradas novas além do índice original.
  - *Verificar:* a fonte do menu trocada pela pasta de mod (como na K0, mas sem `extraido_mod/`), e uma entrada nova lida pelo jogo.
  - *Pronta quando:* trocar e acrescentar entradas não precisa mais mexer em arquivo do jogo.
- [ ] **L2 Tabela de pacotes realocada:** a de `0x4D6908` copiada para RAM livre com espaço para ~512 lutadores, e o carregador (`func_1CE6E8`, `func_3195F8`) lendo a cópia.
  - *Verificar:* os 92 lutadores de hoje carregam igual (sala do tutorial e uma fase com cada grupo do README); um número novo carrega o pacote de outro como teste.
- [ ] **L3 Animações e golpes:** tabelas de `0x62EEA8` e `0x5CCF88` realocadas; números de animação novos para o lutador novo (faixa própria no registro de `0x6B3008`).
  - *Verificar:* lutador novo com o pacote do Homem de Terno, parado, andando e apanhando.
- [ ] **L4 Lutador com esqueleto e golpes de outro:** o caminho 2 do Kleber (esqueleto e animações do Liu Kang, carregados à parte; o Liu Kang não muda).
  - *Verificar:* o lutador novo usa os golpes do Liu Kang, que continua igual sozinho, no Ko-op e na mesma partida.
- [ ] **L5 Nome, painel e árvore:** nomes em IDs de texto livres (ou pelo runtime), painel de escolha com os registrados, região da árvore do RPG.
- [ ] **L6 Registro por arquivo:** `lutadores/<nome>.txt` lido na abertura; acrescentar um lutador não exige recompilar.
- [ ] **L7 Kleber como 92:** o modelo convertido (`PLANO_KLEBER.md`) no número novo.
  - *Pronta quando:* o Kleber joga a história com os golpes do Liu Kang e nada do jogo original mudou (teste dos lutadores de sempre).
- [ ] **L9 Sem limite de triângulos (usuário, 14/12):** os ~5.000 triângulos são do PS2 de verdade, não do runtime. (a) O conversor divide a malha em quantos blocos precisar (o jogo já usa vários por osso: o Homem de Terno tem 61 blocos para 30 ossos; cada bloco cabe numa remessa para a VU1, a medir: o maior visto tem 204 vértices); (b) área do pacote maior para os lutadores novos (RAM extra do runtime); (c) medir quadros/s com 20 mil, 50 mil e 100 mil triângulos num lutador e com dois na tela (`PS2X_PERF=1`, luta do Sub-Zero): o Linux não pode perder desempenho, então o padrão fica no que não pesa e o resto vira opção. O script do Blender já aceita `--triangulos=N` (0 = sem redução).
  - *Pronta quando:* um lutador novo com o modelo inteiro (o Kleber tem 108 mil) roda e o desempenho medido está anotado aqui.
- [ ] **L8 Muitos lutadores:** 200+ registrados (gerados de teste), memória e tempo de carga medidos; o painel de escolha com rolagem/busca.

## 4. Riscos

- **Um ponto que lê uma tabela sem redirecionar:** trava ou troca dados de lutador. Mitigação: a L0 lista as leituras pelo código gerado, e cada tarefa tem teste com os lutadores de sempre.
- **Campos de 8 bits:** se o número passa por um byte em algum lugar (ex.: rede de golpes, save), o limite é 255 até remendar esse ponto.
- **Save do cartão:** o número do lutador escolhido vai no save; um save com lutador novo não abre num jogo sem o mod (aviso na tela).
- **Memória:** cada pacote ocupa a área do jogador; lutador novo não pode passar do tamanho dela (`ARQUITETURA.md`, tabela de áreas em `0x64E998`).
