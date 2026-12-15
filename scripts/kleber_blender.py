"""Prepara o modelo do Kleber para o PS2 no Blender, sem tela (PLANO_KLEBER.md K3b/K4).

uso: blender -b --python scripts/kleber_blender.py -- <modelo.fbx|.obj|.glb> <saída.glb> [pasta das texturas] [--com-arma]
     [--mao-aberta] [--triangulos=N]   (N = total; padrão 5.000; 0 = sem redução)

1. Importa e junta as peças por osso do corpo do jogo: tronco (corpo, cabeça, olhos), pé e mão de cada lado e a arma
   (vai para a mão mais perto dela; sem --com-arma ela sai, e os triângulos dela vão para o corpo: pedido do usuário,
   14/12). Cada parte segue um osso inteira (o Kleber não tem pesos; PLANO_KLEBER.md §3b).
2. Reduz cada parte a uma cota de triângulos (~5.000 no total, Decimate).
3. Escala para a altura de um humano (ALTURA, pedido do usuário) com os pés no chão e o centro em x=y=0.
4. Material: com a pasta das texturas, usa os *_BaseColor, *_Metallic e *_Roughness.png de cada material; sem ela,
   cores provisórias e metal por parte (METAL).
5. Metal no PS2 (pedido do usuário, 14/12: "o metallic shader"): o PS2 não calcula metal nem reflexo na hora, então o
   Cycles assa luz, brilho e reflexo (céu em degradê + sol) num atlas só de 512×256 (<saída>_atlas.png), com os UVs
   das partes reempacotados juntos. O brilho fica parado no corpo (não muda com a câmera), como em muitos jogos de PS2.
6. Exporta um GLB com uma malha por parte (nomes = parte), já com o atlas, e prévias de frente e de lado.
"""
import math
import os
import sys

import bpy
import mathutils

ALTURA = 1.80  # metros; ajustar à altura do corpo do Homem de Terno quando a K3 medir
COM_ARMA = "--com-arma" in sys.argv
TAMANHO_PUNHO = 0.28  # metros: punho de desenho, bem maior que um de verdade (~0,12), para o corpo de bala
PUNHO = "--mao-aberta" not in sys.argv  # mãos fechadas em punho (pedido do usuário, 14/12); --mao-aberta usa as do modelo
COTAS = {"tronco": 2600 if COM_ARMA else 3700, "pe_e": 300, "pe_d": 300, "mao_e": 350, "mao_d": 350, "arma": 1100 if COM_ARMA else 0}
# --triangulos N: total de triângulos (as cotas acima são para 5.000, o tamanho de um lutador do PS2; o runtime aguenta mais,
# PLANO_LUTADORES_NOVOS.md L9); 0 = sem redução (o modelo inteiro).
TOTAL = next((int(x.split("=", 1)[1]) for x in sys.argv if x.startswith("--triangulos=")), 5000)
# cores provisórias (sem as texturas): RGB
# metal mais escuro e gasto (pedido do usuário, 14/12: "mais escuro", "metal mais gasto", "contraste")
PROVISORIAS = {"corpo": (0.50, 0.36, 0.13), "cabeca": (0.42, 0.20, 0.10), "olhos": (0.035, 0.035, 0.04),
               "maos": (0.50, 0.36, 0.13), "pes": (0.15, 0.15, 0.15), "arma": (0.25, 0.25, 0.27), "madeira": (0.45, 0.25, 0.10)}
# metal e rugosidade por parte (sem as texturas *_Metallic/*_Roughness): o corpo e a ponta da bala são metal
METAL = {"corpo": (1.0, 0.32), "cabeca": (1.0, 0.28), "olhos": (1.0, 0.18), "maos": (1.0, 0.34), "pes": (0.3, 0.45),
         "arma": (0.9, 0.4), "madeira": (0.0, 0.6)}
# 14/12 (usuário): as mãos com o mesmo metal gasto do corpo e os olhos em preto metálico (antes brancos e foscos)
ATLAS = (512, 256)
CONTRASTE = 1.35  # depois de assar (pedido do usuário: "contraste mais")


def args():
    a = [x for x in (sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []) if x not in ("--com-arma", "--mao-aberta") and not x.startswith("--triangulos=")]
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


def textura(texturas, nome, tipo):
    """O PNG <...nome...>_<tipo>.png da pasta das texturas (nome do material sem "_")."""
    if not texturas:
        return None
    for f in sorted(os.listdir(texturas)):
        if f.lower().endswith(f"_{tipo}.png") and nome.replace("_", "") in f.lower().replace("_", ""):
            return bpy.data.images.load(os.path.join(texturas, f), check_existing=True)
    return None


