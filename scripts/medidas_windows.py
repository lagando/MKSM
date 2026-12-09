#!/usr/bin/env python3
"""Resume a pasta medidas\\ do Medir-automatico.bat (Windows): quadros/s, custo por quadro, CPU por thread e onde cada
thread gasta (amostras resolvidas pelo nm do .exe e pelas exportações das DLLs copiadas em medidas\\dlls).

uso: scripts/medidas_windows.py <pasta medidas> <MKSM.exe usado> [linhas por thread]
Precisa do binutils do MinGW (x86_64-w64-mingw32-nm/objdump); o pefile (python) é opcional (nomes das DLLs).
A média da primeira luta (r5) começa depois do último carregamento; a do Sub-Zero (sz) usa as medidas 10 a 32, como
no Linux e no Wine (PLANO_WINDOWS.md).
"""
import bisect, collections, glob, os, re, subprocess, sys

pasta, exe = sys.argv[1], sys.argv[2]
linhas = int(sys.argv[3]) if len(sys.argv) > 3 else 8


def numeros(chave, texto):
    return [float(x) for x in re.findall(chave + r' ([\d.]+)', texto)]


sistema = os.path.join(pasta, 'sistema.txt')
if os.path.exists(sistema):
    print('== Sistema')
    for l in open(sistema, errors='ignore', encoding='utf-8-sig'):
        if l.strip():
            print('   ' + l.rstrip())
print('== Quadros/s, custo por quadro (ms), CPU por thread e clock estimado')
for f in sorted(glob.glob(os.path.join(pasta, 'medida_*_*.txt'))):
    t = open(f, errors='ignore').read()
    v = [float(x) for x in re.findall(r'jogo ([\d.]+) quadros', t)]
    if f.endswith('_sz.txt'):
        a, b = 10, 32
    else:
        a = max([i for i, x in enumerate(v[:len(v) - 10]) if x < 5] or [0]) + 3
        b = len(v)
    w = v[a:b]
    quadro = [l for l in t.splitlines() if '[perf] quadro' in l][a:b]
    th = [l for l in t.splitlines() if '[perf] threads' in l][a:b]
    clock = [float(x) for x in re.findall(r'relógio da CPU \(estimado\): ([\d.]+) MHz', t)][a:b]

    def media(k, ls):
        x = [float(m.group(1)) for l in ls for m in [re.search(k + r' ([\d.]+)', l)] if m]
        return sum(x) / len(x) if x else 0.0

    cpu = ' '.join(f'{n} {media(n, th):.0f}%' for n in ('GameThread', 'VU1Thread', 'GSFrontend', 'GSHwWorker')) if th else ''
    print(f"{os.path.basename(f):26s} {sum(w) / len(w) if w else 0:5.1f} quadros/s | VU1 {media('VU1 ocupada', quadro):5.1f}"
          f" GS {media('decodificando', quadro):5.1f} GSHw {media('GSHwWorker', quadro):5.1f}"
          f" EE esperando VU1 {media('esperando VU1', quadro):4.1f} | CPU {cpu}"
          f"{f' | clock {sum(clock) / len(clock):.0f} MHz (mín {min(clock):.0f})' if clock else ''}"
          f"{'' if 'Save state carregado' in t or f.endswith('_r5.txt') else '  (SAVE NÃO CARREGOU)'}")

# Símbolos: o .exe pelo nm, as DLLs pelas exportações.
base = 0x140000000
for l in subprocess.run(['x86_64-w64-mingw32-objdump', '-p', exe], capture_output=True, text=True).stdout.splitlines():
    if l.startswith('ImageBase'):
        base = int(l.split()[1], 16)
        break
sim = sorted((int(f[0], 16), f[2]) for l in subprocess.run(['x86_64-w64-mingw32-nm', '-C', exe], capture_output=True,
                                                            text=True).stdout.splitlines()
             for f in [l.split(' ', 2)] if len(f) == 3 and f[0] and f[1] in 'tTwW' and not f[2].startswith('.'))  # rótulos de seção (.text.hot) empatam com funções
end_exe = [a for a, _ in sim]
dlls = {}
try:
    import pefile
    for d in glob.glob(os.path.join(pasta, 'dlls', '*.dll')):
        pe = pefile.PE(d, fast_load=True)
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_EXPORT']])
        e = sorted((x.address, (x.name or b'?').decode()) for x in pe.DIRECTORY_ENTRY_EXPORT.symbols if not x.forwarder)
        dlls[os.path.basename(d).lower()] = ([a for a, _ in e], [n for _, n in e])
except ImportError:
    pass


def nome(modulo, rva):
    if modulo.endswith('.exe'):
        i = bisect.bisect_right(end_exe, base + rva) - 1
        n = re.sub(r'\(.*', '', sim[i][1].replace('(anonymous namespace)', 'anon')) if i >= 0 else '?'
        return '[código gerado do EE]' if n.startswith(('sub_', 'entry_')) else n[:70]
    if modulo == '?':
        return '[JIT da VU1/IOP]'
    if modulo in dlls:
        a, n = dlls[modulo]
        i = bisect.bisect_right(a, rva) - 1
        return f'{modulo}:{n[i] if i >= 0 else "?"}'
    return f'[{modulo}]'


print('\n== Onde cada thread gasta (ZwWaitForAlertByThreadId e parecidos = esperando, não trabalhando)')
for f in sorted(glob.glob(os.path.join(pasta, 'amostras_*_*.txt'))):
    por = collections.defaultdict(collections.Counter)
    tot, thread = {}, None
    for l in open(f, errors='ignore'):
        c = l.split()
        if not c or c[0] == '#':
            continue
        if c[0] == 'T':
            thread, tot[c[1]] = c[1], int(c[2])
        elif thread and len(c) == 3:
            por[thread][nome(c[0].lower(), int(c[1], 16))] += int(c[2])
    print(f'-- {os.path.basename(f)}')
    for t in ('GameThread', 'VU1Thread', 'GSFrontend', 'GSHwWorker'):
        if t in por:
            total = tot.get(t) or sum(por[t].values())
            print(f'   {t}: ' + ', '.join(f'{100 * n / total:.0f}% {k}' for k, n in por[t].most_common(linhas)))
