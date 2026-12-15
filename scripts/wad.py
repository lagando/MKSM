#!/usr/bin/env python3
"""Ferramenta do GAMEDATA.WAD (PLANO_KLEBER.md K0, MODDING.md §8).

uso: wad.py list    <pasta do jogo> [filtro]          tabela: ID, tipo, tamanhos, nome (o fim que o EWDF guarda)
     wad.py extract <pasta do jogo> ID <saída>         grava a entrada descomprimida
     wad.py replace <pasta do jogo> <pasta mod> ID <arquivo>   pasta mod = cópia leve do jogo com a entrada trocada
     wad.py mod     <pasta do jogo> <pasta mods> ID <arquivo>  grava mods/wad/<ID>.bin para o runtime (PLANO_LUTADORES_NOVOS L1):
                                                              qualquer tamanho, sem mexer no jogo nem copiar pedaços

Formato (conferido em 14/12): cabeçalho "PWF " com o número de entradas em +0x0C, o tamanho de cada pedaço em +0x10
(0x19000000: .WAD, .WAE, ..., .WAJ) e o índice em +0x20, 8 bytes por entrada (ID = índice + 30).
  - bit 63 = 1: comprimida; bits 0–21 = setor do início (× 0x800, no arquivo lógico = pedaços emendados); bits 22–40 =
    tamanho do EWDF inteiro (cabeçalho + DEFLATE) + 8, e o jogo trava no boot se não bater (a carga fica esperando);
    bits 41–62 = tamanho do buffer de saída (um pouco maior que o descomprimido).
    O dado é EWDF: "EWDF", tamanho descomprimido (u32), tamanho do cabeçalho (u32), um valor de 32 bits (não é o CRC32
    dos dados) e o fim do nome do arquivo, depois DEFLATE puro (zlib com wbits=-15).
  - bit 63 = 0: simples; 32 bits de baixo = offset em bytes, 32 de cima = tamanho.
O replace não mexe na pasta do jogo: a pasta mod tem links para tudo, menos o pedaço onde a entrada mora (copiado na
primeira troca). A entrada nova é gravada **no lugar** da original: recomprimida em EWDF (mesmo cabeçalho, tamanho novo) se a
original era comprimida, e tem de caber até o começo da próxima entrada. Acrescentar no fim de um pedaço não funciona: o
runtime acha o arquivo de cada setor pelo layout da ISO, e o que passa do fim original do pedaço cai no arquivo seguinte (o
fim do .WAJ é o começo do MIDWAY.SFD; medido em 14/12). Rode o jogo com o ELF da pasta mod.
"""
import os
import shutil
import struct
import sys
import zlib

SETOR = 0x800
PEDACOS = ["GAMEDATA.WAD", "GAMEDATA.WAE", "GAMEDATA.WAF", "GAMEDATA.WAG", "GAMEDATA.WAH", "GAMEDATA.WAI", "GAMEDATA.WAJ"]


class Wad:
    def __init__(self, pasta):
        self.pasta = pasta
        with open(os.path.join(pasta, PEDACOS[0]), "rb") as f:
            cab = f.read(0x20)
            assert cab[:4] == b"PWF ", "não é um GAMEDATA.WAD"
            self.n = struct.unpack_from("<I", cab, 0xC)[0]
            self.pedaco = struct.unpack_from("<I", cab, 0x10)[0]
            self.indice = list(struct.unpack(f"<{self.n}Q", f.read(8 * self.n)))

    def entrada(self, ident):
        e = self.indice[ident - 30]
        if e >> 63:
            return True, (e & 0x3FFFFF) * SETOR, None
        return False, e & 0xFFFFFFFF, e >> 32

    def ler_logico(self, offset, tamanho):
        out = b""
        while tamanho > 0:
            p, dentro = divmod(offset, self.pedaco)
            with open(os.path.join(self.pasta, PEDACOS[p]), "rb") as f:
                f.seek(dentro)
                parte = f.read(min(tamanho, self.pedaco - dentro))
            if not parte:
                break
            out += parte
            offset += len(parte)
            tamanho -= len(parte)
        return out

    def ewdf(self, offset):
        cab = self.ler_logico(offset, 64)
        if cab[:4] != b"EWDF":
            return None
        usz, hs, extra = struct.unpack_from("<3I", cab, 4)
        nome = cab[16:hs].split(b"\0")[0].decode("latin-1", "replace")
        return usz, hs, extra, nome

    def ler(self, ident):
        comp, offset, tam = self.entrada(ident)
        if not comp:
            return self.ler_logico(offset, tam)
        usz, hs, _, _ = self.ewdf(offset)
        d = zlib.decompressobj(-15)
        out, pos = b"", offset + hs
        while len(out) < usz:
            bloco = self.ler_logico(pos, 0x40000)
            if not bloco:
                break
            out += d.decompress(bloco)
            pos += len(bloco)
            if d.eof:
                break
        return out[:usz]


def listar(pasta, filtro=None):
    w = Wad(pasta)
    for i in range(w.n):
        ident = i + 30
        comp, offset, tam = w.entrada(ident)
        if comp:
            info = w.ewdf(offset)
            linha = f"{ident:5d} ewdf  {offset:#011x} {info[0]:9d} {info[3]}" if info else f"{ident:5d} ewdf? {offset:#011x}"
        else:
            linha = f"{ident:5d} raw   {offset:#011x} {tam:9d}"
        if not filtro or filtro in linha:
            print(linha)