def metal_de(nome):
    for chave, v in METAL.items():
        if chave in nome:
            return v
    return METAL["madeira"] if ("madeira" in nome or nome.startswith("cabo")) else METAL["arma"]


def metal_gasto(arv, bsdf, cor, rugoso):
    """Metal de verdade, gasto: brilho desigual, riscos, sujeira, fendas escuras e quinas polidas (tudo procedural; o
    Cycles assa no atlas). Escalas pensadas para o atlas de 512×256 (detalhe menor que ~2 px some)."""
    n = arv.nodes
    lk = arv.links.new
    coord = n.new("ShaderNodeTexCoord")
    # brilho desigual: trechos foscos e polidos
    ruido = n.new("ShaderNodeTexNoise")
    ruido.inputs["Scale"].default_value, ruido.inputs["Detail"].default_value = 6.0, 8.0
    lk(coord.outputs["Object"], ruido.inputs["Vector"])
    rug = n.new("ShaderNodeMapRange")
    rug.inputs["To Min"].default_value, rug.inputs["To Max"].default_value = rugoso - 0.12, rugoso + 0.35
    lk(ruido.outputs["Fac"], rug.inputs["Value"])
    # riscos: ruído esticado num eixo vira linhas finas
    mapa = n.new("ShaderNodeMapping")
    mapa.inputs["Scale"].default_value = (2.0, 2.0, 60.0)
    mapa.inputs["Rotation"].default_value = (0.3, 0.6, 0.0)
    lk(coord.outputs["Object"], mapa.inputs["Vector"])
    risco = n.new("ShaderNodeTexNoise")
    risco.inputs["Scale"].default_value, risco.inputs["Detail"].default_value = 3.0, 2.0
    lk(mapa.outputs["Vector"], risco.inputs["Vector"])
    linhas = n.new("ShaderNodeMapRange")
    linhas.inputs["From Min"].default_value, linhas.inputs["From Max"].default_value = 0.62, 0.70
    lk(risco.outputs["Fac"], linhas.inputs["Value"])
    rug_final = n.new("ShaderNodeMath")
    rug_final.operation = "SUBTRACT"
    lk(rug.outputs["Result"], rug_final.inputs[0])
    lk(linhas.outputs["Result"], rug_final.inputs[1])
    rug_final.use_clamp = True
    lk(rug_final.outputs["Value"], bsdf.inputs["Roughness"])
    # sujeira em manchas grandes + fendas (oclusão) escurecem; quinas (pointiness) clareiam
    suja = n.new("ShaderNodeTexNoise")
    suja.inputs["Scale"].default_value, suja.inputs["Detail"].default_value = 2.5, 6.0
    lk(coord.outputs["Object"], suja.inputs["Vector"])
    manchas = n.new("ShaderNodeMapRange")
    manchas.inputs["From Min"].default_value, manchas.inputs["From Max"].default_value = 0.4, 0.65
    manchas.inputs["To Min"].default_value, manchas.inputs["To Max"].default_value = 0.45, 1.0
    lk(suja.outputs["Fac"], manchas.inputs["Value"])
    ao = n.new("ShaderNodeAmbientOcclusion")
    ao.inputs["Distance"].default_value = 0.08
    geo = n.new("ShaderNodeNewGeometry")
    quina = n.new("ShaderNodeMapRange")
    quina.inputs["From Min"].default_value, quina.inputs["From Max"].default_value = 0.5, 0.56
    quina.inputs["To Min"].default_value, quina.inputs["To Max"].default_value = 1.0, 1.6
    lk(geo.outputs["Pointiness"], quina.inputs["Value"])
    base = n.new("ShaderNodeRGB")
    base.outputs[0].default_value = (*cor, 1.0)
    m1 = n.new("ShaderNodeMix")
    m1.data_type, m1.blend_type = "RGBA", "MULTIPLY"
    m1.inputs["Factor"].default_value = 1.0
    lk(base.outputs[0], m1.inputs["A"])
    lk(manchas.outputs["Result"], m1.inputs["B"])
    m2 = n.new("ShaderNodeMix")
    m2.data_type, m2.blend_type = "RGBA", "MULTIPLY"
    m2.inputs["Factor"].default_value = 1.0
    lk(m1.outputs["Result"], m2.inputs["A"])
    lk(ao.outputs["AO"], m2.inputs["B"])
    m3 = n.new("ShaderNodeMix")
    m3.data_type, m3.blend_type = "RGBA", "MULTIPLY"
    m3.inputs["Factor"].default_value = 1.0
    lk(m2.outputs["Result"], m3.inputs["A"])
    lk(quina.outputs["Result"], m3.inputs["B"])
    lk(m3.outputs["Result"], bsdf.inputs["Base Color"])


