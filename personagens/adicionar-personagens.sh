#!/bin/sh
# Instala os lutadores novos (veja LEIA.txt)
cd "$(dirname "$0")" || exit 1
command -v python3 >/dev/null || { echo "Falta o Python 3 (pacote python3 da sua distribuição)."; exit 1; }
python3 -c "import numpy, PIL" 2>/dev/null || python3 -m pip install --user numpy pillow || {
  echo "Instale numpy e pillow (ex.: sudo pacman -S python-numpy python-pillow, ou sudo apt install python3-numpy python3-pil)"; exit 1; }
exec python3 adicionar.py "$@"
