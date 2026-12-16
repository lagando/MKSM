#!/usr/bin/env python3
"""Instala os lutadores novos no jogo (veja LEIA.txt).

1. Todo personagem de prontos/ que ainda não está no jogo é instalado (não precisa do Blender).
2. Todo modelo 3D de novos/ (.glb .gltf .fbx .obj .blend) é preparado no Blender, vira um pronto e é instalado com o
   próximo número livre (depois dos que já existem). Uma configuração opcional novos/<nome>.json muda o preparo
   (altura, triângulos, cores...; os campos estão no começo de scripts/preparar_blender.py).

    python3 adicionar.py            instala o que falta
    python3 adicionar.py --tudo     reinstala todos os prontos (depois de trocar o jogo de lugar, por exemplo)

O modelo e as texturas do Liu Kang saem do jogo de quem roda (pasta jogo/ ou extraido_full/): os arquivos prontos do
mods/ nunca são distribuídos, cada um monta os seus.
"""
import glob
import json
import os
import re
import shutil
import subprocess
import sys

AQUI = os.path.dirname(os.path.abspath(__file__))
FORMATOS = (".glb", ".gltf", ".fbx", ".obj", ".blend")
PADRAO = {"altura": 1.80, "triangulos": 2200, "pele": True}  # modelo de uma peça em pose T (braços abertos)


def achar(candidatos, teste):
    return next((os.path.abspath(c) for c in candidatos if teste(c)), None)


def blender():
    if os.environ.get("BLENDER"):
        return os.environ["BLENDER"]
    caminho = shutil.which("blender")
    if caminho:
        return caminho
    win = sorted(glob.glob(r"C:\Program Files\Blender Foundation\Blender*\blender.exe"))
    return win[-1] if win else None


def numeros_em_uso(mods, prontos):
    ns = set()
    for txt in glob.glob(os.path.join(mods, "lutadores", "*.txt")):
        for linha in open(txt, encoding="utf-8", errors="replace"):
            if linha.startswith("numero="):
                ns.add(int(linha.split("=")[1]))
    for js in glob.glob(os.path.join(prontos, "*", "personagem.json")):
        ns.add(json.load(open(js, encoding="utf-8"))["numero"])
    return ns


