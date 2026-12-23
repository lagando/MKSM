#!/usr/bin/env bash
# Copia a pasta personagens/ (prontos, novos, LEIA.txt, adicionar.py e os atalhos) para uma pasta de jogo, com os
# scripts do conversor em personagens/conversor/. Não apaga o que a pessoa já pôs em novos/ ou preparou em prontos/.
# uso: scripts/copiar_personagens.sh <pasta do jogo>   (portatil/MKSM-linux, portatil/MKSM-windows, pacote do release)
set -euo pipefail
AQUI=$(cd "$(dirname "$0")/.." && pwd)
DEST=$1/personagens
mkdir -p "$DEST/conversor" "$DEST/novos"
rsync -a --exclude=conversor --exclude=__pycache__ "$AQUI/personagens/" "$DEST/"
for f in lutador_novo.py kleber_ps2.py modelo_ps2.py wad.py p2n.py kleber_avaliar.py preparar_blender.py pesos_blender.py; do
  cp "$AQUI/scripts/$f" "$DEST/conversor/"
done
