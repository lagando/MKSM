# Arquivos do Kleber

Ponha aqui o modelo e as texturas do Kleber (`PLANO_KLEBER.md`). Eles são do usuário e podem ir para o git; nada tirado do jogo entra nesta pasta.

## O que mandar

- **Modelo:** **GLB** ou **FBX binário** (lido direto); GLB (no Blender: Arquivo → Exportar → glTF 2.0, formato "glTF Binary"; marque a textura embutida). OBJ (com o `.mtl` e as texturas) também serve. FBX: exporte em GLB pelo Blender antes.
- **Pose:** em pé, em T ou A, olhando para a frente, em escala de metro (1,75 de altura = 1,75 unidades).
- **Sem esqueleto e sem pesos tudo bem:** o plano encaixa o esqueleto do Homem de Terno (K3b).
- **Texturas:** PNG de qualquer tamanho; o conversor reduz para 512×256 e 256 cores (o tamanho do atlas do Homem de Terno).
- **Triângulos:** o ideal é até ~5.000; mais que isso o conversor reduz (ou use o Decimate do Blender).

## Avaliar

```bash
python3 scripts/kleber_avaliar.py kleber/kleber.glb
```

Mostra malhas, triângulos, tamanho, esqueleto, animações e texturas, diz o que falta e grava em `kleber/kleber_avaliacao/` as texturas e uma prévia de frente e de lado (`previa.png`).

**Versão de 2.800 triângulos** (15/12): `kleber_ps2_2800.glb` e `kleber_ps2_2800_atlas.png` (o atlas é outro: os UVs mudam ao reduzir). É a que cabe no corpo do Liu Kang (Kleber como lutador 92 com os golpes dele, `GUIA_PERSONAGEM_NOVO.md` §8 e §10). Gerada com:

```bash
blender -b --python scripts/kleber_blender.py -- kleber/balacomak.fbx kleber/kleber_ps2_2800.glb --triangulos=2800
```
