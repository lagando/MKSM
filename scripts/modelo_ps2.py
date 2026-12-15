#!/usr/bin/env python3
"""Modelo de lutador do jogo (…PS2.bin, "2EMP") -> OBJ, para conferir o formato (PLANO_KLEBER.md K3).

uso: modelo_ps2.py <modelo.ps2bin> <saida.obj> [textura.png]
     modelo_ps2.py --ida-e-volta <modelo.ps2bin>      lê e grava de novo; tem de sair idêntico
     (o modelo sai do WAD com: scripts/wad.py extract extraido_full 5981 terno.ps2bin)

Formato (decifrado em 14/12 no Homem de Terno, entrada 5981):
  - "2EMP"; em 0xD4, o esqueleto: registros de 0x4C bytes (+0 offset do próximo, +4 = 0x0A, +8 índice do pai, −1 = raiz,
    +0xC nome de 32 bytes, +0x2C posição x, y, z em float; Y negativo para cima, pés em 0, frente em −Z).
  - Depois, a malha em blocos ligados, um por osso: cabeçalho de 0x34 bytes (+0 offset do próximo bloco, 0 no último;
    +4 = 0x0B; +8 = 2; +0xC número de índices; +0x10 número de vértices; +0x14 quantos ossos o bloco usa; +0x18..+0x24 até 4 ossos, −1 = vago (bloco com mais de um
    osso: vértices com pesos divididos, campos 9–12);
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
    # o esqueleto começa no registro da bacia (em 0xD4 no Homem de Terno; o Liu Kang e o Kabal têm seções antes)
    inicio = d.find(b"pelvis\0") - 0xC
    ossos, off = [], inicio if inicio > 0 else 0xD4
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
    off = (inicio if inicio > 0 else 0xD4) + 0x4C * len(ossos)
    return ossos, ler_blocos(d, off), d


def ler_blocos(d, off, limite=None):
    """Blocos encadeados a partir de off (até limite blocos, ou até a corrente acabar)."""
    blocos = []
    while off and off < len(d) - 0x34 and (limite is None or len(blocos) < limite):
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
            atual.append(i & 0x3FFF)  # 0x4000: outra marca do começo da faixa (Liu Kang), não faz parte do índice
        if atual:
            faixas.append(atual)
        blocos.append({"osso": h[6], "ossos": list(h[6:10]), "vertices": vs, "faixas": faixas,
                       "brutos": d[ini:ini + nv * 64], "indices": list(ind), "nfaixas": nfaixas, "cab": h})
        off = h[0]
    return blocos


def triangulos(faixa):
    for k in range(len(faixa) - 2):
        a, b, c = faixa[k], faixa[k + 1], faixa[k + 2]
        if a != b and b != c and a != c:
            yield (a, b, c) if k % 2 == 0 else (b, a, c)


def para_obj(caminho, saida, textura=None):
    ossos, blocos, _ = ler(caminho)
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


def gravar(cabecalho, ossos_bytes, blocos):
    """Monta o arquivo: cabeçalho (0xD4) + esqueleto (0x4C por osso) + blocos. Bloco: cabeçalho de 0x34, vértices de 64
    bytes, cabeçalho das faixas (0x14), índices de 16 bits (bit 0x8000 = começo de faixa), alinhado a 4 bytes."""
    out = bytearray(cabecalho) + bytearray(ossos_bytes)
    anexa_blocos(out, blocos, 0xBC, 0)
    return bytes(out)


def anexa_blocos(out, blocos, descritor, proximo_final):
    """Grava os blocos no fim de out (bytearray). descritor: +0x28 de cada bloco (0xBC no Homem de Terno; num modelo de
    vários objetos, o descritor do objeto). O último bloco aponta para proximo_final (0 = fim da corrente)."""
    for k, b in enumerate(blocos):
        ini = len(out)
        nv = len(b["brutos"]) // 64
        ni = len(b["indices"])
        vtx = ini + 0x34
        fx = vtx + nv * 64
        ptr = fx + 0x14
        fim = ptr + ni * 2
        prox = (fim + 3) & ~3
        o = (list(b["ossos"]) + [0xFFFFFFFF] * 4)[:4]
        ntri = ni - 2 * b["nfaixas"]  # +0xC: triângulos (índices − 2 por faixa)
        nossos = sum(1 for x in o if x != 0xFFFFFFFF)  # +0x14: quantos ossos o bloco usa (até 4)
        out += struct.pack("<13I", proximo_final if k == len(blocos) - 1 else prox, 0x0B, 2, ntri, nv, nossos, *o, descritor, vtx, fx)
        out += b["brutos"]
        out += struct.pack("<5I", 0, 0x10, b["nfaixas"], ni, ptr)
        out += struct.pack(f"<{ni}H", *b["indices"])
        out += b"\0" * (prox - fim if k < len(blocos) - 1 else 0)


def objetos(d):
    """Modelos de vários objetos (Liu Kang, Kung Lao): descritores [esqueleto, 5, nº de ossos, nº de blocos, esqueleto,
    1º bloco], cada um com a sua cópia do esqueleto logo depois; os blocos de malha (tipo 0x0B) encadeados pelo +0. Acha os
    descritores pelo formato; no Kung Lao cada objeto começa com um registro "SPRING_WINDINF" de 0x2D0 bytes antes dos blocos. Devolve [(descritor, nº de blocos, 1º bloco,
    próximo do último)] dos objetos de malha; [] num modelo de um objeto só (Homem de Terno)."""
    out = []
    i = d.find(b"pelvis\0") - 0xC - 0x18
    if i < 0:
        return out
    while i <= len(d) - 0x18:
        esq, cinco, nossos, nblk, esq2, prim = struct.unpack_from("<6I", d, i)
        if cinco == 5 and esq == i + 0x18 and esq2 == esq and 0 < nossos < 300 and 0 < nblk < 1000 and 0 < prim < len(d) - 0x34:
            # Kung Lao: antes dos blocos, um registro "SPRING_WINDINF" de 0x2D0 bytes (pano ao vento); os blocos vêm depois
            if d[prim + 0x1C:prim + 0x2A] == b"SPRING_WINDINF":
                prim += 0x2D0
            off, ultimo_prox, malha = prim, 0, True
            for _ in range(nblk):
                if not 0 < off <= len(d) - 0x34 or struct.unpack_from("<I", d, off + 4)[0] != 0x0B:
                    malha = False
                    break
                ultimo_prox = struct.unpack_from("<I", d, off)[0]
                off = ultimo_prox
            if malha:
                out.append((i, nblk, prim, ultimo_prox))
            i = esq + 0x4C * nossos  # pula a cópia do esqueleto
        else:
            i += 4
    return out


def ida_e_volta(caminho):
    ossos, blocos, d = ler(caminho)
    novo = gravar(d[:0xD4], d[0xD4:0xD4 + 0x4C * len(ossos)], blocos)
    iguais = novo == d
    if not iguais:
        dif = next((i for i in range(min(len(novo), len(d))) if novo[i] != d[i]), min(len(novo), len(d)))
        print(f"diferente: {len(novo)} contra {len(d)} bytes, primeiro byte diferente em {dif:#x}")
    else:
        print(f"idêntico ({len(d)} bytes, {len(ossos)} ossos, {len(blocos)} blocos)")
    return iguais


def autoteste():
    assert list(triangulos([0, 1, 2, 3])) == [(0, 1, 2), (2, 1, 3)]
    assert list(triangulos([0, 0, 1, 2])) == [(1, 0, 2)]
    return True


if __name__ == "__main__":
    assert autoteste()
    if len(sys.argv) == 3 and sys.argv[1] == "--ida-e-volta":
        sys.exit(0 if ida_e_volta(sys.argv[2]) else 1)
    if len(sys.argv) not in (3, 4):
        print(__doc__)
        sys.exit(2)
    para_obj(*sys.argv[1:])
