#!/usr/bin/env python3
"""Avalia o modelo 3D do Kleber antes da conversão (PLANO_KLEBER.md §3 e K4).

uso: kleber_avaliar.py <modelo.glb|.gltf|.obj> [pasta de saída]

Mostra malhas, vértices, triângulos, tamanho, eixo de cima, esqueleto, animações e texturas, compara com o alvo do corpo
do Homem de Terno e grava na pasta de saída (padrão: <modelo>_avaliacao/) as texturas e uma prévia de frente e de lado
(prevista.png), para conferir a pose (T ou A) e para onde ele olha. FBX: abra no Blender e exporte em GLB
(Arquivo → Exportar → glTF 2.0, formato "glTF Binary").
Só usa numpy e Pillow.
"""
import json
import os
import struct
import sys

import numpy as np
from PIL import Image, ImageDraw

# Alvo (PLANO_KLEBER.md §3; atlas do Homem de Terno: 512×256 + 128×64, 8 bits).
ALVO_TRIANGULOS = 5000
ALVO_TEXTURA = (512, 256)


# ---------- GLB / glTF ----------
TIPOS = {5120: "b", 5121: "B", 5122: "h", 5123: "H", 5125: "I", 5126: "f"}
COMPS = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}


def ler_gltf(caminho):
    dados = open(caminho, "rb").read()
    binario = b""
    if dados[:4] == b"glTF":
        pos, js = 12, None
        while pos < len(dados):
            tam, tipo = struct.unpack_from("<I4s", dados, pos)
            pedaco = dados[pos + 8:pos + 8 + tam]
            if tipo == b"JSON":
                js = json.loads(pedaco)
            elif tipo == b"BIN\0":
                binario = pedaco
            pos += 8 + tam
    else:
        js = json.loads(dados)
    pasta = os.path.dirname(os.path.abspath(caminho))
    buffers = []
    for b in js.get("buffers", []):
        if "uri" in b:
            buffers.append(open(os.path.join(pasta, b["uri"]), "rb").read())
        else:
            buffers.append(binario)
    return js, buffers, pasta


def acessor(js, buffers, i):
    a = js["accessors"][i]
    v = js["bufferViews"][a["bufferView"]]
    n, c = a["count"], COMPS[a["type"]]
    fmt = TIPOS[a["componentType"]]
    passo = v.get("byteStride") or struct.calcsize(fmt) * c
    base = v.get("byteOffset", 0) + a.get("byteOffset", 0)
    buf = buffers[v["buffer"]]
    linhas = [struct.unpack_from("<" + fmt * c, buf, base + k * passo) for k in range(n)]
    return np.array(linhas, dtype=np.float64 if fmt == "f" else np.int64)


def matriz_no(no):
    if "matrix" in no:
        return np.array(no["matrix"], dtype=np.float64).reshape(4, 4).T
    t = np.array(no.get("translation", [0, 0, 0]), dtype=np.float64)
    q = np.array(no.get("rotation", [0, 0, 0, 1]), dtype=np.float64)
    s = np.array(no.get("scale", [1, 1, 1]), dtype=np.float64)
    x, y, z, w = q
    r = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                  [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                  [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])
    m = np.eye(4)
    m[:3, :3] = r * s
    m[:3, 3] = t
    return m


