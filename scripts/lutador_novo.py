#!/usr/bin/env python3
"""Instala um lutador novo a partir do GLB preparado e do atlas (GUIA_PERSONAGEM_NOVO.md, "Caminho rápido").

uso: lutador_novo.py --nome KLEBER --numero 92 --corpo 0 --glb kleber/kleber_ps2_2800.glb --atlas kleber/kleber_ps2_2800_atlas.png
                     [--arquivos 6] [--brilho 60] [--desce 0] [--manter dragon] [--max-vertices 250] [--jogo extraido_full]
                     [--mods mods]

  --corpo     número do lutador do jogo cujo corpo, golpes, especiais e fatality ele usa (0 Liu Kang, 1 Kung Lao...); o
              lutador novo é esse lutador por dentro, com outro modelo e outra textura
  --arquivos  vaga cujas entradas guardam os arquivos dele (padrão: a primeira vaga cortada que nenhum outro registro usa);
              assim ele e o lutador do corpo jogam juntos no co-op
  --brilho    reflexo do metal/pele, 0–255 (alfa da textura; 60 no Kleber)
  --desce     quanto os braços do esqueleto descem (o Kleber, com os ombros na altura dos olhos, usou 454)
  --ajustar-bracos  mede onde estão as mãos do modelo e desce e estica a corrente do braço até lá (Seu Siriguejo)
  --manter    objetos do modelo do corpo que ficam (pelo nome dos ossos; padrão no Liu Kang: dragon, o dragão da fatality)

Faz: lê os IDs do modelo e das texturas do corpo na tabela do executável (0x4D6988), extrai os dois do WAD, converte o
modelo (kleber_ps2.py), acha o material com textura e põe o atlas nela (com o brilho no alfa e as outras texturas
encolhidas: há um teto de texturas por lutador), embrulha em EWDF e grava mods/lutadores/<nome>/ e <nome>.txt.
Depois: scripts/empacotar_linux.sh e scripts/build_windows.sh levam o mods/ para as pastas portáteis.
"""
import argparse
import os
import shutil
import struct
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kleber_ps2  # noqa: E402
import modelo_ps2  # noqa: E402
import p2n  # noqa: E402
import wad  # noqa: E402

# vagas de lutadores cortados (a história não os carrega; PLANO_PERSONAGENS.md): guardam os arquivos dos lutadores novos
VAGAS_LIVRES = [6, 5, 7, 20, 24, 25, 28, 31, 33, 34, 35, 37, 38, 87]
TEXTURAS_512 = 5980  # pacote de texturas do Homem de Terno: o modelo de P2N 512×256 para o atlas


def linha_pacote(elf, n):
    """(ID do modelo, ID das texturas) do lutador n na tabela 0x4D6988 do executável."""
    d = open(elf, "rb").read()
    phoff, nseg = struct.unpack_from("<I", d, 0x1C)[0], struct.unpack_from("<H", d, 0x2C)[0]
    a = 0x4D6988 + n * 0x30
    for i in range(nseg):
        _, off, va, _, fs, _ = struct.unpack_from("<6I", d, phoff + 32 * i)
        if va <= a < va + fs:
            return struct.unpack_from("<2I", d, off + a - va + 0xC)
    raise SystemExit(f"lutador {n} fora da tabela")


def materiais(modelo):
    """[(número do material, textura)] dos registros do começo do modelo (+0x20 = o primeiro; +0xC número, +0x10 textura,
    -1 = sem textura)."""
    d = open(modelo, "rb").read()
    out, off = [], struct.unpack_from("<I", d, 0x20)[0]
    while 0 < off < len(d) - 0x14 and len(out) < 32:
        prox, _, _, num, tex = struct.unpack_from("<IIIIi", d, off)
        out.append((num, tex))
        if prox <= off:
            break
        off = prox
    return out


