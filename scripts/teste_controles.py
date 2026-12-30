#!/usr/bin/env python3
"""Testa os controles no Windows sem nenhum ligado. Três DLLs de mentira (scripts/controles_falsos/) entregam ao jogo um
controle de PS4 sem fio, um de Xbox e até dois USB genéricos, com roteiro, e o controle.log (MKSM_DIAG_CONTROLE=1) diz o que
chegou em cada porta. Roda até quatro jogos por vez (~3 min ao todo) e diz OK ou ERRO de cada caso (ARQUITETURA.md §6).

uso: python scripts/teste_controles.py <pasta com o MKSM.exe e as DLLs> <pasta do jogo, com o SLUS_210.87> [caso ...]
Precisa do gcc do MinGW no PATH (ou CC=) e de um cartão com um save (sem save, os menus têm outra ordem): o mc0 da pasta do
jogo, ou CARTAO=<pasta>; ele é copiado, o de verdade não muda. Sem outra coisa pesada rodando: num engasgo um toque de
0,3 s some.
"""
import ctypes, ctypes.wintypes as W, os, re, shutil, subprocess, sys, tempfile, time
from pathlib import Path

if len(sys.argv) < 3:
    sys.exit(__doc__)
sys.stdout.reconfigure(encoding='utf-8')
exe, jogo = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
cartao = Path(os.environ.get('CARTAO', jogo / 'mc0'))
if not any(cartao.glob('BASLUS-*')):
    sys.exit(f'{cartao}: sem nenhum save. Use CARTAO=<pasta de um cartão com um save>.')
raiz = Path(tempfile.mkdtemp(prefix='controles_'))

# O jogo numa pasta à parte, com as DLLs de mentira no lugar das do Windows.
bin_ = raiz / 'bin'
bin_.mkdir()
for f in exe.iterdir():
    if f.suffix.lower() in ('.exe', '.dll') and f.name.lower() != 'sdl2.dll':
        shutil.copy(f, bin_)
fontes = Path(__file__).parent / 'controles_falsos'
for fonte, dll, libs in (('sdl_falsa.c', 'SDL2.dll', []), ('xinput_falsa.c', 'xinput1_4.dll', []), ('dinput_falsa.c', 'dinput8.dll', ['-ldxguid', '-luser32'])):
    subprocess.run([os.environ.get('CC', 'gcc'), '-O1', '-shared', '-static', '-o', bin_ / dll, fontes / fonte, *libs, '-Wl,--kill-at'], check=True)

F1, PGDN, BAIXO, ENTER, K = 0x70, 0x22, 0x28, 0x0D, 0x4B
USB = '0079:0006/12/1/5|'  # DragonRise, o genérico mais comum; o GLFW não o conhece
FANTASMA = '046d:c24f/3/0/3|L@0-999,a0-@0-999,a1-@0-999,b1@0-999'  # pedal ou volante: eixos no canto e um botão preso
PS2 = 'TRIANGULO CIRCULO QUADRADO L1 R1 L2 R2 SELECT X START'.split()
CHAPEU = ['h1', 'h2', 'h4', 'h8']
# Um genérico desconhecido por desenho (fabricante:produto/botões/chapéus/eixos): os botões dele que são os de PS2, na ordem
GENERICOS = {USB: ('b0 b1 b3 b4 b5 b6 b7 b8 b2 b9', FANTASMA), '1234:5678/13/1/6|': ('b3 b2 b0 b4 b5 b6 b7 b8 b1 b9', ''),
             '1234:5679/16/1/6|': ('b4 b1 b3 b6 b7 b8 b9 b10 b0 b11', ''), '1234:5680/10/0/2|': ('b0 b1 b3 b4 b5 b6 b7 b8 b2 b9', '')}


def toques(lista, t0, passo):
    return ','.join(f'{item}@{t0 + i * passo:.1f}-{t0 + i * passo + .3:.1f}' for i, item in enumerate(lista))