def avaliar_gltf(caminho, saida):
    js, buffers, pasta = ler_gltf(caminho)
    rel = {"formato": "glTF/GLB", "malhas": 0, "vertices": 0, "triangulos": 0, "pontos": [], "faces": []}
    # posição no mundo de cada nó com malha (a pose de repouso, sem animação)
    nos = js.get("nodes", [])
    pais = {}
    for i, no in enumerate(nos):
        for f in no.get("children", []):
            pais[f] = i

    def mundo(i):
        m = matriz_no(nos[i])
        while i in pais:
            i = pais[i]
            m = matriz_no(nos[i]) @ m
        return m

    for i, no in enumerate(nos):
        if "mesh" not in no:
            continue
        m = mundo(i)
        for prim in js["meshes"][no["mesh"]]["primitives"]:
            if prim.get("mode", 4) != 4:
                continue
            p = acessor(js, buffers, prim["attributes"]["POSITION"])
            p = (m @ np.c_[p, np.ones(len(p))].T).T[:, :3]
            if "indices" in prim:
                ind = acessor(js, buffers, prim["indices"]).reshape(-1, 3)
            else:
                ind = np.arange(len(p)).reshape(-1, 3)
            rel["faces"].append(ind + sum(len(x) for x in rel["pontos"]))
            rel["pontos"].append(p)
            rel["malhas"] += 1
            rel["vertices"] += len(p)
            rel["triangulos"] += len(ind)
            rel.setdefault("pesos", "JOINTS_0" in prim["attributes"] and "WEIGHTS_0" in prim["attributes"])
    rel["ossos"] = sum(len(s.get("joints", [])) for s in js.get("skins", []))
    rel["nomes_ossos"] = [nos[j].get("name", f"osso{j}") for s in js.get("skins", []) for j in s.get("joints", [])]
    rel["animacoes"] = [a.get("name", f"anim{k}") for k, a in enumerate(js.get("animations", []))]
    rel["texturas"] = []
    for k, img in enumerate(js.get("images", [])):
        if "uri" in img and not img["uri"].startswith("data:"):
            dados = open(os.path.join(pasta, img["uri"]), "rb").read()
            nome = os.path.basename(img["uri"])
        elif "bufferView" in img:
            v = js["bufferViews"][img["bufferView"]]
            dados = buffers[v["buffer"]][v.get("byteOffset", 0):v.get("byteOffset", 0) + v["byteLength"]]
            ext = ".png" if img.get("mimeType", "").endswith("png") else ".jpg"
            nome = img.get("name", f"textura{k}") + ext
        else:
            continue
        destino = os.path.join(saida, nome)
        open(destino, "wb").write(dados)
        rel["texturas"].append(destino)
    return rel


# ---------- OBJ ----------
def avaliar_obj(caminho, saida):
    pts, faces, mtls = [], [], []
    for linha in open(caminho, errors="replace"):
        p = linha.split()
        if not p:
            continue
        if p[0] == "v":
            pts.append([float(x) for x in p[1:4]])
        elif p[0] == "f":
            idx = [int(x.split("/")[0]) for x in p[1:]]
            idx = [i - 1 if i > 0 else len(pts) + i for i in idx]
            for k in range(1, len(idx) - 1):
                faces.append([idx[0], idx[k], idx[k + 1]])
        elif p[0] == "mtllib":
            mtls.append(os.path.join(os.path.dirname(os.path.abspath(caminho)), " ".join(p[1:])))
    texturas = []
    for m in mtls:
        if not os.path.exists(m):
            continue
        for linha in open(m, errors="replace"):
            p = linha.split()
            if p and p[0].lower().startswith("map_"):
                t = os.path.join(os.path.dirname(m), p[-1])
                if os.path.exists(t) and t not in texturas:
                    texturas.append(t)
    return {"formato": "OBJ (sem esqueleto nem animação: só malha)", "malhas": 1, "vertices": len(pts),
            "triangulos": len(faces), "pontos": [np.array(pts)], "faces": [np.array(faces, dtype=np.int64).reshape(-1, 3)],
            "ossos": 0, "nomes_ossos": [], "animacoes": [], "pesos": False, "texturas": texturas}


