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
CRESCER = True  # corpo que não cabe cresce o arquivo (L9; só com o corpo no fim do arquivo)
BRACO_DO_MODELO = False  # --braco-do-modelo: o braço do esqueleto vai do ombro à mão do modelo (encolhe se precisar)
PESOS_BLENDER = False  # --pesos-blender: pesos da pele pela difusão de calor do Blender (scripts/pesos_blender.py)
OMBRO_MAIS = 0.0  # unidades do jogo; ver pesos_pele
POSE_A = False  # pele em pose A (braços inclinados para baixo): endireitar_bracos antes dos pesos (Lulu)
TRONCO_COLUNA = False  # --tronco-coluna: tronco nos 3 ossos da coluna (pelve, abdômen, peito) em vez de só a pelve
SEM_BRACOS = False  # pele sem braços (asas coladas no corpo, Galinha): os ossos do braço não pegam vértice nenhum
MAX_VERTICES_2 = 120
MAX_OSSOS_BLOCO = 2  # pele: ossos por bloco (o formato de vértice conhecido tem 2 pesos; com 3–4 o jogo travou na carga)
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


# Pele (malha "pele" do preparar_blender.py, modelo em pose T): cada vértice segue os 2 ossos mais perto, pela distância
# ao segmento de cada osso (do osso até o filho). Ossos do Liu Kang; os de um lado só pegam vértices desse lado.
# O tronco inteiro (quadril ao pescoço) num osso só, a pelve: a postura do Liu torce o peito em relação ao quadril, e numa
# barriga redonda a calça (presa à pelve) atravessava a barriga (presa ao peito) na frente (Po, 15/12).
# A cabeça inteira no osso da cabeça (do pescoço para cima): com o osso do pescoço pegando a parte de baixo do rosto, a
# animação dobrava a cara ao meio e os olhos viravam riscos (cabeça grande do Po, 15/12).
SEGMENTOS = [("pelvis", "neck"), ("neck", "head_end"),
             ("l_bicep", "l_forearm"), ("l_forearm", "l_hand"), ("l_hand", "l_finger00"),
             ("r_bicep", "r_forearm"), ("r_forearm", "r_hand"), ("r_hand", "r_finger00"),
             ("l_thigh", "l_calf"), ("l_calf", "l_foot"), ("l_foot", "l_toe"),
             ("r_thigh", "r_calf"), ("r_calf", "r_foot"), ("r_foot", "r_toe")]


FAIXA = 30.0
RAMPA = 45.0  # meia largura da transição tronco→braço no ombro


def onde_comeca_o_braco(g):
    """|x| onde o tronco acaba e começa o braço (pose T): andando do centro para fora, onde a altura do corte vertical
    cai para menos de 2,5x a grossura do braço (medida perto da mão). Devolve também a faixa de y do braço ali. Antes o
    limite era o x do osso do bíceps, que depois de esticar o braço fica longe do tronco: no Po o ombro entre os dois
    ficava no tronco, na horizontal, e virava "asas" com o braço abaixado (15/12)."""
    x = np.abs(g[:, 0])
    xmax = x.max()
    passo = xmax / 40
    def altura(a, b):
        s = g[(x >= a) & (x < b), 1]
        return (s.max() - s.min()) if len(s) > 2 else None
    grossura = altura(0.75 * xmax, 0.9 * xmax) or 1.0
    ombro = 0.5 * xmax
    xs = np.arange(0, xmax, passo)
    for a in xs:
        h = altura(a, a + 2 * passo)
        if h is not None and h < 2.5 * grossura and a > 0.15 * xmax:
            ombro = a
            break
    s = g[(x >= ombro) & (x < ombro + 4 * passo), 1]
    faixa = (s.min() - 20, s.max() + 20) if len(s) else (-1e9, 1e9)
    return ombro, faixa