# Menus pelo roteiro do próprio jogo (MKSM_AUTO_HOLD, no relógio das leituras do controle); a luta começa perto dos 45 s.
PULA = ','.join(f'x@{t}-{t}.2,s@{t + 1}.5-{t + 1}.7,s@{t + 2}-{t + 2}.2' for t in range(36, 60, 3))
HISTORIA = 'x@17-17.2,x@21-21.2,d@28-28.2,x@32-32.2,' + PULA
SO_MENU = {'MKSM_AUTO_PAD': 'xs', 'MKSM_AUTO_PAD_UNTIL': '14'}  # passa os avisos até o menu principal (~27 s)
# caso: (segundos, [variáveis de cada jogo], teclas (segundo, código), desde quando conferir). O relógio do registro começa 1 a 2,5 s depois.
CASOS = {
    'generico': (43, [{**SO_MENU, 'FALSO_DI1': m + 'L@0-999,' + toques(CHAPEU * ('/1/' in m) + b.split(), 29, .7), 'FALSO_DI2': outro}
                      for m, (b, outro) in GENERICOS.items()], [], 26),
    # com o PS4 ligado, põe o X no primeiro botão do genérico, pelo teclado: só o genérico muda, e o mapa vai com ele para o jogador 2 no Ko-op
    'mapear': (51, [{**SO_MENU, 'FALSO_SDL': 'L@0-999,b9@26-26.3,b12@41-41.2,b0@42.5-42.7', 'FALSO_DI1': USB + 'L@0-999,b0@36-36.3,b2@39.5-39.7,b0@46-46.3'}],
               [(28 + i * .4, k) for i, k in enumerate([F1, PGDN] + [BAIXO] * 10 + [ENTER])] + [(38, F1), (48, K)], 36),
    # na luta, um só: PS4, um Xbox ligado no meio, PS4 de novo e o genérico que estava parado, com o mapa dele no mksm.ini
    'historia': (62, [{**SO_MENU, 'MKSM_AUTO_HOLD': HISTORIA, 'FALSO_SDL': 'L@0-999,b9@53-53.3,b9@57-57.3', 'FALSO_AVISA': '54.2',
                       'FALSO_XBOX': 'L@54-999,200@55-55.3', 'FALSO_DI1': USB + 'L@0-999,b0@59-59.3',
                       'PS2X_PADG_00790006_QUADRADO': '5', 'PS2X_PADG_00790006_TRIANGULO': '8'}], [], 50),
    # o Xbox confirma o Ko-op (jogador 1) e o PS4 entra como 2; na luta os dois juntos; o Xbox desliga e o genérico assume o lugar dele
    'koop': (66, [{**SO_MENU, 'FALSO_XBOX': 'L@0-60.5,2@28-28.2,1000@30-30.2,1000@33-33.2,1000@38-38.2,' + toques(['10'] * 5, 48, 1.7) + ',100@58-58.3,100@59.5-59.8',
                   'FALSO_SDL': 'L@0-999,b9@25-25.3,b0@35-35.2,b10@58-58.3,b10@62.5-62.8', 'FALSO_DI1': USB + 'L@0-999,b4@62.5-62.8'}], [], 50),
    # dois jogos em Ko-op online: o anfitrião troca do PS4 para o genérico; o convidado liga um genérico no meio
    'online': (70, [{**SO_MENU, 'MKSM_ONLINE': 'hospedar:47877', 'MKSM_AUTO_HOLD': 'd@15-15.2,' + HISTORIA,
                     'FALSO_SDL': 'L@0-999,b9@63-63.3', 'FALSO_DI1': USB + 'L@0-999,b3@66-66.3'},
                    {'MKSM_ONLINE': 'entrar:127.0.0.1:47877', 'MKSM_AUTO_HOLD': 'x@23-23.2', 'FALSO_AVISA': '61.2',
                     'FALSO_XBOX': 'L@0-999,200@60-60.3', 'FALSO_DI1': USB + 'L@61-999,b3@64-64.3'}], [], 55),
}
ESPERADO = {  # {porta: o que chegou nela}, um dicionário por jogo; X, Start e baixo dos roteiros não contam
    'generico': [{1: ['CIMA', 'DIREITA', 'BAIXO', 'ESQUERDA'] * ('/1/' in m) + PS2, 2: []} for m in GENERICOS],
    'mapear': [{1: ['TRIANGULO', 'BAIXO', 'X', 'X'], 2: ['X']}],
    'historia': [{1: ['L1', 'R1', 'L1', 'QUADRADO'], 2: []}],
    'koop': [{1: ['L1', 'L1', 'L1'], 2: ['R1', 'R1']}],
    'online': [{1: ['L1', 'QUADRADO'], 2: []}, {1: ['R1', 'QUADRADO'], 2: []}],
}

user32 = ctypes.WinDLL('user32')


def janela(pid):
    achada = []

    def ve(h, _):
        dono = W.DWORD()
        user32.GetWindowThreadProcessId(h, ctypes.byref(dono))
        if dono.value == pid and user32.IsWindowVisible(h):
            achada.append(h)
        return True
    user32.EnumWindows(ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)(ve), 0)
    return achada[0] if achada else None


