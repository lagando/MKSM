"""Prepara o modelo do Kleber para o PS2 no Blender, sem tela (PLANO_KLEBER.md K3b/K4).

uso: blender -b --python scripts/kleber_blender.py -- <modelo.fbx|.obj|.glb> <saída.glb> [pasta das texturas] [--com-arma]

1. Importa e junta as peças por osso do corpo do jogo: tronco (corpo, cabeça, olhos), pé e mão de cada lado e a arma
   (vai para a mão mais perto dela; sem --com-arma ela sai, e os triângulos dela vão para o corpo: pedido do usuário,
   14/12). Cada parte segue um osso inteira (o Kleber não tem pesos; PLANO_KLEBER.md §3b).
2. Reduz cada parte a uma cota de triângulos (~5.000 no total, Decimate).
3. Escala para a altura de um humano (ALTURA, pedido do usuário) com os pés no chão e o centro em x=y=0.
4. Cor: com a pasta das texturas, usa os *_BaseColor.png dos materiais; sem ela, cores provisórias por parte.
5. Exporta um GLB com uma malha por parte (nomes = parte) e grava uma prévia de frente e de lado (<saída>_previa.png).
"""
import math
import os
import sys

import bpy
import mathutils

ALTURA = 1.80  # metros; ajustar à altura do corpo do Homem de Terno quando a K3 medir
COM_ARMA = "--com-arma" in sys.argv
COTAS = {"tronco": 2600 if COM_ARMA else 3700, "pe_e": 300, "pe_d": 300, "mao_e": 350, "mao_d": 350, "arma": 1100 if COM_ARMA else 0}
# cores provisórias (sem as texturas): RGB
PROVISORIAS = {"corpo": (0.80, 0.62, 0.22), "cabeca": (0.72, 0.42, 0.20), "olhos": (0.95, 0.95, 0.95),
               "maos": (0.95, 0.95, 0.95), "pes": (0.15, 0.15, 0.15), "arma": (0.25, 0.25, 0.27), "madeira": (0.45, 0.25, 0.10)}


def args():
    a = [x for x in (sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []) if x != "--com-arma"]
    if len(a) < 2:
        sys.exit(__doc__)
    return a[0], a[1], a[2] if len(a) > 2 else None


def importar(caminho):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    ext = os.path.splitext(caminho)[1].lower()
    if ext == ".fbx":
        bpy.ops.import_scene.fbx(filepath=caminho)
    elif ext == ".obj":
        bpy.ops.wm.obj_import(filepath=caminho)
    else:
        bpy.ops.import_scene.gltf(filepath=caminho)
    malhas = [o for o in bpy.data.objects if o.type == "MESH"]
    for o in malhas:  # aplica as transformações (o FBX tem escalas por peça)
        mw = o.matrix_world.copy()
        o.parent = None
        o.matrix_world = mw
    bpy.ops.object.select_all(action="DESELECT")
    for o in malhas:
        o.select_set(True)
    bpy.context.view_layer.objects.active = malhas[0]
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    return malhas


def material_de(o):
    m = o.data.materials[0] if o.data.materials else None
    return (m.name if m else "").lower()


def centro(o):
    vs = [o.matrix_world @ v.co for v in o.data.vertices]
    return sum(vs, mathutils.Vector()) / max(1, len(vs))


def classificar(malhas):
    """Parte de cada peça pelo nome do material."""
    grupos = {k: [] for k in COTAS}
    soltas = {"maos": [], "pes": []}
    for o in malhas:
        m = material_de(o)
        if m.startswith("corpo") and m in ("corpo",) or m in ("cabeca", "olhos"):
            grupos["tronco"].append(o)
        elif m == "maos":
            soltas["maos"].append(o)
        elif m == "pes":
            soltas["pes"].append(o)
        else:
            grupos["arma"].append(o)
    # lado pelo x do centro (o Blender importa com Z para cima)
    for nome, chave in (("maos", "mao"), ("pes", "pe")):
        lista = sorted(soltas[nome], key=lambda o: centro(o).x)
        if len(lista) >= 2:
            grupos[chave + "_e"].append(lista[-1])  # +x = esquerda do personagem olhando para -y
            grupos[chave + "_d"].append(lista[0])
        else:
            grupos[chave + "_d"] += lista
    return grupos


def cor_provisoria(o):
    m = material_de(o)
    for chave, c in PROVISORIAS.items():
        if chave in m:
            return c
    if "madeira" in m or m.startswith("cabo"):
        return PROVISORIAS["madeira"]
    return PROVISORIAS["arma"]