def pintar(o, texturas):
    """Material único: as texturas de cor, metal e rugosidade, ou a cor e o metal provisórios."""
    nome = material_de(o)
    img = textura(texturas, nome, "basecolor")
    mat = bpy.data.materials.new(f"k_{nome}")
    mat.use_nodes = True
    arv = mat.node_tree
    bsdf = arv.nodes["Principled BSDF"]
    metal, rugoso = metal_de(nome)
    bsdf.inputs["Metallic"].default_value = metal
    bsdf.inputs["Roughness"].default_value = rugoso
    for tipo, entrada in (("metallic", "Metallic"), ("roughness", "Roughness")):
        if im := textura(texturas, nome, tipo):
            im.colorspace_settings.name = "Non-Color"
            t = arv.nodes.new("ShaderNodeTexImage")
            t.image = im
            arv.links.new(t.outputs["Color"], bsdf.inputs[entrada])
    if img:
        t = arv.nodes.new("ShaderNodeTexImage")
        t.image = img
        arv.links.new(t.outputs["Color"], bsdf.inputs["Base Color"])
    else:
        c = cor_provisoria(o)
        bsdf.inputs["Base Color"].default_value = (*c, 1.0)
        mat.diffuse_color = (*c, 1.0)  # a cor que a prévia (Workbench) mostra
        if metal >= 0.9 and not textura(texturas, nome, "roughness"):
            metal_gasto(arv, bsdf, c, rugoso)
    o.data.materials.clear()
    o.data.materials.append(mat)
    return img is not None


def peca(tipo, centro, tamanho, arredondar=0.5, nivel=2):
    """Bloco arredondado (cubo + subdivisão + puxado para esfera) ou esfera, já com as transformações aplicadas."""
    if tipo == "esfera":
        bpy.ops.mesh.primitive_uv_sphere_add(segments=10, ring_count=6, radius=0.5, location=centro)
    else:
        bpy.ops.mesh.primitive_cube_add(size=1.0, location=centro)
    o = bpy.context.active_object
    o.scale = tamanho
    if tipo != "esfera":
        sub = o.modifiers.new("sub", "SUBSURF")
        sub.levels = nivel
        cast = o.modifiers.new("cast", "CAST")
        cast.factor = arredondar
        for m in list(o.modifiers):
            bpy.ops.object.modifier_apply(modifier=m.name)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)  # a origem no 0, como as outras partes
    return o


# Esqueleto do Homem de Terno (PLANO_KLEBER.md K3, em unidades do jogo: Y negativo para cima, frente em −Z, 873 de
# altura). No Blender: (x, y, z) = (x_jogo, z_jogo, −y_jogo) × ALTURA/873; a esquerda do personagem é +X e ele olha −Y.
OSSOS_JOGO = {"l_hand": (314.0, -728.4, 7.1), "l_hand_end": (361.3, -726.9, 7.0),
              "r_hand": (-314.2, -728.3, 6.9), "r_hand_end": (-361.6, -724.6, 8.2)}
ALTURA_JOGO = 873.0


OMBRO_JOGO = 725.9  # altura do ombro (l_shoulder) no esqueleto do Homem de Terno
DESCE_BRACO = 0.0  # metros que os braços descem (main mede pelos olhos do modelo)


def osso(nome):
    """Posição do osso no Blender; os da mão já com os braços abaixados para os ombros do Kleber."""
    x, y, z = OSSOS_JOGO[nome]
    k = ALTURA / ALTURA_JOGO
    return mathutils.Vector((x * k, z * k, -y * k - DESCE_BRACO))


