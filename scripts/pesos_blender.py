"""Pesos automáticos do Blender (difusão de calor) para a pele do kleber_ps2.py.

    blender -b --python scripts/pesos_blender.py -- entrada.npz saida.npy

entrada.npz: v (N×3, coordenadas do jogo, vértices já unidos por posição), t (M×3 índices), a e b (S×3: começo e fim
de cada segmento de osso). saida.npy: N×S, peso de cada segmento em cada vértice (linha toda zero = o Blender não
achou solução para aquele pedaço; o conversor usa a distância ali).
"""
import sys

import bpy
import numpy as np


def main():
    ent, sai = sys.argv[sys.argv.index("--") + 1:][:2]
    d = np.load(ent)
    v, t, a, b = d["v"], d["t"], d["a"], d["b"]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    me = bpy.data.meshes.new("pele")
    me.from_pydata([tuple(map(float, x)) for x in v], [], [tuple(map(int, x)) for x in t])
    me.update()
    ob = bpy.data.objects.new("pele", me)
    bpy.context.scene.collection.objects.link(ob)
    arm_dados = bpy.data.armatures.new("ossos")
    arm = bpy.data.objects.new("ossos", arm_dados)
    bpy.context.scene.collection.objects.link(arm)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode="EDIT")
    for k in range(len(a)):
        o = arm_dados.edit_bones.new(f"s{k}")
        o.head = tuple(map(float, a[k]))
        o.tail = tuple(map(float, b[k]))
    bpy.ops.object.mode_set(mode="OBJECT")
    bpy.ops.object.select_all(action="DESELECT")
    ob.select_set(True)
    arm.select_set(True)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.parent_set(type="ARMATURE_AUTO")
    w = np.zeros((len(v), len(a)), dtype=np.float32)
    nomes = {g.index: int(g.name[1:]) for g in ob.vertex_groups}
    for vert in me.vertices:
        for g in vert.groups:
            w[vert.index, nomes[g.group]] = g.weight
    np.save(sai, w)
    print(f"[pesos] {int((w.sum(axis=1) > 0).sum())} de {len(v)} vértices com peso")


main()