def vagas_em_uso(mods):
    usadas = set()
    pasta = os.path.join(mods, "lutadores")
    for f in os.listdir(pasta) if os.path.isdir(pasta) else []:
        if f.endswith(".txt"):
            for linha in open(os.path.join(pasta, f)):
                if linha.startswith("arquivos="):
                    usadas.add((f[:-4], int(linha.split("=")[1])))
    return usadas


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--nome", required=True)
    ap.add_argument("--numero", type=int, required=True)
    ap.add_argument("--corpo", type=int, required=True)
    ap.add_argument("--glb", required=True)
    ap.add_argument("--atlas", required=True)
    ap.add_argument("--arquivos", type=int)
    ap.add_argument("--brilho", type=int, default=60)
    ap.add_argument("--desce", type=float, default=0.0)
    ap.add_argument("--ajustar-bracos", action="store_true", help="mede as mãos do modelo e ajusta a corrente do braço (desce e estica)")
    ap.add_argument("--sem-bracos", action="store_true", help="pele: modelo sem braços (asas coladas, Galinha); nada segue o braço")
    ap.add_argument("--golpe-l3", default="", help="golpe no L3: <doador>_<botão> como no GOLPE_* do mksm.ini (ex.: 81_R1O, o R1 + bola do Kintaro)")
    for b, n in (("q", "quadrado"), ("t", "triângulo"), ("o", "bola")):
        ap.add_argument(f"--golpe-l2{b}", default="", help=f"golpe no L2 + {n}, mesmo formato; o doador tem de ser o do L3 (ex.: 81_R1R2)")
    ap.add_argument("--regiao", choices=["sangue", "pedra", "espirito", "furia"], help="região da árvore do RPG onde ele começa (sem ela: a do corpo)")
    ap.add_argument("--tronco-coluna", action="store_true", help="pele: tronco nos 3 ossos da coluna (corpo magro; a barriga redonda do Po quer só a pelve)")
    ap.add_argument("--braco-do-modelo", action="store_true", help="pele: o braço do esqueleto vai do ombro à mão do modelo (base com braço comprido, como o Kintaro)")
    ap.add_argument("--pesos-blender", action="store_true", help="pele: pesos pela difusão de calor do Blender (juntas mais macias)")
    ap.add_argument("--ombro-mais", type=float, default=0.0, help="pele: o braço começa N unidades além do ombro nos pesos (gola larga)")
    ap.add_argument("--pose-a", action="store_true", help="pele em pose A (braços inclinados): levanta os braços para a pose T antes")
    ap.add_argument("--sem-colar", action="store_true", help="peças rígidas sem as emendas com a vizinha (o Kleber, feito antes delas)")
    ap.add_argument("--manter", default=None)
    ap.add_argument("--max-vertices", type=int, default=250)
    ap.add_argument("--jogo", default="extraido_full")
    ap.add_argument("--mods", default="mods")
    a = ap.parse_args()
    if a.numero < 92:
        raise SystemExit("--numero: 92 em diante (abaixo são os lutadores do jogo)")
    pasta_nome = a.nome.lower().replace(" ", "_")
    usadas = vagas_em_uso(a.mods)
    if a.arquivos is None:
        proprias = [v for n, v in usadas if n == pasta_nome]
        a.arquivos = proprias[0] if proprias else next(v for v in VAGAS_LIVRES if v not in {v for _, v in usadas} and v != a.corpo)
    elif any(v == a.arquivos and n != pasta_nome for n, v in usadas):
        print(f"aviso: a vaga {a.arquivos} já guarda os arquivos de outro lutador novo (os dois não podem jogar juntos)")
    manter = a.manter if a.manter is not None else ("dragon" if a.corpo == 0 else "")

    elf = os.path.join(a.jogo, "SLUS_210.87")
    id_modelo, id_tex = linha_pacote(elf, a.corpo)
    print(f"corpo {a.corpo}: modelo {id_modelo}, texturas {id_tex}; arquivos na vaga {a.arquivos}")
    destino = os.path.join(a.mods, "lutadores", pasta_nome)
    os.makedirs(destino, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        base, es = f"{tmp}/corpo.ps2bin", f"{tmp}/corpo_es.wad"
        wad.extrair(a.jogo, id_modelo, base)
        wad.extrair(a.jogo, id_tex, es)
        # material: o primeiro com textura (o conversor grava o número dele no campo 6 de todo vértice)
        mat = next(((n, t) for n, t in materiais(base) if t >= 0), (0, 0))
        kleber_ps2.TEXTURA, kleber_ps2.MAX_VERTICES = mat[0], a.max_vertices
        kleber_ps2.MANTER = [x for x in manter.split(",") if x]
        kleber_ps2.SEM_BRACOS = a.sem_bracos
        kleber_ps2.POSE_A = a.pose_a
        kleber_ps2.OMBRO_MAIS = a.ombro_mais
        kleber_ps2.PESOS_BLENDER = a.pesos_blender
        kleber_ps2.BRACO_DO_MODELO = a.braco_do_modelo
        kleber_ps2.TRONCO_COLUNA = a.tronco_coluna
        kleber_ps2.COLAR = not a.sem_colar
        kleber_ps2.converter(a.glb, base, f"{tmp}/modelo.ps2bin", desce=a.desce, ajustar=a.ajustar_bracos)
        # atlas 512×256 com o brilho no alfa, no lugar da textura do material; as outras encolhem (teto por lutador)
        wad.extrair(a.jogo, TEXTURAS_512, f"{tmp}/t512.wad")
        p2n.pacote(f"{tmp}/t512.wad", a.atlas, f"{tmp}/t512_novo.wad", a.brilho)
        t = open(f"{tmp}/t512_novo.wad", "rb").read()
        o, n = struct.unpack_from("<2I", t, 0x20)
        open(f"{tmp}/atlas.p2n", "wb").write(t[o:o + n])
        p2n.troca(es, mat[1], f"{tmp}/atlas.p2n", f"{tmp}/texturas.wad", encolher=True)
        # EWDF com o cabeçalho das entradas do corpo (a entrada onde são servidos não importa)
        wad.para_mod(a.jogo, tmp, id_modelo, f"{tmp}/modelo.ps2bin")
        wad.para_mod(a.jogo, tmp, id_tex, f"{tmp}/texturas.wad")
        shutil.move(f"{tmp}/wad/{id_modelo}.bin", os.path.join(destino, "modelo.bin"))  # /tmp pode ser outro disco
        shutil.move(f"{tmp}/wad/{id_tex}.bin", os.path.join(destino, "texturas.bin"))
    registro = os.path.join(a.mods, "lutadores", pasta_nome + ".txt")
    with open(registro, "w") as f:
        f.write(f"# {a.nome}: lutador {a.numero}, com o corpo e os golpes do lutador {a.corpo} (scripts/lutador_novo.py)\n")
        f.write(f"numero={a.numero}\nnome={a.nome}\nvaga={a.corpo}\narquivos={a.arquivos}\n")
        f.write(f"modelo={pasta_nome}/modelo.bin\ntexturas={pasta_nome}/texturas.bin\n")
        if a.golpe_l3:
            f.write(f"golpe_l3={a.golpe_l3}\n")
        if a.regiao:
            f.write(f"regiao={a.regiao}\n")
        for b in "qto":
            if getattr(a, f"golpe_l2{b}"):
                f.write(f"golpe_l2{b}={getattr(a, f'golpe_l2{b}')}\n")
    print(f"pronto: {registro} e {destino}/. Teste: MKSM_MODS={os.path.abspath(a.mods)} MKSM_LUTADOR={a.numero} scripts/jogar.sh;"
          " pastas portáteis: scripts/empacotar_linux.sh e scripts/build_windows.sh")


if __name__ == "__main__":
    main()