def pesos_do_blender(g, tri, segs):
    """Pesos de cada segmento por difusão de calor no Blender (scripts/pesos_blender.py): N×S, ou None sem o Blender.
    Os vértices são unidos por posição antes (o glTF separa nas costuras de UV e o calor não atravessa a costura)."""
    import shutil, subprocess, tempfile
    blender = os.environ.get("BLENDER") or shutil.which("blender")
    if not blender:
        print("pele: sem o Blender, pesos pela distância")
        return None
    chave = np.round(g, 1)
    unicos, inverso = np.unique(chave, axis=0, return_inverse=True)
    inverso = inverso.reshape(-1)
    t = inverso[np.asarray(tri)]
    t = t[(t[:, 0] != t[:, 1]) & (t[:, 1] != t[:, 2]) & (t[:, 0] != t[:, 2])]
    with tempfile.TemporaryDirectory() as tmp:
        np.savez(f"{tmp}/e.npz", v=unicos, t=t, a=np.array([a for _, a, _ in segs]), b=np.array([b for _, _, b in segs]))
        r = subprocess.run([blender, "-b", "--python", os.path.join(os.path.dirname(os.path.abspath(__file__)), "pesos_blender.py"),
                            "--", f"{tmp}/e.npz", f"{tmp}/w.npy"], capture_output=True, text=True)
        if r.returncode != 0 or not os.path.exists(f"{tmp}/w.npy"):
            print("pele: o Blender não deu os pesos, fica a distância")
            return None
        print("pele:", next((l for l in r.stdout.splitlines() if l.startswith("[pesos]")), "pesos do Blender"))
        return np.load(f"{tmp}/w.npy")[inverso]


