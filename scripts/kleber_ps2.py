#!/usr/bin/env python3
"""Converte o GLB preparado no Blender (scripts/kleber_blender.py) para o modelo do jogo, "2EMP" (PLANO_KLEBER.md K4).

uso: kleber_ps2.py <preparado.glb> <modelo_base.ps2bin> <saida.ps2bin> [--desce-braco=454] [--estica-braco=1] [--ajustar-bracos]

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
# partes do kleber_blender.py -> osso; uma malha com o nome de um osso do corpo também serve (sem pesos divididos)
PARTES = {"tronco": "pelvis", "mao_e": "l_hand", "mao_d": "r_hand", "pe_e": "l_foot", "pe_d": "r_foot", "arma": "r_hand"}
BRACO = ("clavicle", "shoulder", "bicep", "forearm", "wrist", "hand", "hand_end")
# objetos do modelo de base que ficam (pelo nome dos ossos; ex.: --manter=dragon, o dragão da fatality do Liu Kang, que o
# jogo só mostra na hora com o lutador no número do Liu Kang); os outros que não são o corpo somem
MANTER = [x for a in sys.argv if a.startswith("--manter=") for x in a.split("=", 1)[1].split(",") if x]
COLAR = "--sem-colar" not in sys.argv  # emendas com o osso vizinho (ver converter)
TEXTURA = int(next((a.split("=")[1] for a in sys.argv if a.startswith("--textura=")), 1))  # campo 6 nos modelos de vários objetos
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


def centro(blocos, ossos):
    """Posição gravada − (osso + posição relativa ao osso), nos vértices de um osso só: o "centro" do modelo de base
    (Homem de Terno (0, 465, 22); Liu Kang (0, 451, 4))."""
    c = [(v[0] - ossos[b["osso"]]["pos"][0] - v[15], v[1] - ossos[b["osso"]]["pos"][1] - v[16], v[2] - ossos[b["osso"]]["pos"][2] - v[17])
         for b in blocos for v in b["vertices"] if v[9] == 4096 and b["osso"] < len(ossos)]
    return tuple(round(float(x)) for x in np.median(np.array(c), axis=0)) if c else CENTRO


def braco(ossos):
    """Índices da corrente de cada braço: as clavículas e tudo que pende delas (mão, dedos)."""
    out = set()
    for i, o in enumerate(ossos):
        k = i
        while k >= 0:
            if ossos[k]["nome"].endswith("_clavicle"):
                out.add(i)
                break
            k = ossos[k]["pai"]
    return out


def clavicula(ossos, i):
    """Índice da clavícula de onde o osso i pende (−1 se não pende de nenhuma)."""
    while i >= 0:
        if ossos[i]["nome"].endswith("_clavicle"):
            return i
        i = ossos[i]["pai"]
    return -1


def ajuste_dos_bracos(partes, pos):
    """--ajustar-bracos: mede onde estão as mãos do modelo (partes mao_e/mao_d ou l_hand/r_hand) e devolve (desce,
    estica): quanto a corrente do braço desce e quanto ela estica para os lados (a partir da clavícula) para o osso da mão
    cair nelas. Ex.: o Seu Siriguejo tem os braços na altura da barriga e as garras bem longe do corpo."""
    ys, ks = [], []
    for nomes_parte, osso, clav in ((("mao_e", "l_hand"), "l_hand", "l_clavicle"), (("mao_d", "r_hand"), "r_hand", "r_clavicle")):
        pts = [para_jogo(p) for n in nomes_parte for p, _, _, _ in partes.get(n, [])]
        if not pts or osso not in pos or clav not in pos:
            continue
        c = np.concatenate(pts).mean(axis=0)
        ys.append(c[1] - pos[osso][1])
        ks.append((c[0] - pos[clav][0]) / (pos[osso][0] - pos[clav][0]))
    if not ys:
        raise SystemExit("--ajustar-bracos: o modelo não tem partes de mão (mao_e/mao_d ou l_hand/r_hand)")
    return float(np.mean(ys)), float(np.mean(ks))


def converter(entrada, base, saida, desce=454.0, estica=1.0, ajustar=False):
    ossos, blocos_base, d = modelo_ps2.ler(base)
    objs = modelo_ps2.objetos(d)
    if objs:  # vários objetos (Liu Kang): os blocos de cada um, para achar o centro e o objeto do corpo
        blocos_base = []
        for desc, nblk, prim, _ in objs:
            blocos_base += modelo_ps2.ler_blocos(d, prim, nblk)
    nomes = [o["nome"] for o in ossos]
    pos = {o["nome"]: list(o["pos"]) for o in ossos}
    cen = centro(blocos_base, ossos)
    abaixa = braco(ossos)
    partes = partes_do_glb(entrada)
    if ajustar:
        desce, estica = ajuste_dos_bracos(partes, pos)
        print(f"braços: descem {desce:.0f} unidades e esticam x{estica:.2f}")
    clav = {i: clavicula(ossos, i) for i in abaixa}
    xclav = {i: pos[nomes[c]][0] for i, c in clav.items()}
    for i in abaixa:  # y do jogo é negativo para cima: descer = somar; esticar = afastar da clavícula (x)
        pos[nomes[i]][1] += desce
        pos[nomes[i]][0] = xclav[i] + (pos[nomes[i]][0] - xclav[i]) * estica
    # campos 18–31 do vértice: 18–26 são as posições relativas ao 2º–4º osso (zero com um osso só); 27–31 do modelo de base
    resto = b"\0" * 18 + blocos_base[0]["brutos"][54:64]
    blocos = []
    total_tri = 0
    # Emendas (--colar, padrão ligado): cada parte presa a um osso ganha um 2º osso, o da parte vizinha mais perto da raiz
    # no esqueleto (antebraço -> bíceps, bíceps -> corpo, olhos -> corpo...). Os vértices que encostam na vizinha seguem o
    # osso dela inteiro, e o peso cai com a distância: as pontas ficam coladas e a parte estica, em vez de soltar na
    # junta quando a animação dobra o braço ou gira o tronco (pedido do usuário, 15/12, Seu Siriguejo). Formato dos
    # vértices de dois ossos lido no Liu Kang: campos 9–12 pesos, campo 13 = osso do peso 0 e do peso 1 (um byte cada,
    # 0xFF = nenhum), 15–17 posição relativa ao 1º osso, 18–20 ao 2º.
    ossos_partes = {}
    for nome in partes:
        osso = PARTES.get(nome, nome)
        if osso in nomes:
            ossos_partes.setdefault(nomes.index(osso), []).append(nome)
    pontos = {bi: np.concatenate([para_jogo(p) for n in ns for p, _, _, _ in partes[n]]) for bi, ns in ossos_partes.items()}
    def vizinho(bi):
        k = ossos[bi]["pai"]
        while k >= 0 and k not in ossos_partes:
            k = ossos[k]["pai"]
        return k
    for nome, prims in partes.items():
        # nome da parte (tronco, mao_e...) ou o nome de um osso do corpo (l_forearm, head...): a malha vai inteira nele
        osso = PARTES.get(nome, nome)
        if osso not in nomes:
            print(f"aviso: parte {nome} sem osso, fica de fora")
            continue
        bi = nomes.index(osso)
        bx, by, bz = pos[osso]
        ni = vizinho(bi) if COLAR else -1
        for p, nrm, uv, tri in prims:
            g = para_jogo(p)
            peso_viz = np.zeros(len(g))
            if ni >= 0:
                raio = min(0.35 * float((g.max(axis=0) - g.min(axis=0)).max()), 140.0)
                outros = pontos[ni]
                dist = np.array([np.sqrt(((outros - v) ** 2).sum(axis=1)).min() for v in g])
                peso_viz = np.clip(1.0 - dist / max(raio, 1e-6), 0.0, 1.0)
                nx, ny, nz = pos[nomes[ni]]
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
                for nvi, vi in enumerate(usados):
                    x, y, z = g[vi]
                    # campo 6 = textura (0 = a primeira do pacote, onde vai o atlas)
                    w1 = int(round(peso_viz[vi] * 4096))
                    w0 = 4096 - w1
                    ossos_v = (bi if w0 else 0xFF) | ((ni if w1 else 0xFF) << 8)
                    h = [round(x + cen[0]), round(y + cen[1]), round(z + cen[2]),
                         round(n[vi][0] * 4096), round(n[vi][1] * 4096), round(n[vi][2] * 4096), TEXTURA if objs else 0,
                         round(uv[vi][0] * 4096), round(uv[vi][1] * 4096), w0, w1, 0, 0, ossos_v - 65536 if ossos_v >= 32768 else ossos_v, -1,
                         round(x - bx), round(y - by), round(z - bz)]
                    r = bytearray(resto)
                    if w1:  # posição relativa ao 2º osso (campos 18–20)
                        struct.pack_into("<3h", r, 0, *[max(-32768, min(32767, round(c))) for c in (x - nx, y - ny, z - nz)])
                    if objs:
                        # modelo de vários objetos (Liu Kang): campo 29 por bloco (0 serve; o significado falta) e, no 1º
                        # vértice, campo 30 = triângulos × 3 (o carregador usa; sem isso a carga trava)
                        struct.pack_into("<h", r, (29 - 18) * 2, 0)
                        struct.pack_into("<h", r, (30 - 18) * 2, 3 * len(tris) if nvi == 0 else 0)
                    brutos += struct.pack("<18h", *[max(-32768, min(32767, int(v))) for v in h]) + r
                indices = []
                for t in tris:
                    # ordem invertida: na ordem do glTF o jogo descartava a frente e mostrava o lado de dentro (14/12)
                    indices += [t[0] | 0x8000, t[2], t[1]]
                usa_viz = ni >= 0 and any(peso_viz[vi] > 0 and round(peso_viz[vi] * 4096) for vi in usados)
                blocos.append({"ossos": [bi, ni if usa_viz else 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF], "brutos": bytes(brutos), "indices": indices, "nfaixas": len(tris)})
                total_tri += len(tris)
    if objs:
        arquivo = anexar(d, objs, ossos, abaixa, pos, blocos)
    else:
        esq = bytearray(d[0xD4:0xD4 + 0x4C * len(ossos)])
        for i in abaixa:
            struct.pack_into("<2f", esq, i * 0x4C + 0x2C, pos[nomes[i]][0], pos[nomes[i]][1])
        cab = bytearray(d[:0xD4])
        struct.pack_into("<I", cab, 0xC8, len(blocos))
        arquivo = modelo_ps2.gravar(cab, esq, blocos)
    open(saida, "wb").write(arquivo)
    print(f"{len(blocos)} blocos, {total_tri} triângulos, {len(arquivo)} bytes -> {saida} (base: {len(d)} bytes, centro {tuple(round(c) for c in cen)})")
    return arquivo


def anexar(d, objs, ossos, abaixa, pos, blocos):
    """Modelo de vários objetos (Liu Kang): nada muda de lugar (há ponteiros absolutos no arquivo). Os braços descem em
    todas as cópias do esqueleto; os outros objetos (tiras de pano, o dragão) ficam com os vértices no osso (somem); os
    blocos do personagem vão no fim do arquivo, e o descritor do objeto do corpo passa a apontar para eles."""
    out = bytearray(d)
    corpo = None
    for desc, nblk, prim, prox in objs:
        esq = desc + 0x18
        for i in abaixa:  # as cópias do esqueleto são iguais à primeira: a mesma posição ajustada em todas
            struct.pack_into("<2f", out, esq + i * 0x4C + 0x2C, pos[ossos[i]["nome"]][0], pos[ossos[i]["nome"]][1])
        nomes_obj = {ossos[b["osso"]]["nome"] for b in modelo_ps2.ler_blocos(d, prim, nblk) if b["osso"] < len(ossos)}
        if "head" in nomes_obj:
            corpo = (desc, prox)
    assert corpo, "objeto do corpo (com a cabeça) não achado"
    for desc, nblk, prim, prox in objs:
        if desc == corpo[0]:
            continue
        if MANTER and any(any(m in ossos[b["osso"]]["nome"] for m in MANTER) for b in modelo_ps2.ler_blocos(d, prim, nblk) if b["osso"] < len(ossos)):
            continue
        off = prim
        for _ in range(nblk):  # some: posição e posições relativas a zero
            h = struct.unpack_from("<13I", out, off)
            for v in range(h[4]):
                a = h[11] + v * 64
                out[a:a + 6] = bytes(6)
                out[a + 30:a + 54] = bytes(24)
            off = h[0]
    # o jogo acha o 1º bloco logo depois da cópia do esqueleto (não pelo +0x14 do descritor) e o carregador quer os
    # ponteiros sempre para a frente (com o último bloco apontando para trás, a carga travou; 15/12). O objeto do corpo é
    # o último da corrente: os blocos do personagem entram no lugar dos dele, e o que vinha depois (lista de registros de
    # 0x70 bytes, caixas de colisão) não muda de lugar; no Kung Lao o corpo não é o último objeto, e o próximo também fica.
    prim = next(p for desc, _, p, _ in objs if desc == corpo[0])
    final = corpo[1]
    # o que vem depois do corpo (lista de caixas de colisão) não pode mudar de lugar: com ela 256 bytes adiante, a carga
    # trava (15/12; o jogo a acha por outro caminho além do ponteiro). Os blocos do personagem cabem no espaço dos blocos
    # do corpo original, ou o personagem precisa de menos triângulos (--triangulos no kleber_blender.py)
    novo = bytearray(out[:prim])
    modelo_ps2.anexa_blocos(novo, blocos, corpo[0], final)
    espaco = final - prim
    if len(novo) - prim > espaco:
        raise SystemExit(f"não cabe: {len(novo) - prim} bytes de blocos, o espaço do corpo é {espaco} "
                         f"(~{int(len(blocos) and sum(b['nfaixas'] for b in blocos) * espaco / (len(novo) - prim))} triângulos)")
    out[prim:prim + len(novo) - prim] = novo[prim:]
    # o resto do espaço antigo fica como estava (não é lido: a corrente pula para a cauda)
    struct.pack_into("<I", out, corpo[0] + 0xC, len(blocos))
    return bytes(out)


def autoteste():
    v = para_jogo(np.array([[0.0, 1.8, 0.0]]))  # 1,80 m para cima no glTF = topo da cabeça
    assert abs(v[0][1] + 873) < 1e-6
    return True


if __name__ == "__main__":
    assert autoteste()
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    desce = next((float(a.split("=")[1]) for a in sys.argv if a.startswith("--desce-braco=")), 454.0)
    estica = next((float(a.split("=")[1]) for a in sys.argv if a.startswith("--estica-braco=")), 1.0)
    if len(args) != 3:
        print(__doc__)
        sys.exit(2)
    converter(*args, desce=desce, estica=estica, ajustar="--ajustar-bracos" in sys.argv)