def punho(o, lado):
    """Punho fechado no osso da mão do corpo do jogo (pedido do usuário, 14/12: "pra dar soco", "perfeitos pra usar os
    golpes do Kung Lao"). Montado na direção do osso, como na pose em T do esqueleto: os nós dos dedos apontam para onde
    o osso aponta (mão → ponta da mão, para fora), a palma para baixo e o polegar para a frente (−Y). Assim, quando o
    golpe leva o braço para a frente, quem bate primeiro são os nós. lado = +1 na mão esquerda, −1 na direita."""
    mat = o.data.materials[0] if o.data.materials else None
    nome = o.name
    bpy.data.objects.remove(o, do_unlink=True)
    p = osso("l_hand" if lado > 0 else "r_hand")
    fim = osso("l_hand_end" if lado > 0 else "r_hand_end")
    d = (fim - p).normalized()  # para onde os nós apontam
    t = TAMANHO_PUNHO  # metros
    cima, frente = mathutils.Vector((0, 0, 1)), mathutils.Vector((0, -1, 0))

    def em(a, f, c):  # ponto no sistema do punho: a ao longo do osso, f para a frente, c para cima
        return p + d * (a * t) + frente * (f * t) + cima * (c * t)

    def tam(a, f, c):  # tamanho nos eixos do mundo (o osso da pose em T fica em X)
        return (a * t, f * t, c * t)

    # estilo luva, sem dedos marcados (como as mãos do modelo; usuário, 14/12): um volume liso e um polegar suave
    pecas = [peca("bloco", em(0.12, 0.0, 0.0), tam(0.95, 0.85, 0.75), 0.55, 3)]
    # sem polegar (usuário, 14/12: "pode tirar o polegar"): só o volume liso
    bpy.ops.object.select_all(action="DESELECT")
    for pc in pecas:
        pc.select_set(True)
    bpy.context.view_layer.objects.active = pecas[0]
    bpy.ops.object.join()
    novo = bpy.context.view_layer.objects.active
    novo.name = novo.data.name = nome
    novo.data.materials.clear()
    if mat:
        novo.data.materials.append(mat)
    return novo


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


def contraste(img, k):
    """Contraste em volta do cinza médio, nos pixels do atlas (o que o jogo mostra)."""
    px = list(img.pixels)
    for i in range(0, len(px), 4):
        for c in range(3):
            px[i + c] = min(1.0, max(0.0, (px[i + c] - 0.5) * k + 0.5))
    img.pixels = px
    img.save()


def iluminar():
    """Céu em degradê (claro em cima, escuro embaixo) para o metal ter o que refletir, e um sol de cima e da frente."""
    mundo = bpy.data.worlds.new("ceu")
    bpy.context.scene.world = mundo
    mundo.use_nodes = True
    arv = mundo.node_tree
    coord = arv.nodes.new("ShaderNodeTexCoord")
    sep = arv.nodes.new("ShaderNodeSeparateXYZ")
    rampa = arv.nodes.new("ShaderNodeValToRGB")
    rampa.color_ramp.elements[0].position, rampa.color_ramp.elements[0].color = 0.45, (0.02, 0.02, 0.02, 1)
    rampa.color_ramp.elements[1].position, rampa.color_ramp.elements[1].color = 0.62, (1.0, 0.96, 0.88, 1)
    mapa = arv.nodes.new("ShaderNodeMapRange")
    mapa.inputs["From Min"].default_value, mapa.inputs["From Max"].default_value = -1.0, 1.0
    arv.links.new(coord.outputs["Generated"], sep.inputs[0])
    arv.links.new(sep.outputs["Z"], mapa.inputs["Value"])
    arv.links.new(mapa.outputs["Result"], rampa.inputs["Fac"])
    arv.links.new(rampa.outputs["Color"], arv.nodes["Background"].inputs["Color"])
    arv.nodes["Background"].inputs["Strength"].default_value = 0.9
    sol = bpy.data.objects.new("sol_luz", bpy.data.lights.new("sol_luz", "SUN"))
    sol.data.energy = 4.5
    sol.rotation_euler = (math.radians(50), 0, math.radians(20))
    bpy.context.scene.collection.objects.link(sol)


