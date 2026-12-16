"""Prepara um modelo 3D para o jogo no Blender, sem tela, a partir de uma configuração JSON (GUIA_PERSONAGEM_NOVO.md §2).

uso: blender -b --python scripts/preparar_blender.py -- <modelo.fbx|.obj|.glb> <saida.glb> <config.json>

Saída: <saida>.glb (uma malha por osso do jogo, em metros, de pé, frente para −Y, pés em z = 0), <saida>_atlas.png
(512×256, cores assadas) e <saida>_frente.png / <saida>_lado.png (prévias). Depois: scripts/lutador_novo.py.

Configuração (ex.: scripts/personagens/seu_siriguejo.json):
  "altura": 1.80                  altura total em metros (o conversor põe 1,80 m = a altura de um lutador do jogo)
  "partes": {"Body": "pelvis", "Left_hand": "l_hand", ...}
                                  malha do modelo -> osso do jogo (nomes do esqueleto do Liu Kang: pelvis, chest, head,
                                  l_bicep, l_forearm, l_hand, l_foot...; "-" tira a malha). Malha sem entrada vai no pelvis.
  "cores": {"01": [0.8, 0.1, 0.1], ...}
                                  começo do nome do material -> cor (quando as texturas do modelo não vieram)
  "pupila": {"materiais": ["09"], "cor": [0, 0, 0], "limite": 0.8}
                                  opcional: pinta a parte desses materiais virada para a frente (olho sem a textura da pupila)
  "triangulos": 2800              total depois de reduzir (o que cabe no corpo: ~2.900 no Liu Kang)
  "pele": true                    opcional: o modelo inteiro numa malha "pele", com pesos automáticos no conversor (modelo
                                  em pose T, braços abertos; Po, Caranguejo, Formiga). Sem "partes".
  "remover": ["Cylinder"]          opcional: objetos do arquivo que não são do personagem
  "texturas": {"Chicken": "textures/UV-Texture.png"}   opcional: imagem para o material (relativa ao modelo)
  "cabeca": {"fracao": 0.13, "triangulos": 1200, "uv_escala": 2.0}   opcional: a cabeça (o topo, fração da altura)
                                  fica com N triângulos (o corpo com o resto) e ganha pedaços maiores no atlas
  "uv_pedacos": [89, 0.006]       opcional: recorte do atlas (ângulo maior = pedaços maiores, margem); mais resolução
  "girar": 90                     opcional: gira o modelo em volta do eixo vertical (graus), se veio de lado
  "assar_do_original": true       opcional: a cor do atlas vem da malha antes da redução (modelo muito pesado)
  "protege": ["eyes"]             opcional: materiais que a redução de triângulos não mexe
  "regioes": {"body": [0, 0, 0.75, 1], ...}   opcional: mantém os UVs originais, cada material numa região do atlas
                                  (x, y, largura, altura em frações); sem isso os UVs são recortados de novo
  Material com a textura que veio fica com ela; os outros, a cor de "cores" ou a que o material já tem.
"""
import json
import math
import os
import sys

import bpy
import mathutils

ATLAS = (512, 256)