def pesos_pele(g, pos, nomes, tri=None):
    """Para cada vértice (coordenadas do jogo): (osso 0, osso 1, peso 1 de 0 a 1), osso 1 = -1 se um só.
    Com PESOS_BLENDER e os triângulos, os pesos vêm da difusão de calor do Blender (juntas mais macias), com as mesmas
    regras (o que a distância proíbe fica fora); vértice sem peso do Blender usa a distância."""
    # o segmento pescoço→topo da cabeça vai no osso "head" (o nome da esquerda só marca onde o segmento começa)
    osso_seg = {"neck": "head"}
    ombro, faixa_y = onde_comeca_o_braco(g)
    # --ombro-mais N: o braço começa N unidades além do ombro, só na divisão dos pesos (o pivô fica no ombro): a gola
    # de pele da Lulu ia até o começo do braço e esticava em "asas" quando o braço mexia (15/12)
    ombro += OMBRO_MAIS
    # --tronco-coluna: corpo magro (Lagando, 16/12): o peito segue o osso do peito, pai dos braços; com o tronco todo na
    # pelve, a guarda do Liu torce o peito e a camisa ficava dura como uma caixa, puxando a pele nos ombros
    seg_lista = SEGMENTOS
    if TRONCO_COLUNA and all(x in pos for x in ("abdomen", "chest")):
        seg_lista = [("pelvis", "abdomen"), ("abdomen", "chest"), ("chest", "neck")] + SEGMENTOS[1:]
    segs = [(nomes.index(osso_seg.get(a, a)), np.array(pos[a]), np.array(pos[b])) for a, b in seg_lista if a in pos and b in pos]
    dist = np.empty((len(g), len(segs)))
    for k, (_, a, b) in enumerate(segs):
        ab = b - a
        t = np.clip(((g - a) @ ab) / max(float(ab @ ab), 1e-9), 0.0, 1.0)
        dist[:, k] = np.linalg.norm(g - (a + t[:, None] * ab), axis=1)
        nome_k = nomes[segs[k][0]]
        # perna só abaixo do quadril e braço só para fora do ombro (numa barriga larga a frente da calça fica mais perto
        # da coxa que da espinha, e a coxa dobrada da postura a puxava por cima da barriga; Po, 15/12)
        lado_k = nome_k[:2]
        if any(x in nome_k for x in ("thigh", "calf", "foot")) and lado_k + "thigh" in pos:
            # y do jogo é negativo para cima: "acima do quadril" é y MENOR que o da coxa. Com o sinal trocado (antes de 15/12)
            # a perna só pegava o que estava acima do quadril, ou seja, nada: as pernas ficavam presas no tronco e não
            # mexiam na corrida (Lagando)
            dist[g[:, 1] < pos[lado_k + "thigh"][1], k] = np.inf
            # nem o que está para fora do corpo (patinhas do lado do casco do Caranguejo ficam no tronco, 15/12)
            dist[np.abs(g[:, 0]) > 0.85 * ombro, k] = np.inf
        if any(x in nome_k for x in ("bicep", "forearm", "hand")) and SEM_BRACOS:
            dist[:, k] = np.inf
        if any(x in nome_k for x in ("bicep", "forearm", "hand")):
            dist[np.abs(g[:, 0]) < ombro - RAMPA, k] = np.inf
            # perto do corpo, o braço só pega a altura do braço: a lateral da barriga embaixo dele fica no tronco (no Po o
            # braço puxava a lateral da barriga junto, 15/12)
            fora_da_faixa = (g[:, 1] < faixa_y[0]) | (g[:, 1] > faixa_y[1])
            dist[(np.abs(g[:, 0]) < ombro + 3 * RAMPA) & fora_da_faixa, k] = np.inf
        lado = nomes[segs[k][0]][:2]
        if lado == "l_":
            dist[g[:, 0] < -20.0, k] = np.inf  # osso esquerdo (x > 0 no jogo) não pega o lado direito
        elif lado == "r_":
            dist[g[:, 0] > 20.0, k] = np.inf
    ordem = np.argsort(dist, axis=1)
    tronco = nomes.index("chest" if TRONCO_COLUNA and "chest" in pos else "pelvis")  # o ombro passa do braço para cá
    calor = pesos_do_blender(g, tri, segs) if PESOS_BLENDER and tri is not None else None
    if calor is not None:
        calor = np.where(np.isfinite(dist), calor, 0.0)

    out = []
    for i in range(len(g)):
        if calor is not None and calor[i].sum() > 1e-3:
            k0, k1 = np.argsort(-calor[i])[:2]
            w0, w1c = float(calor[i, k0]), float(calor[i, k1])
            w = w1c / (w0 + w1c) if w1c > 0 else 0.0
            out.append((segs[k0][0], segs[k1][0] if w > 0.02 else -1, w if w > 0.02 else 0.0))
            continue
        k0, k1 = ordem[i, 0], ordem[i, 1]
        d0, d1 = dist[i, k0], dist[i, k1]
        # só divide com o 2º osso numa faixa estreita da junta (FAIXA unidades): com faixa larga a axila da pose T
        # virava uma "capa" esticada entre o braço e o tronco quando o braço desce (Po, 15/12)
        w1 = 0.0
        if np.isfinite(d1) and d1 - d0 < FAIXA:
            w1 = 0.5 * (1.0 - (d1 - d0) / FAIXA)
        b0, b1 = segs[k0][0], segs[k1][0]
        x, y = abs(g[i, 0]), g[i, 1]
        if not SEM_BRACOS and abs(x - ombro) < RAMPA and faixa_y[0] <= y <= faixa_y[1]:
            # ombro: do tronco para o bíceps aos poucos, pela distância ao começo do braço
            biceps = nomes.index(("l_" if g[i, 0] > 0 else "r_") + "bicep")
            t = (x - (ombro - RAMPA)) / (2 * RAMPA)
            out.append((biceps, tronco, 1.0 - t))
            continue
        out.append((b0, b1 if w1 > 0.02 else -1, w1 if w1 > 0.02 else 0.0))
    return out