def pintar(o, texturas):
    """Material único com a textura de cor, ou a cor provisória."""
    nome = material_de(o)
    img = None
    if texturas:
        for f in os.listdir(texturas):
            if f.lower().endswith("_basecolor.png") and nome.replace("_", "") in f.lower().replace("_", ""):
                img = bpy.data.images.load(os.path.join(texturas, f), check_existing=True)
                break
    mat = bpy.data.materials.new(f"k_{nome}")
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes["Principled BSDF"]
    if img:
        t = mat.node_tree.nodes.new("ShaderNodeTexImage")
        t.image = img
        mat.node_tree.links.new(t.outputs["Color"], bsdf.inputs["Base Color"])
    else:
        c = cor_provisoria(o)
        bsdf.inputs["Base Color"].default_value = (*c, 1.0)
        mat.diffuse_color = (*c, 1.0)  # a cor que a prévia (Workbench) mostra
    o.data.materials.clear()
    o.data.materials.append(mat)
    return img is not None


def juntar(nome, objs):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    if len(objs) > 1:
        bpy.ops.object.join()
    o = bpy.context.view_layer.objects.active
    o.name = o.data.name = nome
    return o


def triangulos(o):
    return sum(len(p.vertices) - 2 for p in o.data.polygons)


def reduzir(o, cota):
    t = triangulos(o)
    if t > cota:
        mod = o.modifiers.new("reduzir", "DECIMATE")
        mod.ratio = cota / t
        bpy.context.view_layer.objects.active = o
        bpy.ops.object.modifier_apply(modifier=mod.name)
    return triangulos(o)


def escalar(partes):
    vs = [o.matrix_world @ v.co for o in partes for v in o.data.vertices]
    zmin, zmax = min(v.z for v in vs), max(v.z for v in vs)
    cx = (min(v.x for v in vs) + max(v.x for v in vs)) / 2
    cy = (min(v.y for v in vs) + max(v.y for v in vs)) / 2
    s = ALTURA / max(1e-9, zmax - zmin)
    for o in partes:
        o.location = (-cx * s, -cy * s, -zmin * s)
        o.scale = (s, s, s)
    bpy.ops.object.select_all(action="DESELECT")
    for o in partes:
        o.select_set(True)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    return s


def previa(saida):
    cena = bpy.context.scene
    cena.render.engine = "BLENDER_WORKBENCH"
    cena.display.shading.color_type = "MATERIAL"
    cena.render.resolution_x, cena.render.resolution_y = 480, 640
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    cena.collection.objects.link(cam)
    cena.camera = cam
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = ALTURA * 1.15
    sol = bpy.data.objects.new("sol", bpy.data.lights.new("sol", "SUN"))
    cena.collection.objects.link(sol)
    imagens = []
    for nome, pos, rot in (("frente", (0, -5, ALTURA / 2), (math.pi / 2, 0, 0)), ("lado", (5, 0, ALTURA / 2), (math.pi / 2, 0, math.pi / 2))):
        cam.location, cam.rotation_euler = pos, rot
        cena.render.filepath = f"{saida}_{nome}.png"
        bpy.ops.render.render(write_still=True)
        imagens.append(cena.render.filepath)
    return imagens


def main():
    modelo, saida, texturas = args()
    malhas = importar(modelo)
    grupos = classificar(malhas)
    com_textura = sum(pintar(o, texturas) for o in malhas)
    if not COM_ARMA:
        for o in grupos.pop("arma"):
            bpy.data.objects.remove(o, do_unlink=True)
    partes = []
    for nome, objs in grupos.items():
        if objs:
            partes.append(juntar(nome, objs))
    for o in partes:
        antes = triangulos(o)
        depois = reduzir(o, COTAS[o.name])
        print(f"[kleber] {o.name}: {antes} -> {depois} triângulos")
    s = escalar(partes)
    print(f"[kleber] escala x{s:.2f} para {ALTURA} m; total {sum(triangulos(o) for o in partes)} triângulos; "
          f"peças com textura: {com_textura} de {len(malhas)}{' (cores provisórias)' if not com_textura else ''}")
    bpy.ops.object.select_all(action="DESELECT")
    for o in partes:
        o.select_set(True)
    bpy.ops.export_scene.gltf(filepath=saida, export_format="GLB", use_selection=True)
    print(f"[kleber] exportado {saida}")
    try:
        for f in previa(os.path.splitext(saida)[0]):
            print(f"[kleber] prévia {f}")
    except Exception as e:  # render sem tela pode faltar em algumas máquinas; o GLB já está pronto
        print(f"[kleber] prévia não renderizou: {e}")


main()
