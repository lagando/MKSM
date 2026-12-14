#!/usr/bin/env python3
"""Compara duas rodadas do medidor de determinismo (PLANO_ONLINE.md, O1).

uso: determinismo.py log_a log_b                 primeiro quadro diferente em cada região
     determinismo.py --ram dump_a dump_b         faixas de endereços diferentes entre dois det_ee_<k>.bin

O log vem de MKSM_DET_LOG (uma linha por leitura do controle 1: leitura ee_jogo ee_runtime scratchpad iop) e os dumps de
MKSM_DET_DUMP_AT. Rode as duas rodadas a partir do mesmo save state, com o mesmo roteiro (MKSM_PAD_CLOCK=reads e
MKSM_AUTO_HOLD): com o medidor ligado, o load do save state zera a contagem de leituras.
"""
import sys

REGIOES = ["ee_jogo", "ee_runtime", "scratchpad", "iop"]

# Áreas conhecidas (MODDING.md, ARQUITETURA.md), para dar nome às diferenças. Endereço inicial, final (exclusivo) e nome.
NOMES = [
    (0x5E3780, 0x5E3780 + 16 * 0x33C0, "controles dos lutadores (0x5E3780 + k*0x33C0)"),
    (0x5CCF88, 0x5CCF88 + 256 * 0x6C, "tabela de listas de golpes"),
    (0x62EEA8, 0x62EEA8 + 256 * 0x370, "tabela de animações por lutador"),
    (0x624290, 0x624290 + 16 * 0x420, "pontos de golpe"),
    (0x6826A8, 0x6826B0, "objetos dos jogadores"),
    (0x4E8388, 0x4E8390, "animação de espera dos jogadores"),
    (0xB9000, 0xEF000, "enxertos do runtime (nós, listas)"),
    (0x1FF0000, 0x2000000, "pilha do EE"),
    (0x2000000, 0x4000000, "área do runtime (doadores, textos)"),
]


def nome(a):
    for ini, fim, n in NOMES:
        if ini <= a < fim:
            return n
    return ""


def ler_log(caminho):
    linhas = {}
    with open(caminho) as f:
        for l in f:
            p = l.split()
            if len(p) == 5:
                linhas[int(p[0])] = p[1:]
    return linhas


def alinha(la, lb, maximo=5):
    """O load do save state roda em outra thread: uma leitura do controle pode cair antes ou depois dele, e a contagem de uma
    rodada sai deslocada. Devolve o deslocamento d (lb[k + d] corresponde a la[k]) com mais quadros iguais no começo."""
    melhor, d_melhor = -1, 0
    for d in range(-maximo, maximo + 1):
        iguais = sum(1 for k in range(1, 200) if k in la and k + d in lb and la[k][0] == lb[k + d][0])
        if iguais > melhor:
            melhor, d_melhor = iguais, d
    return d_melhor


def compara_logs(a, b):
    la, lb = ler_log(a), ler_log(b)
    d = alinha(la, lb)
    if d:
        print(f"rodada b deslocada {d} leitura(s) (o load caiu em outro ponto da leitura do controle)")
        lb = {k - d: v for k, v in lb.items()}
    comuns = sorted(set(la) & set(lb))
    if not comuns:
        print("nenhuma leitura em comum")
        return 1
    print(f"leituras em comum: {comuns[0]}..{comuns[-1]} ({len(comuns)})")
    divergiu = False
    for i, r in enumerate(REGIOES):
        primeira = next((k for k in comuns if la[k][i] != lb[k][i]), None)
        if primeira is None:
            print(f"  {r:11s} igual em todas")
        else:
            divergiu = True
            iguais_depois = sum(1 for k in comuns if k > primeira and la[k][i] == lb[k][i])
            ultima_igual = max((k for k in comuns if la[k][i] == lb[k][i]), default=0)
            de_vez = next((k for k in comuns if k > ultima_igual), None)
            fim = f"; de vez a partir da {de_vez}" if de_vez else "; iguais no fim"
            print(f"  {r:11s} diverge na leitura {primeira} (depois dela, {iguais_depois} iguais de novo{fim})")
    return 1 if divergiu else 0


def compara_ram(a, b, junta=0x40, mostrar=60):
    da, db = open(a, "rb").read(), open(b, "rb").read()
    n = min(len(da), len(db))
    faixas = []
    passo = 4096
    for pag in range(0, n, passo):
        if da[pag:pag + passo] == db[pag:pag + passo]:
            continue
        for i in range(pag, min(pag + passo, n), 4):
            if da[i:i + 4] != db[i:i + 4]:
                if faixas and i - faixas[-1][1] <= junta:
                    faixas[-1][1] = i + 4
                else:
                    faixas.append([i, i + 4])
    total = sum(f - i for i, f in faixas)
    print(f"{len(faixas)} faixas diferentes, {total} bytes")
    for i, f in faixas[:mostrar]:
        print(f"  {i:08x}-{f:08x} ({f - i:6d} bytes) {nome(i)}")
    if len(faixas) > mostrar:
        print(f"  ... mais {len(faixas) - mostrar}")
    return 1 if faixas else 0


def autoteste():
    assert nome(0x5E6B40) and nome(0x10) == ""
    return True


if __name__ == "__main__":
    assert autoteste()
    if len(sys.argv) == 4 and sys.argv[1] == "--ram":
        sys.exit(compara_ram(sys.argv[2], sys.argv[3]))
    if len(sys.argv) == 3:
        sys.exit(compara_logs(sys.argv[1], sys.argv[2]))
    print(__doc__)
    sys.exit(2)