def endireitar_bracos(prims):
    """Pose A -> pose T (coordenadas do modelo: y para cima, x para o lado). Em cada lado acha onde o tronco acaba (o
    corte vertical cai para a grossura do braço), o ombro (meio do braço ali) e a mão (pontas), e gira o braço em volta
    do ombro até a linha ombro->mão ficar na horizontal, com uma transição curta no ombro. Com o braço inclinado, o pivô
    do braço do esqueleto ia para a altura das mãos, longe do ombro, e a manga girava errado na animação (Lulu, 15/12).
    Braço quase na horizontal (< 12°) fica como está."""
    tudo = np.concatenate([q for q, _, _, _ in prims])
    xmax = float(np.abs(tudo[:, 0]).max())
    altura = float(tudo[:, 1].max() - tudo[:, 1].min())
    saida = [(q.copy(), n.copy() if n is not None else None, uv, tri) for q, n, uv, tri in prims]
    for lado in (1.0, -1.0):
        x = lado * tudo[:, 0]
        maos = tudo[x > 0.88 * xmax]
        if len(maos) < 3:
            continue
        def corte(a, b):
            s_ = tudo[(x >= a) & (x < b), 1]
            return (s_.max() - s_.min()) if len(s_) > 2 else None
        grossura = corte(0.75 * xmax, 0.9 * xmax) or 0.05 * altura
        passo = xmax / 40
        xs = None
        for a in np.arange(0.1 * xmax, xmax, passo):
            h = corte(a, a + 2 * passo)
            if h is not None and h < 2.5 * grossura:
                xs = a
                break
        if xs is None:
            continue
        # reta do braço: o meio (em y) de cada fatia de x, do tronco até a mão; o ombro é onde ela encontra o tronco
        cx, cy = [], []
        for a in np.arange(xs, 0.95 * xmax, passo):
            fatia = tudo[(x >= a) & (x < a + passo)]
            if len(fatia) > 2:
                cx.append(a + passo / 2)
                cy.append(0.5 * (fatia[:, 1].min() + fatia[:, 1].max()))
        if len(cx) < 3:
            continue
        inclinacao, base = np.polyfit(cx, cy, 1)
        ombro = np.array([lado * xs, inclinacao * xs + base])
        mao = np.array([lado * float(np.abs(maos[:, 0]).mean()), inclinacao * float(np.abs(maos[:, 0]).mean()) + base])
        ang = np.arctan(inclinacao)  # negativo = braço para baixo
        if abs(np.degrees(ang)) < 8:
            continue
        print(f"pele: braço {'esquerdo' if lado > 0 else 'direito'} a {np.degrees(ang):.0f}°, levantado para a horizontal")
        rampa = 0.04 * xmax
        for k, (q, n, uv, tri) in enumerate(saida):
            xq = lado * q[:, 0]
            # só o braço: para fora do tronco e acima de onde a mão fica (a saia, embaixo, não gira)
            sel = (xq > xs - rampa) & (q[:, 1] > mao[1] - 3.0 * grossura)
            w = np.clip((xq - (xs - rampa)) / (2 * rampa), 0.0, 1.0) * sel
            t = -ang * w * lado  # gira para cima: no lado direito (x < 0) o sentido inverte
            c, s_ = np.cos(t), np.sin(t)
            dx, dy = q[:, 0] - ombro[0], q[:, 1] - ombro[1]
            q[:, 0] = ombro[0] + c * dx - s_ * dy
            q[:, 1] = ombro[1] + s_ * dx + c * dy
            if n is not None:
                nx, ny = n[:, 0].copy(), n[:, 1].copy()
                n[:, 0] = c * nx - s_ * ny
                n[:, 1] = s_ * nx + c * ny
    return saida


