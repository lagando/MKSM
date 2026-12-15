#!/usr/bin/env python3
"""Textura .P2N do jogo <-> PNG (PLANO_KLEBER.md K2, MODDING.md §8).

uso: p2n.py png <entrada.p2n> <saida.png>
     p2n.py p2n <entrada.png> <modelo.p2n> <saida.p2n>   mesmo tamanho e formato do modelo (8 bits, 256 cores)
     p2n.py pacote <texturas_orig.wad> <atlas.png> <saida.wad> [--brilho=png]
         monta o WAD interno de texturas do lutador: textura 0 = atlas, textura 1 = máscara de brilho no mesmo
         mapeamento (cinza: quanto reflexo; sem --brilho, tirada da luminância do atlas). Sem trocar a máscara, o
         reflexo do jogo usa a do lutador antigo e aparece em manchas no personagem novo.

Formato: cabeçalho de 0x80 bytes ("P2N", largura em +0x10, altura em +0x14, bits por pixel em +0x18, tamanho dos pixels em
+0x24, da paleta em +0x28, total em +0x40), depois a paleta (256 cores RGBA, alfa 0–0x80 como no GS) e os pixels (um
índice por byte, linha a linha). A paleta está na ordem do GS (CSM1): em cada grupo de 32 cores, as 8–15 e as 16–23 vêm
trocadas.
"""
import struct
import sys

from PIL import Image


def csm1(i):
    """Índice na paleta gravada -> índice de cor (a troca é a mesma nos dois sentidos)."""
    b = i & 0x18
    return i ^ 0x18 if b in (0x08, 0x10) else i


def ler(caminho):
    d = open(caminho, "rb").read()
    assert d[:3] == b"P2N", "não é P2N"
    w, h, bpp = struct.unpack_from("<3I", d, 0x10)
    npx, npal = struct.unpack_from("<2I", d, 0x24)
    assert bpp == 8 and npal == 0x400, f"formato não tratado: {bpp} bits, paleta {npal}"
    return d, w, h, d[0x80:0x80 + npal], d[0x80 + npal:0x80 + npal + npx]


def para_png(entrada, saida):
    _, w, h, pal, px = ler(entrada)
    cores = [None] * 256
    for k in range(256):
        r, g, b, a = pal[4 * k:4 * k + 4]
        cores[csm1(k)] = (r, g, b, min(255, a * 2))
    img = Image.new("RGBA", (w, h))
    img.putdata([cores[p] for p in px[:w * h]])
    img.save(saida)
    print(f"{entrada}: {w}x{h} -> {saida}")


def de_png(entrada, modelo, saida):
    d, w, h, _, _ = ler(modelo)
    img = Image.open(entrada).convert("RGBA")
    if img.size != (w, h):
        img = img.resize((w, h), Image.LANCZOS)
    q = img.quantize(colors=256, method=Image.Quantize.FASTOCTREE)
    pal = q.getpalette("RGBA") or []
    pal += [0] * (1024 - len(pal))
    grav = bytearray(1024)
    for k in range(256):
        r, g, b, a = pal[4 * k:4 * k + 4]
        j = csm1(k)
        grav[4 * j:4 * j + 4] = bytes((r, g, b, (a + 1) // 2))
    px = bytes(q.get_flattened_data() if hasattr(q, "get_flattened_data") else q.getdata())
    out = bytearray(d)
    out[0x80:0x480] = grav
    out[0x480:0x480 + w * h] = px
    open(saida, "wb").write(out)
    print(f"{entrada} -> {saida} ({w}x{h}, 256 cores)")


def pacote(orig, atlas, saida, brilho=None):
    d = bytearray(open(orig, "rb").read())
    assert d[:4] == b"PWF ", "não é WAD interno"
    texs = [struct.unpack_from("<2I", d, 0x20 + 8 * i) for i in range(2)]
    assert all(d[o:o + 3] == b"P2N" for o, _ in texs), "esperava duas texturas P2N"
    import os
    import tempfile
    with tempfile.TemporaryDirectory() as tmp:
        for i, (o, n) in enumerate(texs):
            open(f"{tmp}/{i}.p2n", "wb").write(d[o:o + n])
        if brilho is None:
            # metal claro reflete mais, arranhão escuro menos (60–210)
            lum = Image.open(atlas).convert("L")
            lum.point(lambda v: 60 + v * 150 // 255).save(f"{tmp}/brilho.png")
            brilho = f"{tmp}/brilho.png"
        for i, png in enumerate((atlas, brilho)):
            de_png(png, f"{tmp}/{i}.p2n", f"{tmp}/{i}.novo")
            novo = open(f"{tmp}/{i}.novo", "rb").read()
            o, n = texs[i]
            assert len(novo) == n
            d[o:o + n] = novo
    open(saida, "wb").write(d)
    print(f"{saida}: textura 0 = {os.path.basename(atlas)}, textura 1 = brilho")


def autoteste():
    assert [csm1(i) for i in (0, 7, 8, 15, 16, 23, 24, 40)] == [0, 7, 16, 23, 8, 15, 24, 48]
    assert all(csm1(csm1(i)) == i for i in range(256))
    return True


if __name__ == "__main__":
    assert autoteste()
    a = sys.argv[1:]
    if len(a) == 3 and a[0] == "png":
        para_png(a[1], a[2])
    elif len(a) == 4 and a[0] == "p2n":
        de_png(a[1], a[2], a[3])
    elif len(a) in (4, 5) and a[0] == "pacote":
        pacote(a[1], a[2], a[3], a[4].split("=", 1)[1] if len(a) == 5 else None)
    else:
        print(__doc__)
        sys.exit(2)