def importar(caminho, remover=()):
    ext = os.path.splitext(caminho)[1].lower()
    if ext == ".blend":  # arquivo do próprio Blender (Galinha, 15/12): abre direto, câmera/luzes saem abaixo
        bpy.ops.wm.open_mainfile(filepath=caminho)
    else:
        bpy.ops.wm.read_factory_settings(use_empty=True)
    if ext == ".blend":
        pass
    elif ext == ".fbx":
        bpy.ops.import_scene.fbx(filepath=caminho)
    elif ext == ".obj":
        bpy.ops.wm.obj_import(filepath=caminho)
    else:
        bpy.ops.import_scene.gltf(filepath=caminho)
    # sem animação: o FBX do Seu Siriguejo traz uma ("Take 001") com posição/rotação/escala das peças, e o exportador do
    # glTF a avaliava de novo por cima das transformações aplicadas (as peças saíam em lugares absurdos)
    for o in bpy.data.objects:
        o.animation_data_clear()
        # shape keys (expressões da Formiga) impedem aplicar modificadores; o jogo não usa: fica a forma básica
        if o.type == "MESH" and o.data.shape_keys:
            o.shape_key_clear()
    # sem hierarquia: no FBX há peças filhas de outras peças (e de vazios/esqueleto); cada uma fica com a posição do mundo
    for o in list(bpy.data.objects):
        mw = o.matrix_world.copy()
        o.parent = None
        o.matrix_world = mw
    for o in [o for o in bpy.data.objects if o.type != "MESH"]:  # esqueleto e vazios não servem (rígido por osso)
        bpy.data.objects.remove(o, do_unlink=True)
    for o in [o for o in bpy.data.objects if o.name in remover]:  # "remover": peças que não são do personagem
        bpy.data.objects.remove(o, do_unlink=True)
    malhas = [o for o in bpy.data.objects if o.type == "MESH"]
    for o in malhas:
        o.modifiers.clear()
    bpy.ops.object.select_all(action="DESELECT")
    for o in malhas:
        o.select_set(True)
    bpy.context.view_layer.objects.active = malhas[0]
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    # solda os vértices na mesma posição: o importador separa a malha nas costuras da textura (o UV fica por canto de
    # triângulo, então a costura continua), e a redução simplificava cada lado de um jeito e abria buracos em todas as
    # costuras: dava para ver através dos braços na corrida (Lagando, 15/12; Po, 18 e Formiga também tinham)
    import bmesh
    for o in malhas:
        bm = bmesh.new()
        bm.from_mesh(o.data)
        tam = max(o.dimensions) or 1.0
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5 * tam)
        bm.to_mesh(o.data)
        bm.free()
        o.data.update()
    return malhas


def ligar_texturas(malhas, texturas, pasta):
    """"texturas" {prefixo do material: imagem (relativa ao arquivo do modelo)}: a imagem vira a cor do material (o
    .blend da Galinha traz a textura ao lado, mas o material não a usa)."""
    for m in {m for o in malhas for m in o.data.materials if m}:
        img = next((c for k, c in texturas.items() if m.name.startswith(k)), None)
        if not img:
            continue
        # material refeito do zero: o da Galinha tinha duas saídas, e a ativa era um difuso de cor lisa (a textura ficava
        # de fora do atlas)
        m.use_nodes = True
        arv = m.node_tree
        arv.nodes.clear()
        b = arv.nodes.new("ShaderNodeBsdfPrincipled")
        arv.links.new(b.outputs[0], arv.nodes.new("ShaderNodeOutputMaterial").inputs["Surface"])
        t = arv.nodes.new("ShaderNodeTexImage")
        t.image = bpy.data.images.load(os.path.join(pasta, img))
        arv.links.new(t.outputs["Color"], b.inputs["Base Color"])