def tecla(pid, vk):  # direto para a janela: não precisa estar na frente
    h, scan = janela(pid), user32.MapVirtualKeyW(vk, 0) | (0x100 if 0x21 <= vk <= 0x2E else 0)
    user32.PostMessageW(h, 0x100, vk, 1 | scan << 16)
    time.sleep(.08)
    user32.PostMessageW(h, 0x101, vk, 1 | scan << 16 | 0xC0000000)


def abre(caso, i, extra):
    pasta = raiz / f'{caso}{i}'
    pasta.mkdir()
    (pasta / 'mksm.ini').write_text('')
    shutil.copytree(cartao, pasta / 'mc0')
    env = {k: v for k, v in os.environ.items() if not re.match(r'MKSM_(?!MODS)|PS2X_|FALSO_', k)}
    env.update({'MKSM_INI': str(pasta / 'mksm.ini'), 'MKSM_CARTAO': str(pasta / 'mc0'), 'MKSM_DIAG_CONTROLE': '1', 'MKSM_SKIP_INTRO': '1', 'MKSM_PAD_CLOCK': 'reads',
                'MKSM_ONLINE_TESTE': '1', 'PS2X_VOL_MASTER': '0', 'PS2X_SCALE': '1', 'PS2X_FXAA': '0', 'FALSO_SDL': 'n@0-0', **extra})
    return subprocess.Popen([bin_ / 'MKSM.exe', jogo / 'SLUS_210.87'], cwd=pasta, env=env, stdout=open(pasta / 'log.txt', 'wb'), stderr=subprocess.STDOUT)


def roda(lote):
    t0, ps = time.time(), {c: [] for c in lote}
    fila = sorted((t, c, vk) for c in lote for t, vk in CASOS[c][2])
    for i in range(4):  # um de cada caso por vez; o convidado do online abre depois do anfitrião
        for c in lote:
            if i < len(CASOS[c][1]):
                ps[c].append(abre(c, i, CASOS[c][1][i]))
        time.sleep(1)
    while any(p.poll() is None for v in ps.values() for p in v):
        if fila and time.time() - t0 >= fila[0][0]:
            _, c, vk = fila.pop(0)
            tecla(ps[c][0].pid, vk)
        for c in lote:
            for p in reversed(ps[c]):
                if time.time() - t0 >= CASOS[c][0] and p.poll() is None and (h := janela(p.pid)):
                    user32.PostMessageW(h, 0x10, 0, 0)  # WM_CLOSE
                    p.wait(20)
        time.sleep(.02)


def confere(caso):
    certo = True
    for i, portas in enumerate(ESPERADO[caso]):
        log, visto = ((raiz / f'{caso}{i}' / n).read_text(encoding='utf-8', errors='replace') for n in ('log.txt', 'controle.log'))
        for porta, quer in portas.items():
            tem, antes = [], []  # cada linha diz tudo o que está apertado: conta só o que entrou nela
            for t, p, linha in re.findall(r'^([\d.]+) porta (\d):(.*)', visto, re.M):
                if int(p) == porta:
                    tem += [b for b in linha.split() if b not in antes and float(t) >= CASOS[caso][3] - 1]
                    antes = linha.split()
            if caso not in ('generico', 'mapear'):  # misturados com o que passa os menus e as cenas
                tem = [b for b in tem if b not in ('X', 'START', 'BAIXO', 'v')]
            if tem != quer:
                certo = False
                print(f'     {caso}, jogo {i + 1}, porta {porta}: chegou {tem}, esperado {quer}')
        if caso == 'online' and (not re.search(r'hashes conferidos [1-9]', log) or re.search(r'dessincronias [1-9]', log)):
            certo = False
            print(f'     online, jogo {i + 1}: dessincronia, ou não conectou')
    if caso == 'mapear':
        ini = re.findall(r'^PS2X_PAD.*', (raiz / 'mapear0' / 'mksm.ini').read_text(encoding='utf-8', errors='replace'), re.M)
        if not {'PS2X_PADG_00790006_X=5', 'PS2X_PADG_00790006_TRIANGULO=7'} <= set(ini) or any('PADG' not in l for l in ini):
            certo = False
            print('     mapear: mksm.ini com', ini)
    print(('OK   ' if certo else 'ERRO ') + caso, flush=True)
    return certo


casos, erros = sys.argv[3:] or list(CASOS), 0
while casos:
    lote = []
    while casos and sum(len(CASOS[c][1]) for c in lote + casos[:1]) <= 4:
        lote.append(casos.pop(0))
    roda(lote)
    erros += sum([not confere(c) for c in lote])
print('logs em', raiz) if erros else shutil.rmtree(raiz, ignore_errors=True)
sys.exit(erros != 0)
