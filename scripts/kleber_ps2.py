#!/usr/bin/env python3
"""Converte o GLB preparado no Blender (scripts/kleber_blender.py) para o modelo do jogo, "2EMP" (PLANO_KLEBER.md K4).

uso: kleber_ps2.py <preparado.glb> <modelo_base.ps2bin> <saida.ps2bin> [--desce-braco=454]

O modelo de base dá o cabeçalho e o esqueleto (o corpo que o personagem ocupa; ver GUIA_PERSONAGEM_NOVO.md). Cada parte do
GLB (malha com o nome da parte) vira blocos presos a um osso inteiro (PARTES), sem pesos divididos. A corrente de cada braço
desce DESCE_BRACO unidades no esqueleto gravado (os ombros do personagem mais baixos que os de um humano; o kleber_blender.py
mede pelos olhos e põe os punhos lá).

Coordenadas: Blender em metros, Z para cima, frente em −Y  →  jogo: (x, −z, y) × 873 / 1,80 (Y negativo para cima, frente
em −Z). Vértice de 64 bytes (modelo_ps2.py): posição em relação ao centro do modelo (jogo + CENTRO), normal e UV × 4096,
peso 4096, campo 13 = osso − 256, 14 = −1, 15–17 posição em relação ao osso; o resto copiado de um vértice do modelo de base.
"""
import os
import struct
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kleber_avaliar as glb  # noqa: E402  (leitor de glTF)
import modelo_ps2  # noqa: E402

ALTURA_JOGO, ALTURA_BLENDER = 873.0, 1.80
CENTRO = (0, 465, 22)  # medido no Homem de Terno: posição gravada = posição do jogo + CENTRO
PARTES = {"tronco": "pelvis", "mao_e": "l_hand", "mao_d": "r_hand", "pe_e": "l_foot", "pe_d": "r_foot", "arma": "r_hand"}
BRACO = ("clavicle", "shoulder", "bicep", "forearm", "wrist", "hand", "hand_end")
MAX_VERTICES = int(next((a.split("=")[1] for a in sys.argv if a.startswith("--max-vertices=")), 400))  # por bloco (o maior do Homem de Terno tem 627)


def partes_do_glb(caminho):
    """Malhas do GLB por nome de nó: posições, normais e UVs no mundo (pose de repouso) e triângulos."""
    js, buffers, _ = glb.ler_gltf(caminho)
    out = {}
    for no in js.get("nodes", []):
        if "mesh" not in no:
            continue
        m = glb.matriz_no(no)
        for prim in js["meshes"][no["mesh"]]["primitives"]:
            a = prim["attributes"]
            p = glb.acessor(js, buffers, a["POSITION"])
            p = (m @ np.c_[p, np.ones(len(p))].T).T[:, :3]
            nrm = glb.acessor(js, buffers, a["NORMAL"]) @ m[:3, :3].T if "NORMAL" in a else np.zeros_like(p)
            uv = glb.acessor(js, buffers, a["TEXCOORD_0"]) if "TEXCOORD_0" in a else np.zeros((len(p), 2))
            tri = glb.acessor(js, buffers, prim["indices"]).reshape(-1, 3)
            out.setdefault(no.get("name", "?"), []).append((p, nrm, uv, tri))
    return out


# teste: personagem girado em volta do eixo vertical (graus), para ver a frente com a câmera do jogo
GIRAR = next((float(a.split("=")[1]) for a in sys.argv if a.startswith("--girar=")), 0.0)


def para_jogo(v):
    """(x, y, z) do glTF (Y para cima, frente +Z depois do exportador do Blender) → jogo."""
    k = ALTURA_JOGO / ALTURA_BLENDER
    c, s = np.cos(np.radians(GIRAR)), np.sin(np.radians(GIRAR))
    x, z = v[:, 0] * c + v[:, 2] * s, -v[:, 0] * s + v[:, 2] * c
    return np.stack([x * k, -v[:, 1] * k, -z * k], axis=1)