def pintar(malhas, cores, pupila):
    """Cada material com a cor da configuração (o modelo pode pedir texturas que não vieram)."""
    # malha sem material (cílios da Formiga) ou espaço vazio: material "sem_material" (cor em "cores", ou cinza escuro)
    vazio = None
    for o in malhas:
        if not o.data.materials or any(m is None for m in o.data.materials):
            if vazio is None:
                vazio = bpy.data.materials.new("sem_material")
                vazio.use_nodes = True
                b = next(n for n in vazio.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
                b.inputs["Base Color"].default_value = (0.05, 0.05, 0.05, 1)
            if not o.data.materials:
                o.data.materials.append(vazio)
            for k, m in enumerate(o.data.materials):
                if m is None:
                    o.data.materials[k] = vazio
    for m in {m for o in malhas for m in o.data.materials if m}:
        cor = next((c for k, c in cores.items() if m.name.startswith(k)), None)
        # material com textura que veio (embutida no GLB/FBX ou ao lado do arquivo): fica como está, o atlas assa a textura
        if cor is None and m.use_nodes and any(n.type == "TEX_IMAGE" and n.image and (n.image.packed_file or n.image.has_data or
                                                os.path.exists(bpy.path.abspath(n.image.filepath))) for n in m.node_tree.nodes):
            continue
        if cor is None and m.use_nodes:  # sem textura e sem cor na configuração: a cor que o material já tem
            b = next((n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED"), None)
            if b:
                cor = list(b.inputs["Base Color"].default_value[:3])
        if cor is None:
            print(f"[preparar] material {m.name} sem cor na configuração: fica cinza")
            cor = [0.6, 0.6, 0.6]
        m.use_nodes = True
        arv = m.node_tree
        arv.nodes.clear()
        saida = arv.nodes.new("ShaderNodeOutputMaterial")
        bsdf = arv.nodes.new("ShaderNodeBsdfPrincipled")
        arv.links.new(bsdf.outputs["BSDF"], saida.inputs["Surface"])
        bsdf.inputs["Base Color"].default_value = (*cor, 1)
        if pupila and any(m.name.startswith(k) for k in pupila["materiais"]):
            # a parte virada para a frente (−Y) fica com a cor da pupila
            geo = arv.nodes.new("ShaderNodeNewGeometry")
            prod = arv.nodes.new("ShaderNodeVectorMath")
            prod.operation = "DOT_PRODUCT"
            prod.inputs[1].default_value = (0, -1, 0)
            maior = arv.nodes.new("ShaderNodeMath")
            maior.operation = "GREATER_THAN"
            maior.inputs[1].default_value = pupila.get("limite", 0.8)
            mix = arv.nodes.new("ShaderNodeMix")
            mix.data_type = "RGBA"
            mix.inputs[6].default_value = (*cor, 1)
            mix.inputs[7].default_value = (*pupila["cor"], 1)
            arv.links.new(geo.outputs["Normal"], prod.inputs[0])
            arv.links.new(prod.outputs["Value"], maior.inputs[0])
            arv.links.new(maior.outputs["Value"], mix.inputs[0])
            arv.links.new(mix.outputs[2], bsdf.inputs["Base Color"])
        m.diffuse_color = (*cor, 1)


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


def escalar(partes, altura):
    """Pés em z = 0, centro em x/y = 0 e a altura total pedida."""
    vs = [o.matrix_world @ v.co for o in partes for v in o.data.vertices]
    zmin, zmax = min(v.z for v in vs), max(v.z for v in vs)
    cx = (min(v.x for v in vs) + max(v.x for v in vs)) / 2
    cy = (min(v.y for v in vs) + max(v.y for v in vs)) / 2
    s = altura / max(1e-9, zmax - zmin)
    for o in partes:
        o.location = (-cx * s, -cy * s, -zmin * s)
        o.scale = (s, s, s)
    bpy.ops.object.select_all(action="DESELECT")
    for o in partes:
        o.select_set(True)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)


def deformar(partes, cfg):
    """Mudanças de forma da configuração, em coordenadas relativas ao modelo já escalado (xn = x / meia largura, zn =
    z / altura). Caranguejo (15/12): "alargar_tronco" {z_min, x0, fator, fundo}: acima de z_min, |xn| < x0 alarga por
    fator (e fundo na profundidade) e o que está além (braços) anda para fora junto; "aumentar_pontas" {x0, fator}: o que
    passa de |xn| = x0 (garras) cresce em volta da base; "pernas_laterais" {pares, cor}: patinhas finas dobradas dos
    lados do casco até o chão."""
    alarga, pontas, pernas = cfg.get("alargar_tronco"), cfg.get("aumentar_pontas"), cfg.get("pernas_laterais")
    if not (alarga or pontas or pernas):
        return
    vs = [v.co for o in partes for v in o.data.vertices]
    meia = max(abs(v.x) for v in vs)
    altura = max(v.z for v in vs)
    if pontas:  # antes de alargar: a base da garra no lugar original
        x0 = pontas["x0"] * meia
        for o in partes:
            base = {}
            for lado in (1, -1):
                sel = [v.co for v in o.data.vertices if lado * v.co.x > x0]
                if sel:
                    base[lado] = (x0 * lado, sum(c.y for c in sel) / len(sel), sum(c.z for c in sel) / len(sel))
            for v in o.data.vertices:
                lado = 1 if v.co.x > 0 else -1
                if lado * v.co.x > x0 and lado in base:
                    bx, by, bz = base[lado]
                    v.co.x = bx + (v.co.x - bx) * pontas["fator"]
                    v.co.y = by + (v.co.y - by) * pontas["fator"]
                    v.co.z = bz + (v.co.z - bz) * pontas["fator"]
    casco = None
    if alarga:
        x0, f, fundo, zmin = alarga["x0"] * meia, alarga["fator"], alarga.get("fundo", 1.0), alarga["z_min"] * altura
        zs = [v.co.z for o in partes for v in o.data.vertices if v.co.z > zmin and abs(v.co.x) < x0]
        casco = (x0 * f, min(zs), max(zs)) if zs else None
        for o in partes:
            for v in o.data.vertices:
                if v.co.z <= zmin:
                    continue
                # transição suave de 8% da altura acima de z_min, para o tronco não descolar das pernas
                t = min(1.0, (v.co.z - zmin) / (0.08 * altura))
                ax = abs(v.co.x)
                nx = ax * f if ax <= x0 else ax + x0 * (f - 1)
                v.co.x = (1 if v.co.x > 0 else -1) * (ax + (nx - ax) * t)
                if ax <= x0:
                    v.co.y *= 1 + (fundo - 1) * t
    if pernas and casco:
        import bmesh
        from mathutils import Vector
        mat = bpy.data.materials.new("pernas_laterais")
        mat.use_nodes = True
        b = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        b.inputs["Base Color"].default_value = (*pernas.get("cor", [0.5, 0.06, 0.03]), 1)
        bm = bmesh.new()
        borda, zb, zt = casco
        raio = pernas.get("grossura", 0.035) * altura
        n = pernas.get("pares", 3)
        def segmento(a, c, r1, r2):
            d = c - a
            m = bmesh.ops.create_cone(bm, cap_ends=True, segments=6, radius1=r1, radius2=r2, depth=d.length)
            rot = d.to_track_quat("Z", "Y").to_matrix().to_4x4()
            bmesh.ops.transform(bm, matrix=rot, verts=m["verts"])
            bmesh.ops.translate(bm, vec=(a + c) / 2, verts=m["verts"])
        for k in range(n):
            y = (k - (n - 1) / 2) * 0.09 * altura
            for lado in (1, -1):
                ombro = Vector((lado * borda * 0.85, y, zb + 0.25 * (zt - zb)))
                joelho = Vector((lado * (borda + 0.16 * altura), y * 1.3, zb + 0.05 * altura))
                pe = Vector((lado * (borda + 0.22 * altura), y * 1.5, 0.12 * altura))
                segmento(ombro, joelho, raio, raio * 0.8)
                segmento(joelho, pe, raio * 0.8, raio * 0.25)
        me = bpy.data.meshes.new("pernas_laterais")
        bm.to_mesh(me)
        bm.free()
        ob = bpy.data.objects.new("pernas_laterais", me)
        bpy.context.scene.collection.objects.link(ob)
        me.materials.append(mat)
        alvo = partes[0]
        bpy.ops.object.select_all(action="DESELECT")
        ob.select_set(True)
        alvo.select_set(True)
        bpy.context.view_layer.objects.active = alvo
        bpy.ops.object.join()
    print("[preparar] forma ajustada:", ", ".join(k for k in ("alargar_tronco", "aumentar_pontas", "pernas_laterais") if cfg.get(k)))


CABECA = None  # "cabeca": {"fracao": 0.13, "triangulos": 1200, "uv_escala": 2.0}; ver reduzir e assar


_TOPO = {}


def na_cabeca(o, pol):
    """O polígono está todo na cabeça (acima de CABECA["fracao"] da altura, a partir do topo)? O topo é guardado por
    malha: calcular de novo a cada polígono travava (63 mil polígonos × 35 mil vértices no Lagando)."""
    chave = (o.name, len(o.data.vertices))
    if chave not in _TOPO:
        _TOPO[chave] = max(v.co.z for v in o.data.vertices)
    topo = _TOPO[chave]
    return min(o.data.vertices[i].co.z for i in pol.vertices) > topo - CABECA["fracao"] * topo


def reduzir(partes, total, protege=()):
    """protege: prefixos de material que o Decimate não mexe (olhos do Po saíam espetados). Com "cabeca"
    {"fracao", "triangulos"}: duas passadas, o corpo reduz com a cabeça protegida e depois só a cabeça reduz até os
    triângulos dela (no Lagando o rosto ficava com 341 de 3.000 triângulos e a boca e a barba quebravam, 15/12)."""
    agora = sum(triangulos(o) for o in partes)
    if not total or agora <= total:
        return
    for o in partes:
        grupos = {}
        if CABECA:
            topo = max(v.co.z for v in o.data.vertices)
            g = o.vertex_groups.new(name="cabeca")
            g.add([v.index for v in o.data.vertices if v.co.z > topo - CABECA["fracao"] * topo], 1.0, "REPLACE")
        if protege:
            mats = {k for k, m in enumerate(o.data.materials) if m and any(m.name.startswith(p) for p in protege)}
            vs = {v for pol in o.data.polygons if pol.material_index in mats for v in pol.vertices}
            if vs:
                g = o.vertex_groups.new(name="protege")
                g.add(list(vs), 1.0, "REPLACE")
        bpy.context.view_layer.objects.active = o
        def passada(razao, grupo=None, inverte=False):
            mod = o.modifiers.new("reduzir", "DECIMATE")
            mod.ratio = max(0.0001, min(1.0, razao))
            if grupo:
                mod.vertex_group = grupo
                mod.invert_vertex_group = inverte
            bpy.ops.object.modifier_apply(modifier=mod.name)
        alvo = total * triangulos(o) / agora
        if CABECA:
            cab = sum(1 for pol in o.data.polygons if na_cabeca(o, pol))
            alvo_cab = min(CABECA.get("triangulos", 1000), cab)
            corpo = triangulos(o) - cab
            # 1ª: o corpo vai até (alvo - cabeça) com a cabeça parada; 2ª: só a cabeça vai até o alvo dela
            passada((max(alvo - alvo_cab, 100) + cab) / triangulos(o), "cabeca", True)
            passada(alvo / triangulos(o), "cabeca", False)
            print(f"[preparar] cabeça: {cab} -> {sum(1 for pol in o.data.polygons if na_cabeca(o, pol))} triângulos")
        else:
            passada(alvo / triangulos(o), "protege" if protege else None, bool(protege))

UV_PEDACOS = (66.0, 0.03)  # "uv_pedacos": ângulo e margem do recorte do atlas (ver assar)


def assar(partes, saida, regioes=None, alta=None):
    """UVs de todas as partes num atlas só, e a cor (sem luz: o jogo acende do jeito dele) assada nele.
    regioes {prefixo do material: [x, y, largura, altura] em frações do atlas}: em vez de recortar os UVs de novo, os UVs
    originais de cada material vão inteiros para a região dele (textura como o autor pintou; Po, 15/12)."""
    cena = bpy.context.scene
    bpy.ops.object.select_all(action="DESELECT")
    for o in partes:
        o.select_set(True)
        orig = o.data.uv_layers.active
        o.data.uv_layers.new(name="atlas")
        if regioes and orig:
            src, dst = orig.data, o.data.uv_layers["atlas"].data
            for pol in o.data.polygons:
                nome = o.data.materials[pol.material_index].name
                x, y, w, h = next((r for k, r in regioes.items() if nome.startswith(k)), (0, 0, 1, 1))
                for i in pol.loop_indices:
                    u, v = src[i].uv
                    dst[i].uv = (x + min(max(u, 0.0), 1.0) * w, y + min(max(v, 0.0), 1.0) * h)
        o.data.uv_layers.active = o.data.uv_layers["atlas"]
    if not regioes:
        bpy.context.view_layer.objects.active = partes[0]
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        # "uv_pedacos": ângulo do recorte (maior = pedaços maiores) e margem; com o padrão (66°) um modelo reduzido
        # de 63 mil triângulos virava centenas de losangos e a estampa da camiseta borrava (Lagando, 15/12)
        angulo, margem = UV_PEDACOS
        bpy.ops.uv.smart_project(angle_limit=math.radians(angulo), island_margin=margem)
        if CABECA and CABECA.get("uv_escala", 1.0) != 1.0:
            # o rosto ganha mais pixels: os pedaços da cabeça crescem antes de empacotar (o empacotador reposiciona)
            bpy.ops.object.mode_set(mode="OBJECT")
            for o in partes:
                uvs = o.data.uv_layers["atlas"].data
                laços = [i for pol in o.data.polygons if na_cabeca(o, pol) for i in pol.loop_indices]
                if laços:
                    cx = sum(uvs[i].uv[0] for i in laços) / len(laços)
                    cy = sum(uvs[i].uv[1] for i in laços) / len(laços)
                    f = CABECA["uv_escala"]
                    for i in laços:
                        u, v = uvs[i].uv
                        uvs[i].uv = (cx + (u - cx) * f, cy + (v - cy) * f)
            bpy.ops.object.mode_set(mode="EDIT")
            bpy.ops.mesh.select_all(action="SELECT")
        bpy.ops.uv.pack_islands(margin=margem * 0.6, rotate=True)
        bpy.ops.object.mode_set(mode="OBJECT")
    img = bpy.data.images.new("atlas", *ATLAS)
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
    cena.cycles.samples = 4
    cena.render.bake.margin = 6
    cena.render.bake.use_pass_direct = cena.render.bake.use_pass_indirect = False
    cena.render.bake.use_pass_color = True
    if alta:
        # "assar_do_original": a cor vem da malha original (antes da redução), raio a raio, para a reduzida com UVs
        # novos; reduzir 960 mil triângulos para 2 mil deixava os UVs da textura espalhados (18, 15/12)
        bpy.ops.object.select_all(action="DESELECT")
        for o in alta + partes:
            o.select_set(True)
        bpy.context.view_layer.objects.active = partes[0]
        h = max(o.dimensions.z for o in partes)
        cena.render.bake.use_selected_to_active = True
        cena.render.bake.cage_extrusion = 0.02 * h
        cena.render.bake.max_ray_distance = 0.06 * h
    bpy.ops.object.bake(type="DIFFUSE")
    cena.render.bake.use_selected_to_active = False
    for o in alta or ():
        bpy.data.objects.remove(o, do_unlink=True)
    caminho = f"{saida}_atlas.png"
    img.filepath_raw = caminho
    img.file_format = "PNG"
    img.save()
    for o in partes:  # material final: só o atlas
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


def previa(saida, altura):
    cena = bpy.context.scene
    cena.render.engine = "BLENDER_WORKBENCH"
    cena.display.shading.color_type = "TEXTURE"
    cena.display.shading.light = "STUDIO"
    cena.render.resolution_x, cena.render.resolution_y = 800, 640
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    cena.collection.objects.link(cam)
    cena.camera = cam
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = altura * 1.9
    for nome, pos, rot in (("frente", (0, -5, altura / 2), (math.pi / 2, 0, 0)), ("lado", (5, 0, altura / 2), (math.pi / 2, 0, math.pi / 2))):
        cam.location, cam.rotation_euler = pos, rot
        cena.render.filepath = f"{saida}_{nome}.png"
        bpy.ops.render.render(write_still=True)
        print(f"[preparar] prévia {cena.render.filepath}")


def main():
    a = sys.argv[sys.argv.index("--") + 1:]
    if len(a) < 3:
        sys.exit(__doc__)
    modelo, saida, cfg = a[0], a[1], json.load(open(a[2]))
    altura = cfg.get("altura", 1.80)
    malhas = importar(modelo, cfg.get("remover", ()))
    if cfg.get("uv"):  # "uv": camada de UV da textura, quando a malha tem várias (a Galinha tem 7)
        for o in malhas:
            if cfg["uv"] in o.data.uv_layers:
                o.data.uv_layers.active = o.data.uv_layers[cfg["uv"]]
                o.data.uv_layers[cfg["uv"]].active_render = True
    ligar_texturas(malhas, cfg.get("texturas", {}), os.path.dirname(os.path.abspath(modelo)))

    pintar(malhas, cfg.get("cores", {}), cfg.get("pupila"))
    grupos = {}
    for o in malhas:
        # "pele": true -> tudo numa malha só, que o conversor amarra a vários ossos pela distância (pesos automáticos)
        osso = "pele" if cfg.get("pele") else cfg.get("partes", {}).get(o.name, "pelvis")
        if osso == "-":
            bpy.data.objects.remove(o, do_unlink=True)
            continue
        grupos.setdefault(osso, []).append(o)
    partes = [juntar(osso, objs) for osso, objs in grupos.items()]
    if cfg.get("girar"):  # "girar": graus em volta do eixo vertical (modelo virado de lado, como o 18)
        from mathutils import Matrix
        for o in partes:  # direto na malha (o transform_apply não pegava nessa malha juntada)
            o.data.transform(Matrix.Rotation(math.radians(cfg["girar"]), 4, "Z"))
            o.data.update()
    escalar(partes, altura)
    deformar(partes, cfg)
    antes = sum(triangulos(o) for o in partes)
    global CABECA
    CABECA = cfg.get("cabeca")
    alta = None
    if cfg.get("assar_do_original"):  # cópia antes da redução, só para tirar a cor dela no atlas
        alta = []
        for o in partes:
            c = o.copy()
            c.data = o.data.copy()
            bpy.context.scene.collection.objects.link(c)
            alta.append(c)
    reduzir(partes, cfg.get("triangulos", 2800), cfg.get("protege", ()))
    print(f"[preparar] partes {[o.name for o in partes]}; {antes} -> {sum(triangulos(o) for o in partes)} triângulos")
    base = os.path.splitext(saida)[0]
    global UV_PEDACOS
    if cfg.get("uv_pedacos"):
        UV_PEDACOS = tuple(cfg["uv_pedacos"])
    global ATLAS
    if cfg.get("atlas_tamanho"):  # "atlas_tamanho": [512, 512] para o teste de textura maior (o padrão é 512×256)
        ATLAS = tuple(cfg["atlas_tamanho"])
    print(f"[preparar] atlas {assar(partes, base, cfg.get('regioes'), alta)}")
    bpy.ops.object.select_all(action="DESELECT")
    for o in partes:
        o.select_set(True)
    bpy.ops.export_scene.gltf(filepath=saida, export_format="GLB", use_selection=True, export_animations=False)
    print(f"[preparar] exportado {saida}")
    previa(base, altura)


if __name__ == "__main__":
    main()