def assar(partes, saida):
    """UVs das partes juntos num atlas e o Cycles assa luz + metal + reflexo nele (o que o PS2 mostra)."""
    cena = bpy.context.scene
    bpy.ops.object.select_all(action="DESELECT")
    for o in partes:
        o.select_set(True)
        o.data.uv_layers.new(name="atlas")
        o.data.uv_layers.active = o.data.uv_layers["atlas"]
    bpy.context.view_layer.objects.active = partes[0]
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.03)
    bpy.ops.uv.pack_islands(margin=0.02)  # com menos, a cor das mãos e dos olhos vazava em pontinhos no corpo
    bpy.ops.object.mode_set(mode="OBJECT")
    img = bpy.data.images.new("kleber_atlas", *ATLAS)
    for o in partes:
        for mat in o.data.materials:
            arv = mat.node_tree
            no = arv.nodes.new("ShaderNodeTexImage")
            no.image = img
            uv = arv.nodes.new("ShaderNodeUVMap")
            uv.uv_map = "atlas"
            arv.links.new(uv.outputs["UV"], no.inputs["Vector"])
            arv.nodes.active = no
    cena.render.engine = "CYCLES"
    cena.cycles.device = "CPU"
    cena.cycles.samples = 64
    cena.render.bake.margin = 6
    bpy.ops.object.bake(type="COMBINED")
    caminho = f"{saida}_atlas.png"
    img.filepath_raw = caminho
    img.file_format = "PNG"
    img.save()
    contraste(img, CONTRASTE)
    # material final de cada parte: só o atlas assado (sem luz: o jogo acende do jeito dele)
    for o in partes:
        final = bpy.data.materials.new(f"atlas_{o.name}")
        final.use_nodes = True
        arv = final.node_tree
        bsdf = arv.nodes["Principled BSDF"]
        t = arv.nodes.new("ShaderNodeTexImage")
        t.image = img
        uv = arv.nodes.new("ShaderNodeUVMap")
        uv.uv_map = "atlas"
        arv.links.new(uv.outputs["UV"], t.inputs["Vector"])
        arv.links.new(t.outputs["Color"], bsdf.inputs["Base Color"])
        bsdf.inputs["Roughness"].default_value = 1.0
        o.data.materials.clear()
        o.data.materials.append(final)
        for k in [u.name for u in o.data.uv_layers if u.name != "atlas"]:
            o.data.uv_layers.remove(o.data.uv_layers[k])
    return caminho


def previa(saida):
    cena = bpy.context.scene
    cena.render.engine = "BLENDER_WORKBENCH"
    cena.display.shading.color_type = "TEXTURE"
    cena.display.shading.light = "FLAT"  # o atlas já tem a luz assada
    cena.render.resolution_x, cena.render.resolution_y = 720, 640  # largo: os punhos ficam a ~0,65 m de cada lado
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    cena.collection.objects.link(cam)
    cena.camera = cam
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = ALTURA * 1.6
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
    # ombros do Kleber na altura dos olhos (usuário, 14/12: "os ombros dele são embaixo, ao lado dos olhos"): os braços do
    # esqueleto descem até lá; o conversor (K4) grava a corrente do braço com essa diferença no esqueleto do modelo.
    global DESCE_BRACO
    zs = [(o.matrix_world @ v.co).z for o in malhas for v in o.data.vertices]
    olhos = [(o.matrix_world @ v.co).z for o in malhas if material_de(o) == "olhos" for v in o.data.vertices]
    if olhos:
        frac = (sum(olhos) / len(olhos) - min(zs)) / (max(zs) - min(zs))
        DESCE_BRACO = OMBRO_JOGO / ALTURA_JOGO * ALTURA - frac * ALTURA
        print(f"[kleber] olhos a {frac * ALTURA:.2f} m: os braços descem {DESCE_BRACO:.2f} m "
              f"({DESCE_BRACO / ALTURA * ALTURA_JOGO:.0f} unidades do jogo)")
    grupos = classificar(malhas)
    com_textura = sum(pintar(o, texturas) for o in malhas)
    if not COM_ARMA:
        for o in grupos.pop("arma"):
            bpy.data.objects.remove(o, do_unlink=True)
    partes = []
    for nome, objs in grupos.items():
        if objs:
            partes.append(juntar(nome, objs))
    s = escalar(partes)
    if PUNHO:  # punhos no osso da mão, já na escala final
        partes = [punho(o, 1 if o.name == "mao_e" else -1) if o.name in ("mao_e", "mao_d") else o for o in partes]
    for o in partes:
        antes = triangulos(o)
        depois = reduzir(o, COTAS[o.name] * TOTAL / 5000) if TOTAL else triangulos(o)
        print(f"[kleber] {o.name}: {antes} -> {depois} triângulos")
    print(f"[kleber] escala x{s:.2f} para {ALTURA} m; total {sum(triangulos(o) for o in partes)} triângulos; "
          f"peças com textura: {com_textura} de {len(malhas)}{' (cores provisórias)' if not com_textura else ''}")
    iluminar()
    print(f"[kleber] atlas assado: {assar(partes, os.path.splitext(saida)[0])}")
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