def maos_da_pele(p):
    """Pontas da pose T (|x| maior) como as mãos, para o --ajustar-bracos."""
    xmax = np.abs(p[:, 0]).max()
    return {"mao_e": [(p[p[:, 0] > 0.88 * xmax], None, None, None)], "mao_d": [(p[p[:, 0] < -0.88 * xmax], None, None, None)]}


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
    if "pele" in partes and POSE_A and not SEM_BRACOS:  # --pose-a: braços inclinados viram pose T
        partes["pele"] = endireitar_bracos(partes["pele"])
    if SEM_BRACOS:
        ajustar = False
    if ajustar:
        medir = partes
        if "pele" in partes:
            medir = maos_da_pele(np.concatenate([p for p, _, _, _ in partes["pele"]]))
        desce, estica = ajuste_dos_bracos(medir, pos)
        if "pele" in partes and estica < 1.0:
            # braço do modelo mais curto que o do Liu: não encolhe o esqueleto (com x0,70 a Formiga ficava com as mãos
            # no quadril e os braços espetados para fora na guarda, 15/12)
            estica = 1.0
        print(f"braços: descem {desce:.0f} unidades e esticam x{estica:.2f}")
    clav = {i: clavicula(ossos, i) for i in abaixa}
    xclav = {i: pos[nomes[c]][0] for i, c in clav.items()}
    for i in abaixa:  # y do jogo é negativo para cima: descer = somar; esticar = afastar da clavícula (x)
        pos[nomes[i]][1] += desce
        pos[nomes[i]][0] = xclav[i] + (pos[nomes[i]][0] - xclav[i]) * estica
    if "pele" in partes and not SEM_BRACOS:
        # pele: o pivô do braço (bíceps) vai para onde o tronco acaba no modelo, e o resto do braço estica para a mão ficar
        # onde estava. Com o bíceps fora do corpo (x 290 com o tronco acabando em 223 no Po), o braço girava em volta de
        # um ponto fora do ombro e puxava a pele das costas numa "capa" (15/12).
        pele_jogo = np.concatenate([para_jogo(p) for p, _, _, _ in partes["pele"]])
        ombro, _ = onde_comeca_o_braco(pele_jogo)
        xmax_pele = float(np.abs(pele_jogo[:, 0]).max())
        mao_modelo = float(np.abs(pele_jogo[np.abs(pele_jogo[:, 0]) > 0.88 * xmax_pele, 0]).mean())
        for lado in ("l_", "r_"):
            if lado + "bicep" not in pos or lado + "hand" not in pos:
                continue
            # o ombro de verdade é o osso "shoulder" (Liu Kang: clavícula 11, ombro 107, bíceps 175 no meio do braço,
            # cotovelo 234, punho 359): com o bíceps no ombro do modelo o cotovelo ia para 30% do braço e o braço dobrava
            # perto do ombro (Lagando, 15/12). Sem esse osso, o bíceps.
            raiz = lado + "shoulder" if lado + "shoulder" in pos else lado + "bicep"
            xb, xm = abs(pos[raiz][0]), abs(pos[lado + "hand"][0])
            if xm - xb < 1:
                continue
            # --braco-do-modelo: a mão do esqueleto vai para a mão do modelo (braço do Kintaro bem mais comprido que o
            # da 18: com a mão dele lá longe, as mangas viravam lâminas compridas, 15/12); sem ela, a mão fica onde estava
            alvo = mao_modelo if BRACO_DO_MODELO else xm
            f = (alvo - ombro) / (xm - xb)
            for k in abaixa:
                x = pos[nomes[k]][0]
                if nomes[k].startswith(lado) and abs(x) >= xb - 0.5:
                    pos[nomes[k]][0] = np.sign(x) * (ombro + (abs(x) - xb) * f)
        print(f"pele: ombro em x {ombro:.0f}")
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
        if nome == "pele":
            for p, nrm, uv, tri in prims:
                total_tri += pele_em_blocos(p, nrm, uv, tri, pos, nomes, ossos, cen, resto, bool(objs), blocos)
            continue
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