# ---------- prévia ----------
def previa(pontos, faces, destino, cima):
    p = np.vstack(pontos)
    f = np.vstack(faces) if faces else np.zeros((0, 3), dtype=np.int64)
    # eixos: (horizontal, vertical) para frente e lado
    outros = [k for k in range(3) if k != cima]
    vistas = [("frente", outros[0]), ("lado", outros[1])]
    lado = 400
    img = Image.new("RGB", (lado * 2, lado), (30, 30, 30))
    d = ImageDraw.Draw(img)
    vmin, vmax = p.min(0), p.max(0)
    escala = (lado - 40) / max(1e-9, (vmax - vmin).max())
    for n, (nome, h) in enumerate(vistas):
        ox = n * lado + lado / 2
        cx = (vmin[h] + vmax[h]) / 2
        for tri in f[:: max(1, len(f) // 40000)]:
            xy = [(ox + (p[i, h] - cx) * escala, lado - 20 - (p[i, cima] - vmin[cima]) * escala) for i in tri]
            d.polygon(xy, outline=(120, 200, 255))
        d.text((n * lado + 8, 8), nome, fill=(255, 255, 255))
    img.save(destino)


def relatorio(caminho, saida):
    os.makedirs(saida, exist_ok=True)
    ext = os.path.splitext(caminho)[1].lower()
    if ext in (".glb", ".gltf"):
        r = avaliar_gltf(caminho, saida)
    elif ext == ".obj":
        r = avaliar_obj(caminho, saida)
    else:
        sys.exit(f"{ext}: use GLB, glTF ou OBJ (FBX: exporte em GLB pelo Blender)")
    p = np.vstack(r["pontos"])
    tam = p.max(0) - p.min(0)
    # glTF: Y é sempre para cima (especificação). OBJ: Y, a não ser que outro eixo seja bem mais comprido (em T, a
    # envergadura passa da altura, então "o maior eixo" erra).
    cima = 1 if ext != ".obj" or tam[1] * 1.5 > tam.max() else int(np.argmax(tam))
    altura = tam[cima]
    print(f"Formato: {r['formato']}")
    print(f"Malhas: {r['malhas']}, vértices: {r['vertices']}, triângulos: {r['triangulos']}")
    print(f"Tamanho (x, y, z): {tam[0]:.3f} × {tam[1]:.3f} × {tam[2]:.3f}; eixo de cima: {'xyz'[cima]}; altura {altura:.3f}")
    print(f"Esqueleto: {r['ossos']} ossos{' (' + ', '.join(r['nomes_ossos'][:12]) + ('...' if r['ossos'] > 12 else '') + ')' if r['ossos'] else ''}; "
          f"pesos: {'sim' if r.get('pesos') else 'não'}; animações: {len(r['animacoes'])} {r['animacoes'][:8]}")
    for t in r["texturas"]:
        try:
            with Image.open(t) as im:
                print(f"Textura: {os.path.basename(t)} {im.size[0]}×{im.size[1]} {im.mode}")
        except OSError:
            print(f"Textura: {os.path.basename(t)} (não abriu)")
    previa(r["pontos"], r["faces"], os.path.join(saida, "previa.png"), cima)
    print(f"Prévia de frente e de lado: {os.path.join(saida, 'previa.png')}")
    print("\nO que falta para o jogo:")
    falta = []
    if r["triangulos"] > ALVO_TRIANGULOS:
        falta.append(f"reduzir de {r['triangulos']} para ~{ALVO_TRIANGULOS} triângulos (o conversor reduz, ou no Blender: modificador Decimate)")
    if not r["ossos"]:
        falta.append("esqueleto e pesos: a K3b encaixa o esqueleto do Homem de Terno (não precisa fazer nada)")
    if not r["texturas"]:
        falta.append("textura: nenhuma encontrada (mande o PNG junto, ou exporte o GLB com a textura embutida)")
    for t in r["texturas"]:
        with Image.open(t) as im:
            if im.size[0] * im.size[1] > ALVO_TEXTURA[0] * ALVO_TEXTURA[1]:
                falta.append(f"{os.path.basename(t)} {im.size[0]}×{im.size[1]}: o conversor reduz para {ALVO_TEXTURA[0]}×{ALVO_TEXTURA[1]} e 256 cores")
    if not 0.5 < altura < 3.0:
        falta.append(f"escala: altura {altura:.3f} não parece metro (o conversor ajusta pela altura do corpo do jogo)")
    for f in falta or ["nada: pronto para a conversão (K4)"]:
        print(f"  - {f}")
    return r


def autoteste():
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        obj = os.path.join(d, "t.obj")
        with open(obj, "w") as f:
            f.write("v 0 0 0\nv 0.3 0 0\nv 0 1.8 0\nv 0 0 0.2\nf 1 2 3\nf 1 3 4\n")
        r = avaliar_obj(obj, d)
        assert r["vertices"] == 4 and r["triangulos"] == 2
    return True


if __name__ == "__main__":
    assert autoteste()
    if len(sys.argv) not in (2, 3):
        print(__doc__)
        sys.exit(2)
    modelo = sys.argv[1]
    relatorio(modelo, sys.argv[2] if len(sys.argv) == 3 else os.path.splitext(modelo)[0] + "_avaliacao")
