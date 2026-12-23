#!/usr/bin/env python3
"""Lê a RAM do jogo de um save state de depuração (savestate.bin, F5) e mostra o que costuma importar ao mexer em
lutadores: jogadores, inimigos, listas de golpes, registro de animações e áreas de memória.
Endereços: MODDING.md §5 e ARQUITETURA.md §5. Uso:
  scripts/ler_savestate.py SAVE jogadores
  scripts/ler_savestate.py SAVE inimigos
  scripts/ler_savestate.py SAVE entrada BLOCO           (as 27 vagas da tabela de listas do bloco)
  scripts/ler_savestate.py SAVE lista BLOCO [VAGA]      (nós da lista; VAGA 0 = parado, 17 = segurando cabeça)
  scripts/ler_savestate.py SAVE anim ID [ID...]         (registro da animação; +0x2A = animação do agarrado)
  scripts/ler_savestate.py SAVE areas                   (áreas de memória do jogo em uso)
  scripts/ler_savestate.py SAVE tabela N VAGA [VAGA...] (tabela de animações por lutador; vaga 45 = defesa)
  scripts/ler_savestate.py SAVE enxertos                (lista em pé do jogador 1: laço, enxertos, cópias em R1/R2+botão e golpes próprios de R2/L1/R1)
"""
import struct
import sys

RAM_SIZE = 0x4000000
OBJ_BASE, OBJ_SIZE = 0x5E3780, 0x33C0          # objetos de personagem; 1 e 2 são os jogadores
LISTS, LIST_STRIDE = 0x5CCF88, 0x6C            # tabela de listas de golpes por bloco
ANIM_COUNT, ANIM_TABLE = 0x6B3000, 0x6B3008    # registro global de animações
AREAS = 0x64E998                               # 128 áreas de 0x68 bytes
FIGHTER_TABLE = 0x62EEA8                       # tabela de animações por lutador, 0x370 bytes cada


def load(path):
    data = open(path, 'rb').read()
    if not data.startswith(b'MKSMSS01'):
        sys.exit(f'{path}: não é um save state do MKSM (cabeçalho MKSMSS01)')
    i = data.find(b'EE.RAM')
    if i < 0:
        sys.exit(f'{path}: sem a seção EE.RAM')
    return data[i + 16:i + 16 + RAM_SIZE]   # etiqueta de 8 bytes + tamanho de 8 bytes


class Ram:
    def __init__(self, raw):
        self.raw = raw

    def u32(self, a):
        a &= RAM_SIZE - 1
        return struct.unpack_from('<I', self.raw, a)[0] if a + 4 <= len(self.raw) else 0

    def u16(self, a):
        a &= RAM_SIZE - 1
        return struct.unpack_from('<H', self.raw, a)[0] if a + 2 <= len(self.raw) else 0

    def f32(self, a):
        return struct.unpack('<f', struct.pack('<I', self.u32(a)))[0]


def ok(a):
    return 0x80000 <= a < RAM_SIZE


def obj(i):
    return OBJ_BASE + i * OBJ_SIZE


def vida(r, o):
    st = r.u32(o + 0x210)  # estrutura do personagem (a do jogador 1 é a de [0x6826A8]): vida atual +0x398, máxima +0x3A0
    return f'{r.u32(st + 0x398)}/{r.u32(st + 0x3A0)}' if ok(st) else '?'


def show_object(r, i, label):
    o = obj(i)
    print(f'{label} obj {o:#x}: bloco {r.u16(o + 0x1E0E)}, anim {r.u32(o + 0x20):#x}, '
          f'x {r.f32(o + 0x80):.0f} z {r.f32(o + 0x88):.0f}, vida {vida(r, o)}, '
          f'+0x230 {r.u32(o + 0x230)}, +0x275C {r.u32(o + 0x275C):#x}, alvo +0x1E10 {r.u16(o + 0x1E10)}')


def node_line(r, n):
    return (f'{n:#9x} anim {r.u32(n):#010x} f8 {r.u32(n + 8):#010x} bt {r.u32(n + 0x14):#06x} '
            f'+10 {r.u32(n + 0x10):#x} +1c {r.u32(n + 0x1C):#x} sub {r.u32(n + 0x20):#x} key {r.u32(n + 0x2C):#x}')


