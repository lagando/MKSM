#!/usr/bin/env python3
"""Textura .P2N do jogo <-> PNG (PLANO_KLEBER.md K2, MODDING.md §8).

uso: p2n.py png <entrada.p2n> <saida.png>
     p2n.py p2n <entrada.png> <modelo.p2n> <saida.p2n>   mesmo tamanho e formato do modelo (8 bits, 256 cores)
     p2n.py pacote <texturas_orig.wad> <atlas.png> <saida.wad> [--brilho=0-255|png]
         monta o WAD interno de texturas do lutador: textura 0 = atlas com o brilho (quanto reflexo) no alfa.
         Sem isso o reflexo do jogo soma o próprio atlas por cima, em manchas (ver pacote()).
     p2n.py troca <texturas.wad> <i> <nova.p2n> <saida.wad> [--encolher-outras]
         põe um P2N de qualquer tamanho na posição i do WAD interno, refazendo os deslocamentos (ex.: o atlas de
         512×256 do Kleber no lugar da textura 0, de 128×128, do pacote do Liu Kang). --encolher-outras: as outras
         viram 8×8 cinza; o lutador do jogo tem um teto de texturas (o Kleber na vaga do Liu Kang com 265 KB travava a
         carga; com as outras encolhidas, 144 KB contra 150 KB do original, carrega)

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


def redimensiona_modelo(d, w, h):
    """Cabeçalho P2N de 8 bits com outro tamanho (largura +0x10, altura +0x14, pixels +0x24, total +0x40; o jogo tira
    o resto da largura e da altura), a partir de um P2N de 8 bits: para um atlas de 512×512, que o jogo não usa em
    nenhum lutador (15/12)."""
    out = bytearray(d[:0x480])
    struct.pack_into("<2I", out, 0x10, w, h)
    struct.pack_into("<I", out, 0x24, w * h)
    struct.pack_into("<I", out, 0x40, 0x480 + w * h)
    return bytes(out) + bytes(w * h)


def de_png(entrada, modelo, saida):
    d, w, h, _, _ = ler(modelo)
    tam = Image.open(entrada).size
    if tam != (w, h) and tam[0] in (256, 512) and tam[1] in (256, 512):  # atlas de outro tamanho: modelo refeito
        d = redimensiona_modelo(d, *tam)
        w, h = tam
    img = Image.open(entrada).convert("RGBA")
    if img.size != (w, h):
        img = img.resize((w, h), Image.LANCZOS)
    # 256 cores: libimagequant quando o Pillow tem (o rosto da Lulu ficava com faixas e contorno quebrado no FASTOCTREE,
    # 15/12); sem ela (wheels do Pillow sem a biblioteca), o método de antes
    try:
        q = img.quantize(colors=256, method=Image.Quantize.LIBIMAGEQUANT)
    except (ValueError, OSError):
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


def pacote(orig, atlas, saida, brilho=40):
    """Troca a textura 0 do WAD interno pelo atlas, com o brilho no alfa (a textura 1 fica a do lutador original).

    O jogo desenha o personagem em passadas: a 1ª põe a textura nos UVs do modelo e grava o alfa dela na tela; a 2ª
    lê a MESMA textura como mapa de reflexo (UV tirado das normais) e soma Cs·Ad, ou seja, pesada por esse alfa. O
    Homem de Terno tem alfa 0x80 em tudo (escuro, o reflexo quase não aparece); num atlas claro isso vira manchas.
    O alfa abaixo de 4 reprova o teste de alfa da 1ª passada e o pixel some, por isso o mínimo é 4.
    brilho: número 0–255 (igual em tudo) ou PNG em tons de cinza no mapeamento do atlas."""
    d = bytearray(open(orig, "rb").read())
    assert d[:4] == b"PWF ", "não é WAD interno"
    o, n = struct.unpack_from("<I", d, 0x20)[0], struct.unpack_from("<I", d, 0x24)[0]
    assert d[o:o + 3] == b"P2N", "esperava P2N na textura 0"
    import tempfile
    img = Image.open(atlas).convert("RGBA")
    if isinstance(brilho, str) and not brilho.isdigit():
        b = Image.open(brilho).convert("L").resize(img.size)
    else:
        b = Image.new("L", img.size, int(brilho))
    # alfa no PNG 8..255 vira 4..0x80 no GS (de_png grava (a+1)//2)
    img.putalpha(b.point(lambda v: 8 + v * 247 // 255))
    with tempfile.TemporaryDirectory() as tmp:
        open(f"{tmp}/0.p2n", "wb").write(d[o:o + n])
        img.save(f"{tmp}/atlas.png")
        de_png(f"{tmp}/atlas.png", f"{tmp}/0.p2n", f"{tmp}/0.novo")
        novo = open(f"{tmp}/0.novo", "rb").read()
    if len(novo) != n:  # atlas de outro tamanho: o WAD interno é refeito com a textura 0 nova (troca)
        with tempfile.TemporaryDirectory() as tmp2:
            open(f"{tmp2}/0.novo", "wb").write(novo)
            open(f"{tmp2}/orig.wad", "wb").write(d)
            troca(f"{tmp2}/orig.wad", 0, f"{tmp2}/0.novo", saida)
        print(f"{saida}: textura 0 = {atlas} ({len(novo)} bytes), brilho no alfa ({brilho})")
        return
    d[o:o + n] = novo
    open(saida, "wb").write(d)
    print(f"{saida}: textura 0 = {atlas}, brilho no alfa ({brilho})")


def mini(p2n):
    """P2N de 8×8 (8 bits, paleta cinza) com o cabeçalho de outro."""
    h = bytearray(p2n[:0x80])
    struct.pack_into("<3I", h, 0x10, 8, 8, 8)
    struct.pack_into("<2I", h, 0x24, 64, 0x400)
    struct.pack_into("<2I", h, 0x34, 0x480, 0x80)
    struct.pack_into("<I", h, 0x40, 0x480 + 64)
    return bytes(h) + bytes((128, 128, 128, 0x80)) * 256 + bytes(64)


def troca(wad, i, nova, saida, encolher=False):
    d = open(wad, "rb").read()
    assert d[:4] == b"PWF ", "não é WAD interno"
    n = struct.unpack_from("<I", d, 0xC)[0]
    setor = struct.unpack_from("<I", d, 0x14)[0] or 0x80
    ents = [struct.unpack_from("<2I", d, 0x20 + 8 * k) for k in range(n)]
    dados = [d[o:o + t] for o, t in ents]
    dados[int(i)] = open(nova, "rb").read()
    if encolher:
        dados = [x if k == int(i) else mini(x) for k, x in enumerate(dados)]
    out = bytearray(d[:ents[0][0]])  # cabeçalho e tabela, até o 1º arquivo (0x800)
    for k, x in enumerate(dados):
        while len(out) % setor:
            out += b"\0"
        struct.pack_into("<2I", out, 0x20 + 8 * k, len(out), len(x))
        out += x
    struct.pack_into("<I", out, 4, len(out))
    open(saida, "wb").write(out)
    print(f"{saida}: textura {i} = {nova} ({len(out)} bytes, eram {len(d)})")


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
    elif len(a) in (5, 6) and a[0] == "troca":
        troca(*a[1:5], encolher=len(a) == 6 and a[5] == "--encolher-outras")
    elif len(a) in (4, 5) and a[0] == "pacote":
        pacote(a[1], a[2], a[3], a[4].split("=", 1)[1] if len(a) == 5 else None)
    else:
        print(__doc__)
        sys.exit(2)