def extrair(pasta, ident, saida):
    dados = Wad(pasta).ler(ident)
    with open(saida, "wb") as f:
        f.write(dados)
    print(f"{ident}: {len(dados)} bytes em {saida}")


def preparar_mod(pasta, mod):
    """Pasta mod: links para tudo do jogo (só na primeira vez)."""
    os.makedirs(mod, exist_ok=True)
    for nome in os.listdir(pasta):
        dst = os.path.join(mod, nome)
        if not os.path.lexists(dst):
            os.symlink(os.path.abspath(os.path.join(pasta, nome)), dst)


def copiar_se_link(mod, nome):
    dst = os.path.join(mod, nome)
    if os.path.islink(dst):
        origem = os.path.realpath(dst)
        os.unlink(dst)
        shutil.copyfile(origem, dst)


def espaco(w, offset):
    """Bytes até a próxima entrada (o espaço da entrada no arquivo lógico)."""
    proximos = sorted(w.entrada(i + 30)[1] for i in range(w.n))
    seguinte = next((o for o in proximos if o > offset), None)
    return (seguinte - offset) if seguinte else SETOR


def trocar(pasta, mod, ident, arquivo):
    preparar_mod(pasta, mod)
    w = Wad(mod)
    dados = open(arquivo, "rb").read()
    comp, offset, tam = w.entrada(ident)
    if comp:
        usz, hs, extra, _ = w.ewdf(offset)
        cab = bytearray(w.ler_logico(offset, hs))
        struct.pack_into("<I", cab, 4, len(dados))
        z = zlib.compressobj(9, zlib.DEFLATED, -15)
        bloco = bytes(cab) + z.compress(dados) + z.flush()
        saida_max = ((w.indice[ident - 30] >> 41) & 0x3FFFFF)
        if len(dados) > saida_max:
            sys.exit(f"{ident}: {len(dados)} bytes descomprimidos passam do espaço reservado pelo jogo ({saida_max})")
    else:
        bloco = dados
    livre = espaco(w, offset)
    if len(bloco) > livre:
        sys.exit(f"{ident}: {len(bloco)} bytes não cabem no lugar da original ({livre} até a próxima entrada)")
    p, dentro = divmod(offset, w.pedaco)
    copiar_se_link(mod, PEDACOS[p])
    with open(os.path.join(mod, PEDACOS[p]), "r+b") as f:
        f.seek(dentro)
        f.write(bloco)
    if comp:
        e = w.indice[ident - 30]
        nova = (e & ~(0x7FFFF << 22)) | ((len(bloco) + 8) << 22)
    else:
        nova = (len(dados) << 32) | offset
    copiar_se_link(mod, PEDACOS[0])
    with open(os.path.join(mod, PEDACOS[0]), "r+b") as f:
        f.seek(0x20 + 8 * (ident - 30))
        f.write(struct.pack("<Q", nova))
    print(f"{ident}: {len(dados)} bytes ({len(bloco)} gravados de {livre} livres) em {offset:#x}, pasta {mod}")


def para_mod(pasta, mods, ident, arquivo):
    """mods/wad/<ID>.bin no formato que a pasta de mod do runtime (mksm_mods.cpp) serve: entrada comprimida da original vira
    EWDF com o mesmo cabeçalho (nome) e os dados novos; entrada simples vai crua."""
    w = Wad(pasta)
    dados = open(arquivo, "rb").read()
    comp, offset, _ = w.entrada(ident)
    if comp:
        _, hs, _, _ = w.ewdf(offset)
        cab = bytearray(w.ler_logico(offset, hs))
        struct.pack_into("<I", cab, 4, len(dados))
        z = zlib.compressobj(9, zlib.DEFLATED, -15)
        dados = bytes(cab) + z.compress(dados) + z.flush()
    destino = os.path.join(mods, "wad")
    os.makedirs(destino, exist_ok=True)
    with open(os.path.join(destino, f"{ident}.bin"), "wb") as f:
        f.write(dados)
    print(f"{ident}: {len(dados)} bytes em {destino}/{ident}.bin ({'EWDF' if comp else 'cru'})")


def autoteste():
    # entrada simples e comprimida montadas como no índice
    e = (4096 << 32) | 0xA7800
    assert (e & 0xFFFFFFFF, e >> 32) == (0xA7800, 4096)
    e = 0x803AA0026D400028
    assert e >> 63 and (e & 0x3FFFFF) * SETOR == 0x14000 and (e >> 22) & 0x7FFFF == 2485
    return True


if __name__ == "__main__":
    assert autoteste()
    a = sys.argv[1:]
    if len(a) >= 2 and a[0] == "list":
        listar(a[1], a[2] if len(a) > 2 else None)
    elif len(a) == 4 and a[0] == "extract":
        extrair(a[1], int(a[2], 0), a[3])
    elif len(a) == 5 and a[0] == "mod":
        para_mod(a[1], a[2], int(a[3], 0), a[4])
    elif len(a) == 5 and a[0] == "replace":
        trocar(a[1], a[2], int(a[3], 0), a[4])
    else:
        print(__doc__)
        sys.exit(2)