def converter(entrada, base, saida, desce=454.0):
    ossos, _, d = modelo_ps2.ler(base)
    nomes = [o["nome"] for o in ossos]
    pos = {o["nome"]: list(o["pos"]) for o in ossos}
    # esqueleto com os braços abaixados (y do jogo é negativo para cima: descer = somar)
    esq = bytearray(d[0xD4:0xD4 + 0x4C * len(ossos)])
    for i, o in enumerate(ossos):
        if any(o["nome"].endswith("_" + b) for b in BRACO):
            pos[o["nome"]][1] += desce
            struct.pack_into("<f", esq, i * 0x4C + 0x2C + 4, pos[o["nome"]][1])
    _, blocos_base, _ = modelo_ps2.ler(base)
    resto = blocos_base[0]["brutos"][36:64]  # bytes 36–63 de um vértice do modelo de base (cor, campos fixos)
    blocos = []
    total_tri = 0
    for nome, prims in partes_do_glb(entrada).items():
        osso = PARTES.get(nome)
        if osso not in nomes:
            print(f"aviso: parte {nome} sem osso, fica de fora")
            continue
        bi = nomes.index(osso)
        bx, by, bz = pos[osso]
        for p, nrm, uv, tri in prims:
            g = para_jogo(p)
            n = para_jogo(nrm)
            n /= np.maximum(1e-9, np.linalg.norm(n, axis=1))[:, None]
            # divide os triângulos em blocos de até MAX_VERTICES vértices
            k = 0
            while k < len(tri):
                usados, mapa, tris = [], {}, []
                while k < len(tri) and len(usados) + 3 <= MAX_VERTICES:
                    t = []
                    for vi in tri[k]:
                        if vi not in mapa:
                            mapa[vi] = len(usados)
                            usados.append(vi)
                        t.append(mapa[vi])
                    tris.append(t)
                    k += 1
                brutos = bytearray()
                for vi in usados:
                    x, y, z = g[vi]
                    h = [round(x + CENTRO[0]), round(y + CENTRO[1]), round(z + CENTRO[2]),
                         round(n[vi][0] * 4096), round(n[vi][1] * 4096), round(n[vi][2] * 4096), 0,
                         round(uv[vi][0] * 4096), round(uv[vi][1] * 4096), 4096, 0, 0, 0, bi - 256, -1,
                         round(x - bx), round(y - by), round(z - bz)]
                    brutos += struct.pack("<18h", *[max(-32768, min(32767, int(v))) for v in h]) + resto
                indices = []
                for t in tris:
                    # ordem invertida: na ordem do glTF o jogo descartava a frente e mostrava o lado de dentro (14/12)
                    indices += [t[0] | 0x8000, t[2], t[1]]
                blocos.append({"ossos": [bi, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF], "brutos": bytes(brutos), "indices": indices, "nfaixas": len(tris)})
                total_tri += len(tris)
    cab = bytearray(d[:0xD4])
    struct.pack_into("<I", cab, 0xC8, len(blocos))
    arquivo = modelo_ps2.gravar(cab, esq, blocos)
    open(saida, "wb").write(arquivo)
    print(f"{len(blocos)} blocos, {total_tri} triângulos, {len(arquivo)} bytes -> {saida} (base: {len(d)} bytes)")
    return arquivo


def autoteste():
    v = para_jogo(np.array([[0.0, 1.8, 0.0]]))  # 1,80 m para cima no glTF = topo da cabeça
    assert abs(v[0][1] + 873) < 1e-6
    return True


if __name__ == "__main__":
    assert autoteste()
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    desce = next((float(a.split("=")[1]) for a in sys.argv if a.startswith("--desce-braco=")), 454.0)
    if len(args) != 3:
        print(__doc__)
        sys.exit(2)
    converter(*args, desce=desce)