def walk(r, n, depth=0, limit=400, seen=None):
    seen = set() if seen is None else seen
    while ok(n) and n not in seen and len(seen) < limit:
        seen.add(n)
        print('    ' * depth + node_line(r, n))
        if depth < 2 and ok(r.u32(n + 0x20)):
            walk(r, r.u32(n + 0x20), depth + 1, limit, seen)
        n = r.u32(n + 0x24)


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    r = Ram(load(sys.argv[1]))
    cmd, args = sys.argv[2], [int(a, 0) for a in sys.argv[3:]]
    if cmd == 'jogadores':
        print(f'ponteiros [0x6826A8] {r.u32(0x6826A8):#x} [0x6826AC] {r.u32(0x6826AC):#x}; '
              f'modo save+0x88 = {r.u32(r.u32(0x4D8B80) + 0x88) if r.u32(0x4D8B80) else "?"}')
        for j in (1, 2):
            show_object(r, j, f'jogador {j}')
    elif cmd == 'inimigos':
        px, pz = r.f32(obj(1) + 0x80), r.f32(obj(1) + 0x88)
        for i in range(3, 16):
            if r.u32(obj(i) + 0x230) == 2:
                d = ((r.f32(obj(i) + 0x80) - px) ** 2 + (r.f32(obj(i) + 0x88) - pz) ** 2) ** 0.5
                show_object(r, i, f'inimigo {i:2} (a {d:.0f} do jogador 1)')
    elif cmd == 'entrada':
        e = LISTS + args[0] * LIST_STRIDE
        for v in range(27):
            print(f'vaga {v:2} (+{v * 4:#04x}): {r.u32(e + v * 4):#x}')
    elif cmd == 'lista':
        walk(r, r.u32(LISTS + args[0] * LIST_STRIDE + (args[1] if len(args) > 1 else 0) * 4))
    elif cmd == 'anim':
        count, table = r.u32(ANIM_COUNT), r.u32(ANIM_TABLE)
        for a in args:
            rec = r.u32(table + a * 4) if a < count else 0
            print(f'anim {a:#x}: registro {rec:#x}' + (f', +0x28 {r.u32(rec + 0x28):#010x} (agarrado {r.u16(rec + 0x2A):#x})' if rec else ' (não carregada)'))
    elif cmd == 'areas':
        for a in range(128):
            e = AREAS + a * 0x68
            if r.u32(e) not in (0, 0xFFFFFFFF):
                name = r.raw[e + 0x48:e + 0x60].split(b'\0')[0].decode('latin-1')
                print(f'área {a:#04x}: base {r.u32(e):#x} tamanho {r.u32(e + 4):#x} livre {r.u32(e + 8):#x}-{r.u32(e + 0xC):#x} {name}')
    elif cmd == 'tabela':
        for v in args[1:]:
            print(f'lutador {args[0]} vaga {v} (+{v * 4:#x}): {r.u32(FIGHTER_TABLE + args[0] * 0x370 + v * 4):#x}')
    elif cmd == 'enxertos':  # endereços dos enxertos do jogador 1: ARQUITETURA.md §1, "Golpes dos lutadores fora do Versus"
        b = r.u16(obj(1) + 0x1E0E)
        e = LISTS + b * LIST_STRIDE
        nodes, n, loop = [], r.u32(e), False
        while ok(n) and len(nodes) < 500:
            if n in nodes:
                loop = True
                break
            nodes.append(n)
            n = r.u32(n + 0x24)
        orig = [x for x in nodes if not (0xB9000 <= x < 0xD6000 or 0xD8000 <= x < 0xDC000)]
        # todos os nós alcançáveis pela lista e pelas sublistas (+0x20): enxerto que duplica nós a cada quadro faz crescer
        vistos, fila = set(), [r.u32(e)]
        while fila and len(vistos) < 20000:
            x = fila.pop()
            if not ok(x) or x in vistos:
                continue
            vistos.add(x)
            fila += [r.u32(x + 0x24), r.u32(x + 0x20)]
        f8 = lambda x: r.u32(x + 8) | (r.u32(x + 0xC) << 32)
        own = lambda pred: ','.join(f'{r.u32(x):#x}' for x in orig if pred(x)) or '-'
        bt = lambda x: r.u32(x + 0x14) & 0xFFFF
        bn = {0x80: 'quadrado', 0x10: 'triângulo', 0x20: 'bola', 0x2: 'R2'}
        copias = ','.join(f'{"R1" if r.u32(x + 8) & 0x10000 else "R2"}+{bn.get(r.u32(x + 0x14), hex(r.u32(x + 0x14)))}={r.u32(x):#x}'
                          for x in nodes if 0xB9000 <= x < 0xBA000 and x not in (0xB9118, 0xB9918) and r.u32(x + 8) & 0x30000) or '-'
        espera = r.u32(0xB9118 + 0x14) & 0xFFFF in (0, 0xFFFF) if 0xB9118 in nodes else False
        print(f'bloco {b}: raiz {r.u32(e):#x}, {len(orig)} nós próprios, {len(nodes)} na lista, {len(vistos)} alcançáveis, laço {"SIM" if loop else "não"} | '
              f'R1/R2+botão {copias}, agarrão {"espera" if espera else "no R2"}, emprestados {sum(0xD8000 <= x < 0xDC000 or 0xD4000 <= x < 0xD6000 for x in nodes) or "-"} | '
              f'item {"s" if 0xB9000 in nodes else "-"}, agarrão {r.u32(0xB9118) if 0xB9118 in nodes else 0:#x}, '
              f'correndo {"s" if r.u32(e + 0x38) == 0xD0000 else "-"}, L1 de finalizar {"s" if 0xBC000 in nodes else "-"}, '
              f'segurando {"enxertada" if r.u32(e + 0x44) == 0xBA000 else "própria" if r.u32(e + 0x44) else "-"} | '
              f'próprios: R2 {own(lambda x: bt(x) == 0x2)}, R2+botão {own(lambda x: f8(x) & 0x20000)}, '
              f'L1 {own(lambda x: bt(x) == 0x4)}, R1 {own(lambda x: bt(x) == 0x8)}')
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
