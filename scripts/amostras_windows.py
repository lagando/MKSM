#!/usr/bin/env python3
"""Resolve o amostras_windows.txt (PS2X_AMOSTRAR=<segundo> no Windows) pelo nm do MKSM.exe.

uso: scripts/amostras_windows.py amostras_windows.txt portatil/MKSM-windows/bin/MKSM.exe [linhas]
Mostra, por thread, as funções do .exe e o total de cada DLL do sistema (ntdll, ucrtbase, driver...).
O .exe tem de ser o mesmo que gravou as amostras.
"""
import bisect, collections, re, subprocess, sys

amostras, exe = sys.argv[1], sys.argv[2]
linhas = int(sys.argv[3]) if len(sys.argv) > 3 else 25

base = 0x140000000
for l in subprocess.run(['x86_64-w64-mingw32-objdump', '-p', exe], capture_output=True, text=True).stdout.splitlines():
    if l.startswith('ImageBase'):
        base = int(l.split()[1], 16)
        break
simbolos = []
for l in subprocess.run(['x86_64-w64-mingw32-nm', '-C', exe], capture_output=True, text=True).stdout.splitlines():
    f = l.split(' ', 2)
    if len(f) == 3 and f[0] and f[1] in 'tTwW' and not f[2].startswith('.'):  # rótulos de seção (.text.hot) empatam com funções
        simbolos.append((int(f[0], 16), f[2]))
simbolos.sort()
enderecos = [a for a, _ in simbolos]


def nome(rva):
    i = bisect.bisect_right(enderecos, base + rva) - 1
    if i < 0:
        return '?'
    n = simbolos[i][1].replace('(anonymous namespace)', 'anon')
    n = re.sub(r'\(.*', '', n)
    return '[código gerado do EE]' if n.startswith(('sub_', 'entry_')) else n[:70]


por_thread = collections.defaultdict(collections.Counter)
totais = {}
thread = None
segundos = 0.0
for l in open(amostras, errors='ignore'):
    f = l.split()
    if not f:
        continue
    if f[0] == '#':
        segundos = float(f[-1])
    elif f[0] == 'T':
        thread = f[1]
        totais[thread] = int(f[2])
    elif thread and len(f) == 3:
        modulo, rva, n = f[0].lower(), int(f[1], 16), int(f[2])
        if modulo.endswith('.exe'):  # o próprio jogo (o nome do arquivo pode ter mudado)
            chave = nome(rva)
        elif modulo == '?':
            chave = '[JIT da VU1/IOP ou sem módulo]'
        else:
            chave = '[' + modulo + ']'
        por_thread[thread][chave] += n

print(f'{segundos:.0f} s de amostras')
for t, c in por_thread.items():
    total = totais.get(t) or sum(c.values())
    print(f'== {t}: {total} amostras')
    for chave, n in c.most_common(linhas):
        print(f'   {100.0 * n / total:5.1f}%  {chave}')
