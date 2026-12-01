# ShaolinMonks RPG 1.4

## História

- **Testada até a Scorpion's Lair:** as 20 primeiras fases do início ao fim; The Foundry em 20%.
- **HUD e personagens que sumiam em salas pesadas:** a lista de desenho da VU1 era cortada no meio. Corrigido: voltam o HUD, o brilho e os personagens (também o personagem que ficava invisível no Evil Monastery e o HUD que aparecia só com o texto na Wu Shi).

## Lutadores

- **Chefes e outros lutadores jogam como os do Versus** (Mileena, Jade, Ermac chefe, os dois Goros, os dois Kintaros e o Shao Kahn):
  - **R2** pega cabeça, espada e outros itens do chão e faz o agarrão;
  - ao jogar a cabeça, o lutador vira para o inimigo mais perto;
  - **L1** finaliza o chefe tonto;
  - os golpes que ficavam no R2 e no L1 foram para R1+botão (L1 e L2 livres; no Kintaro de quatro braços, o golpe antigo do R2 está no R1+R2);
  - a defesa do Kintaro conta como defesa (o tutorial do L2 passa).
- O agarrão e a finalização no L1 vêm do Kung Lao, carregado escondido na memória quando ele não está na partida.
- **Chefes jogáveis** causam 1,5× de dano na história e não travam mais a fatality.
- **Golpes correndo** nos lutadores fora do Versus: correndo, os botões soltam o golpe normal.
- **Lutadores que zeram a história:** os 4 monges 100%; Johnny Cage, Kitana, Reptile e Baraka 90%; os outros funcionam no Ko-op quando o outro jogador é um desses 8 (ele passa os bloqueios).

## Por dentro

- O runtime usa 64 MB de RAM (o dobro do PS2) para guardar o lutador extra; os save states de depuração antigos continuam carregando.
- `MKSM_LUTADOR=81` (ou `81,1`) no `mksm.ini` força o lutador do jogador 1 (e 2) em cada sala, para testes.

## Problemas conhecidos

- O agarrão emprestado não engata quando o Kung Lao não é um dos jogadores e o outro jogador não é do Versus (por exemplo, Ko-op de dois Kintaros).
- A cabeça jogada pelos lutadores fora do Versus cai perto (nos monges ela atravessa a sala).
- Shao Kahn ainda trava no portão do arremesso.
- Alguns vídeos e cutscenes tocam com o som errado ou sem som.
- A luta contra o Sub-Zero cai para ~35–45 quadros/s.

## O resto

Tudo da [1.3.2](https://github.com/lagando/MKSM/releases/tag/v1.3.2).