def main():
    tudo = "--tudo" in sys.argv
    raiz = os.path.dirname(AQUI)
    conversor = achar([os.path.join(AQUI, "conversor"), os.path.join(raiz, "scripts")],
                      lambda d: os.path.exists(os.path.join(d, "lutador_novo.py")))
    jogo = achar([os.path.join(raiz, "jogo"), os.path.join(raiz, "extraido_full")],
                 lambda d: os.path.exists(os.path.join(d, "SLUS_210.87")))
    if not conversor:
        sys.exit("Faltam os scripts do conversor (pasta conversor/ ao lado deste arquivo).")
    if not jogo:
        sys.exit("Não achei o jogo (SLUS_210.87 na pasta jogo/ ou extraido_full/). Instale o jogo primeiro.")
    mods = os.path.join(raiz, "mods")
    prontos = os.path.join(AQUI, "prontos")
    novos = os.path.join(AQUI, "novos")
    os.makedirs(os.path.join(mods, "lutadores"), exist_ok=True)

    # novos/ -> prontos/ (Blender)
    for modelo in sorted(glob.glob(os.path.join(novos, "*"))):
        base, ext = os.path.splitext(os.path.basename(modelo))
        if ext.lower() not in FORMATOS:
            continue
        pasta = re.sub(r"[^a-z0-9]+", "_", base.lower()).strip("_") or "personagem"
        destino = os.path.join(prontos, pasta)
        if os.path.exists(os.path.join(destino, "personagem.json")):
            continue
        b = blender()
        if not b:
            sys.exit("Para preparar " + os.path.basename(modelo) + " é preciso o Blender (blender.org). Instale e rode de "
                     "novo (ou diga onde ele está: variável BLENDER).")
        cfg = dict(PADRAO)
        extra = os.path.join(novos, base + ".json")
        if os.path.exists(extra):
            cfg.update(json.load(open(extra, encoding="utf-8")))
        os.makedirs(destino, exist_ok=True)
        cfg_arq = os.path.join(destino, "preparo.json")
        json.dump(cfg, open(cfg_arq, "w", encoding="utf-8"), ensure_ascii=False, indent=2)
        print(f"== preparando {os.path.basename(modelo)} no Blender (alguns minutos)...", flush=True)
        r = subprocess.run([b, "-b", "--python", os.path.join(conversor, "preparar_blender.py"), "--", modelo,
                            os.path.join(destino, "modelo.glb"), cfg_arq], stdout=subprocess.DEVNULL)
        if r.returncode != 0 or not os.path.exists(os.path.join(destino, "modelo_atlas.png")):
            shutil.rmtree(destino, ignore_errors=True)
            print(f"   não deu para preparar {os.path.basename(modelo)} (veja o LEIA.txt, 'Se der errado')")
            continue
        numero = max(numeros_em_uso(mods, prontos) | {91}) + 1
        nome = re.sub(r"[_\-]+", " ", base).strip().upper()[:16] or pasta.upper()
        json.dump({"nome": nome, "numero": numero, "corpo": 0, "brilho": 0, "ajustar_bracos": not cfg.get("sem_bracos"),
                   "sem_bracos": bool(cfg.get("sem_bracos"))},
                  open(os.path.join(destino, "personagem.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=2)

    # prontos/ -> mods/ (jogo)
    instalados = []
    for js in sorted(glob.glob(os.path.join(prontos, "*", "personagem.json")),
                     key=lambda j: json.load(open(j, encoding="utf-8"))["numero"]):
        i = json.load(open(js, encoding="utf-8"))
        pasta = os.path.dirname(js)
        registro = os.path.join(mods, "lutadores", i["nome"].lower().replace(" ", "_") + ".txt")
        if os.path.exists(registro) and not tudo:
            continue
        cmd = [sys.executable, os.path.join(conversor, "lutador_novo.py"), "--nome", i["nome"], "--numero",
               str(i["numero"]), "--corpo", str(i.get("corpo", 0)), "--glb", os.path.join(pasta, "modelo.glb"),
               "--atlas", os.path.join(pasta, "modelo_atlas.png"), "--brilho", str(i.get("brilho", 60)),
               "--jogo", jogo, "--mods", mods]
        cmd += ["--ajustar-bracos"] if i.get("ajustar_bracos") else []
        cmd += ["--sem-bracos"] if i.get("sem_bracos") else []
        cmd += ["--sem-colar"] if i.get("sem_colar") else []
        cmd += ["--pose-a"] if i.get("pose_a") else []
        cmd += ["--ombro-mais", str(i["ombro_mais"])] if i.get("ombro_mais") else []
        cmd += ["--pesos-blender"] if i.get("pesos_blender") else []
        cmd += ["--braco-do-modelo"] if i.get("braco_do_modelo") else []
        cmd += ["--tronco-coluna"] if i.get("tronco_coluna") else []
        cmd += ["--golpe-l3", i["golpe_l3"]] if i.get("golpe_l3") else []
        for b in "qto":
            cmd += [f"--golpe-l2{b}", i[f"golpe_l2{b}"]] if i.get(f"golpe_l2{b}") else []
        print(f"== instalando {i['nome']} ({i['numero']})...", flush=True)
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode != 0:
            erro = (r.stderr.strip().splitlines() or r.stdout.strip().splitlines() or ["?"])[-1]
            if "StopIteration" in r.stderr:
                erro = "acabaram as vagas para lutadores novos (são 14 por enquanto)"
            print(f"   não instalou: {erro}")
            continue
        instalados.append(f"{i['nome']} ({i['numero']})")
    print("\nPronto." if instalados else "\nNada novo para instalar.", ", ".join(instalados))
    print("No jogo: Novo jogo, tela Select Difficulty, L2/R2 até o nome do personagem.")


if __name__ == "__main__":
    main()
