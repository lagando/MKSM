#!/usr/bin/env python3
"""Monta a pasta mods/ com todos os lutadores novos, a partir dos modelos em personagens/ (fora do git: os arquivos
originais de cada um, no caminho do "fonte" do .json) e kleber/ e do jogo do
próprio jogador (o modelo e as texturas do Liu Kang saem do ISO extraído: por isso os arquivos prontos não vão para o
git).

    python3 scripts/montar_mods.py [--jogo extraido_full] [--mods mods] [--so po,galinha]

Cada personagem é um scripts/personagens/<nome>.json: "fonte" (modelo original, passa pelo preparar_blender.py no
Blender) ou "pronto" (GLB e atlas já preparados), e "instalar" (os argumentos do lutador_novo.py). Os lutadores são
instalados em ordem de número, então as vagas de arquivos saem as mesmas a cada montagem.
"""
import argparse
import glob
import json
import os
import subprocess
import sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--jogo", default="extraido_full")
    ap.add_argument("--mods", default="mods")
    ap.add_argument("--preparados", default="modelos", help="onde ficam os GLB/atlas preparados no Blender")
    ap.add_argument("--so", default="", help="só estes (nomes dos .json, separados por vírgula)")
    ap.add_argument("--blender", default="blender")
    a = ap.parse_args()
    so = {x for x in a.so.split(",") if x}
    cfgs = []
    for p in glob.glob(os.path.join(RAIZ, "scripts", "personagens", "*.json")):
        nome = os.path.splitext(os.path.basename(p))[0]
        c = json.load(open(p))
        if "instalar" in c and (not so or nome in so):
            cfgs.append((c["instalar"]["numero"], nome, p, c))
    for numero, nome, p, c in sorted(cfgs):
        print(f"== {nome} ({numero})", flush=True)
        if "pronto" in c:
            glb, atlas = (os.path.join(RAIZ, c["pronto"][k]) for k in ("glb", "atlas"))
        else:
            # o original fica fora do git: procura a partir da pasta atual e depois da raiz do repositório
            fonte = next((f for f in (c["fonte"], os.path.join(RAIZ, c["fonte"])) if os.path.exists(f)), None)
            if fonte is None:
                print(f"   pulado: falta o modelo original {c['fonte']}")
                continue
            pasta = os.path.join(a.preparados, nome)
            os.makedirs(pasta, exist_ok=True)
            glb = os.path.join(pasta, nome + ".glb")
            atlas = os.path.join(pasta, nome + "_atlas.png")
            subprocess.run([a.blender, "-b", "--python", os.path.join(RAIZ, "scripts", "preparar_blender.py"), "--",
                            fonte, glb, p], check=True, stdout=subprocess.DEVNULL)
        i = c["instalar"]
        cmd = [sys.executable, os.path.join(RAIZ, "scripts", "lutador_novo.py"), "--nome", i["nome"],
               "--numero", str(i["numero"]), "--corpo", str(i.get("corpo", 0)), "--glb", glb, "--atlas", atlas,
               "--brilho", str(i.get("brilho", 60)), "--jogo", a.jogo, "--mods", a.mods]
        cmd += ["--ajustar-bracos"] if i.get("ajustar_bracos") else []
        cmd += ["--sem-bracos"] if i.get("sem_bracos") else []
        cmd += ["--sem-colar"] if i.get("sem_colar") else []
        cmd += ["--pose-a"] if i.get("pose_a") else []
        cmd += ["--ombro-mais", str(i["ombro_mais"])] if i.get("ombro_mais") else []
        cmd += ["--pesos-blender"] if i.get("pesos_blender") else []
        cmd += ["--braco-do-modelo"] if i.get("braco_do_modelo") else []
        cmd += ["--tronco-coluna"] if i.get("tronco_coluna") else []
        cmd += ["--golpe-l3", i["golpe_l3"]] if i.get("golpe_l3") else []
        cmd += ["--regiao", i["regiao"]] if i.get("regiao") else []
        for b in "qto":
            cmd += [f"--golpe-l2{b}", i[f"golpe_l2{b}"]] if i.get(f"golpe_l2{b}") else []
        subprocess.run(cmd, check=True)


if __name__ == "__main__":
    main()