def pele_em_blocos(p, nrm, uv, tri, pos, nomes, ossos, cen, resto, varios, blocos):
    """Malha com pesos automáticos em blocos de até 4 ossos e MAX_VERTICES vértices (vértices de 2 ossos, formato no
    converter). Devolve os triângulos gravados."""
    g = para_jogo(p)
    n = para_jogo(nrm)
    n /= np.maximum(1e-9, np.linalg.norm(n, axis=1))[:, None]
    pv = pesos_pele(g, pos, nomes, tri)
    # triângulo com a ordem dos cantos contra a normal dos vértices (sai assim do Decimate ou do arquivo): o jogo descarta
    # a frente dele e mostra o que está dentro (a calça do Po aparecia na barriga, 15/12); vira para concordar com a normal
    tri = [list(t) for t in tri]
    viradas = 0
    for t in tri:
        a_, b_, c_ = g[t[0]], g[t[1]], g[t[2]]
        if np.dot(np.cross(b_ - a_, c_ - a_), n[t[0]] + n[t[1]] + n[t[2]]) < 0:
            t[1], t[2] = t[2], t[1]
            viradas += 1
    if viradas:
        print(f"pele: {viradas} triângulos virados para concordar com a normal")
    # cantos de cada triângulo: (vértice, osso 0, osso 1, peso 1). Se o triângulo passa de MAX_OSSOS_BLOCO ossos, perde os
    # 2ºs ossos; se ainda passa (3 cantos em 3 ossos), vai inteiro no osso do 1º canto. A chave inclui os ossos, então um
    # vértice dividido entre triângulos diferentes vira cópias (cada bloco tem os vértices dele de qualquer jeito).
    # Os ossos de um bloco têm de ser uma corrente (cada um ancestral do anterior), como no Liu Kang e no Siriguejo:
    # irmãos no mesmo bloco (pescoço + bíceps) travaram a carga (15/12).
    def ancestrais(b):
        r = []
        while b >= 0:
            r.append(b)
            b = ossos[b]["pai"]
        return r
    def corrente(conj):
        if len(conj) > MAX_OSSOS_BLOCO:
            return False
        fundo = max(conj, key=lambda b: len(ancestrais(b)))
        return set(conj) <= set(ancestrais(fundo))
    cantos = []
    for t in tri:
        c = [(vi,) + tuple(pv[vi]) for vi in t]
        if not corrente({b for x in c for b in x[1:3] if b >= 0}):
            c = [(x[0], x[1], -1, 0.0) for x in c]
        if not corrente({x[1] for x in c}):
            c = [(x[0], c[0][1], -1, 0.0) for x in c]
        cantos.append(c)
    def ossos_tri(c):
        return frozenset(b for x in c for b in x[1:3] if b >= 0)
    ordem = sorted(range(len(tri)), key=lambda k: sorted(ossos_tri(cantos[k])))
    k, total = 0, 0
    while k < len(ordem):
        usados, mapa, tris, conj = [], {}, [], set()
        while k < len(ordem):
            c = cantos[ordem[k]]
            novo = conj | ossos_tri(c)
            novos_v = sum(1 for x in c if x not in mapa)
            limite = MAX_VERTICES if len(novo) < 2 else MAX_VERTICES_2  # bloco de 2 ossos: o Liu Kang não passa de 121
            if not corrente(novo) or len(usados) + novos_v > limite:
                assert tris, "triângulo que não cabe sozinho num bloco"
                break
            conj = novo
            tt = []
            for x in c:
                if x not in mapa:
                    mapa[x] = len(usados)
                    usados.append(x)
                tt.append(mapa[x])
            tris.append(tt)
            k += 1
        # o peso k é do osso k da lista do bloco (filho antes do pai, como no Liu Kang), não do 1º osso do vértice
        def fundo(b):
            d = 0
            while ossos[b]["pai"] >= 0:
                b, d = ossos[b]["pai"], d + 1
            return d
        lista_b = sorted(conj, key=fundo, reverse=True)
        brutos = bytearray()
        for nvi, (vi, b0, b1, w) in enumerate(usados):
            x, y, z = g[vi]
            w1 = int(round(w * 4096)) if b1 >= 0 else 0
            peso = {b0: 4096 - w1}
            if w1:
                peso[b1] = w1
            pesos = [peso.get(b, 0) for b in lista_b] + [0] * (2 - len(lista_b))
            bytes_v = [(b if peso.get(b, 0) else 0xFF) for b in lista_b] + [0xFF] * (2 - len(lista_b))
            ossos_v = bytes_v[0] | (bytes_v[1] << 8)
            rel = [pos[nomes[b]] for b in lista_b]
            p0 = rel[0]
            h = [round(x + cen[0]), round(y + cen[1]), round(z + cen[2]),
                 round(n[vi][0] * 4096), round(n[vi][1] * 4096), round(n[vi][2] * 4096), TEXTURA if varios else 0,
                 round(uv[vi][0] * 4096), round(uv[vi][1] * 4096), pesos[0], pesos[1], 0, 0, ossos_v - 65536 if ossos_v >= 32768 else ossos_v, -1,
                 round(x - p0[0]), round(y - p0[1]), round(z - p0[2])]
            r = bytearray(resto)
            if len(rel) > 1:
                p1 = rel[1]
                struct.pack_into("<3h", r, 0, *[max(-32768, min(32767, round(c))) for c in (x - p1[0], y - p1[1], z - p1[2])])
            if varios:
                struct.pack_into("<h", r, (29 - 18) * 2, 0)
                struct.pack_into("<h", r, (30 - 18) * 2, 3 * len(tris) if nvi == 0 else 0)
            brutos += struct.pack("<18h", *[max(-32768, min(32767, int(v))) for v in h]) + r
        indices = []
        for t in tris:
            indices += [t[0] | 0x8000, t[2], t[1]]
        lista = lista_b + [0xFFFFFFFF] * (4 - len(lista_b))
        blocos.append({"ossos": lista, "brutos": bytes(brutos), "indices": indices, "nfaixas": len(tris)})
        total += len(tris)
    return total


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
    # shortcut: 95% do espaço, medido no Liu Kang (309 KB carregam, 319 KB travavam, 15/12, Po). A causa era a área de
    # memória do jogador cheia (16/12, ARQUITETURA "Área de memória do jogador"); com a área de 4 MB dá para revisar.
    # só com blocos de 2 ossos: o Kleber (um osso por bloco) carrega com 320 KB no mesmo espaço
    dois = any(sum(1 for x in b["ossos"] if x != 0xFFFFFFFF) > 1 for b in blocos)
    espaco = int((final - prim) * (0.95 if dois else 1.0))
    ultimo = all(desc < final for desc, _, _, _ in objs)  # o corpo é o último objeto: depois dele só a cauda
    if len(novo) - prim > espaco and ultimo and CRESCER:
        # Arquivo maior (L9, 15/12): a cauda (registros de 0x70 bytes ligados, caixas de colisão) vai para depois dos
        # blocos novos. Ela aponta para ela mesma (+0 próximo registro, +0x40 e +0x60 campos dele): esses ponteiros
        # andam junto; com só o "próximo" do último bloco corrigido, a carga travava (era o "outro caminho").
        cauda = bytearray(out[final:])
        novo_final = (len(novo) + 15) & ~15
        novo = bytearray(out[:prim])
        modelo_ps2.anexa_blocos(novo, blocos, corpo[0], novo_final)
        novo += b"\0" * (novo_final - len(novo))
        delta = novo_final - final
        for k in range(0, len(cauda) - 3, 4):
            v = struct.unpack_from("<I", cauda, k)[0]
            if final <= v <= len(out):
                struct.pack_into("<I", cauda, k, v + delta)
        novo += cauda
        struct.pack_into("<I", novo, corpo[0] + 0xC, len(blocos))
        print(f"blocos: {novo_final - prim} bytes (o corpo cresceu {delta} bytes; arquivo {len(novo)} bytes)")
        return bytes(novo)
    if len(novo) - prim > espaco:
        raise SystemExit(f"não cabe: {len(novo) - prim} bytes de blocos, o espaço do corpo é {espaco} "
                         f"(~{int(len(blocos) and sum(b['nfaixas'] for b in blocos) * espaco / (len(novo) - prim))} triângulos)")
    out[prim:prim + len(novo) - prim] = novo[prim:]
    print(f"blocos: {len(novo) - prim} de {espaco} bytes do corpo")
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
