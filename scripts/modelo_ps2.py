#!/usr/bin/env python3
"""Modelo de lutador do jogo (…PS2.bin, "2EMP") -> OBJ, para conferir o formato (PLANO_KLEBER.md K3).

uso: modelo_ps2.py <modelo.ps2bin> <saida.obj> [textura.png]
     (o modelo sai do WAD com: scripts/wad.py extract extraido_full 5981 terno.ps2bin)

Formato (decifrado em 14/12 no Homem de Terno, entrada 5981):
  - "2EMP"; em 0xD4, o esqueleto: registros de 0x4C bytes (+0 offset do próximo, +4 = 0x0A, +8 índice do pai, −1 = raiz,
    +0xC nome de 32 bytes, +0x2C posição x, y, z em float; Y negativo para cima, pés em 0, frente em −Z).
  - Depois, a malha em blocos ligados, um por osso: cabeçalho de 0x34 bytes (+0 offset do próximo bloco, 0 no último;
    +4 = 0x0B; +8 = 2; +0xC número de índices; +0x10 número de vértices; +0x14 = 1; +0x18..+0x24 até 4 ossos, −1 = vago;
    +0x28 = 0xBC; +0x2C início dos vértices; +0x30 início das faixas).
  - Vértice de 64 bytes (inteiros de 16 bits): 0–2 posição em relação ao centro do modelo (= posição do jogo + (0, 465, 22));
    3–5 normal ÷ 4096; 7–8 UV ÷ 4096; 9 peso ÷ 4096 (1,0 = só o osso do bloco); 13 e 14 (?); 15–17 posição relativa ao osso.
  - Faixas: cabeçalho de 0x14 bytes (0, 0x10, número de faixas, número de índices, ponteiro), depois índices de 16 bits
    nos vértices do bloco; o bit 0x8000 começa uma faixa nova.
"""
import struct
import sys


def ler(caminho):
    d = open(caminho, "rb").read()
    assert d[:4] == b"2EMP", "não é um modelo 2EMP"
    ossos, off = [], 0xD4
    while 0 < off < len(d) - 0x4C:
        nxt, k, pai = struct.unpack_from("<IIi", d, off)
        nome = d[off + 12:off + 44].split(b"\0")[0].decode("latin-1")
        if k != 0x0A or not nome.isprintable() or not nome:
            break
        ossos.append({"nome": nome, "pai": pai, "pos": struct.unpack_from("<3f", d, off + 44)})
        if nxt <= off:
            break
        off = nxt
    # a malha começa logo depois do último osso
    off = 0xD4 + 0x4C * len(ossos)
    blocos = []
    while off and off < len(d) - 0x34:
        h = struct.unpack_from("<13I", d, off)
        if h[1] != 0x0B:
            break
        nidx, nv, ini, fx = h[3], h[4], h[11], h[12]
        vs = [struct.unpack_from("<32h", d, ini + i * 64) for i in range(nv)]
        _, _, nfaixas, nind, ptr = struct.unpack_from("<5I", d, fx)
        ind = struct.unpack_from(f"<{nind}H", d, ptr)
        faixas, atual = [], []
        for i in ind:
            if i & 0x8000 and atual:
                faixas.append(atual)
                atual = []
            atual.append(i & 0x7FFF)
        if atual:
            faixas.append(atual)
        blocos.append({"osso": h[6], "vertices": vs, "faixas": faixas})
        off = h[0]
    return ossos, blocos


def triangulos(faixa):
    for k in range(len(faixa) - 2):
        a, b, c = faixa[k], faixa[k + 1], faixa[k + 2]
        if a != b and b != c and a != c:
            yield (a, b, c) if k % 2 == 0 else (b, a, c)


def para_obj(caminho, saida, textura=None):
    ossos, blocos = ler(caminho)
    linhas = []
    if textura:
        mtl = saida.rsplit(".", 1)[0] + ".mtl"
        open(mtl, "w").write(f"newmtl pele\nmap_Kd {textura}\n")
        linhas += [f"mtllib {mtl.rsplit('/', 1)[-1]}", "usemtl pele"]
    base, ntri = 1, 0
    for b in blocos:
        nome = ossos[b["osso"]]["nome"] if b["osso"] < len(ossos) else f"osso{b['osso']}"
        linhas.append(f"g {nome}")
        for v in b["vertices"]:
            linhas.append(f"v {v[0]} {-v[1]} {-v[2]}")  # Y para cima, frente em +Z
            linhas.append(f"vt {v[7] / 4096:.4f} {1 - v[8] / 4096:.4f}")
            linhas.append(f"vn {v[3] / 4096:.4f} {-v[4] / 4096:.4f} {-v[5] / 4096:.4f}")
        for f in b["faixas"]:
            for t in triangulos(f):
                linhas.append("f " + " ".join(f"{base + i}/{base + i}/{base + i}" for i in t))
                ntri += 1
        base += len(b["vertices"])
    open(saida, "w").write("\n".join(linhas) + "\n")
    print(f"{len(ossos)} ossos, {len(blocos)} blocos, {base - 1} vértices, {ntri} triângulos -> {saida}")


def autoteste():
    assert list(triangulos([0, 1, 2, 3])) == [(0, 1, 2), (2, 1, 3)]
    assert list(triangulos([0, 0, 1, 2])) == [(1, 0, 2)]
    return True


if __name__ == "__main__":
    assert autoteste()
    if len(sys.argv) not in (3, 4):
        print(__doc__)
        sys.exit(2)
    para_obj(*sys.argv[1:])
