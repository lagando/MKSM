#!/usr/bin/env python3
"""Testa os controles no Linux sem nenhum ligado: o kernel cria os de mentira (/dev/uinput), com o nome, os números e os botões dos
de verdade (um PS4 traz junto o sensor de movimento e o touchpad), e o controle.log (MKSM_DIAG_CONTROLE=1) diz o que chegou em cada
porta. Cada jogo vê só os controles dele. Até três partidas por vez, ~3 min ao todo; diz OK ou ERRO de cada caso (ARQUITETURA.md §6).

uso: python scripts/teste_controles_linux.py <ps2EntryRunner> <pasta do jogo, com o SLUS_210.87> [caso ...]
Precisa do python-evdev, do bwrap, de poder escrever em /dev/uinput e de um cartão com um save (sem save, os menus têm outra ordem):
o mc0 da pasta do jogo, ou CARTAO=<pasta>; ele é copiado, o de verdade não muda. Sem outra coisa pesada rodando: num engasgo um toque
de 0,3 s some. O de Windows é o teste_controles.py, com os mesmos casos.
"""
import os, re, shutil, signal, struct, subprocess, sys, tempfile, threading, time
from pathlib import Path

if len(sys.argv) < 3:
    sys.exit(__doc__)
from evdev import AbsInfo, UInput, ecodes as e

exe, jogo = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
cartao = Path(os.environ.get('CARTAO', jogo / 'mc0'))
if not any(cartao.glob('BASLUS-*')):
    sys.exit(f'{cartao}: sem nenhum save. Use CARTAO=<pasta de um cartão com um save>.')
raiz = Path(tempfile.mkdtemp(prefix='controles_'))
real = raiz / 'input'  # onde o jogo, na caixa dele, enxerga o /dev/input de verdade
real.mkdir()

BYTE, CURTO, GATILHO, CHAPEU = AbsInfo(128, 0, 255, 0, 0, 0), AbsInfo(0, -32768, 32767, 16, 128, 0), AbsInfo(0, 0, 255, 0, 0, 0), AbsInfo(0, -1, 1, 0, 0, 0)
DEDOS = [e.BTN_LEFT, e.BTN_TOOL_FINGER, e.BTN_TOUCH]
PAD = [e.BTN_SOUTH, e.BTN_EAST, e.BTN_NORTH, e.BTN_WEST, e.BTN_TL, e.BTN_TR, e.BTN_SELECT, e.BTN_START, e.BTN_MODE, e.BTN_THUMBL, e.BTN_THUMBR]


def eixos(tipo, *codigos):
    return [(c, tipo) for c in codigos] + [(e.ABS_HAT0X, CHAPEU), (e.ABS_HAT0Y, CHAPEU)]


VIBRA = {e.EV_FF: [e.FF_RUMBLE]}
XBOX = {e.EV_KEY: PAD, e.EV_ABS: eixos(CURTO, e.ABS_X, e.ABS_Y, e.ABS_RX, e.ABS_RY) + [(e.ABS_Z, GATILHO), (e.ABS_RZ, GATILHO)], **VIBRA}
USB = {e.EV_KEY: list(range(0x120, 0x12c)), e.EV_ABS: eixos(BYTE, 0, 1, 2, 3, 5)}  # hid-generic: os botões só em ordem
PS4 = 'Wireless Controller', 5, 0x054c, 0x09cc, 0x8100
# tipo: [(nome, barramento, fabricante, produto, versão, o que tem)], na ordem em que o kernel cria
TIPOS = {
    'ps4': [(*PS4, {e.EV_KEY: PAD + [e.BTN_TL2, e.BTN_TR2], e.EV_ABS: eixos(BYTE, e.ABS_X, e.ABS_Y, e.ABS_RX, e.ABS_RY) + [(e.ABS_Z, GATILHO), (e.ABS_RZ, GATILHO)], **VIBRA}),
            (PS4[0] + ' Motion Sensors', *PS4[1:], {e.EV_ABS: [(c, CURTO) for c in range(6)]}),
            (PS4[0] + ' Touchpad', *PS4[1:], {e.EV_KEY: DEDOS, e.EV_ABS: [(e.ABS_X, CURTO), (e.ABS_Y, CURTO)]})],
    'xbox': [('Microsoft X-Box 360 pad', 3, 0x045e, 0x028e, 0x0110, XBOX)],
    'usb': [('DragonRise Inc.   Generic   USB  Joystick  ', 3, 0x0079, 0x0006, 0x0110, USB)],
    # quatro que o GLFW não conhece: um USB comum (com uma parte sem eixos do mesmo nome), um que imita o de Xbox, um Bluetooth de celular e
    # o PS5 Edge
    'novo': [('USB Gamepad ', 3, 0x1234, 0x5678, 0x0110, {e.EV_KEY: [e.KEY_A]}), ('USB Gamepad ', 3, 0x1234, 0x5678, 0x0110, USB)],
    'novo_xbox': [('Generic X-Box pad', 3, 0x2fff, 0x1001, 0x0114, XBOX)],
    'novo_bt': [('Gamepad BT', 5, 0x2fff, 0x2002, 0x0100, {e.EV_KEY: PAD + [e.BTN_TL2, e.BTN_TR2], e.EV_ABS: eixos(BYTE, 0, 1, 2, 5) + [(e.ABS_GAS, GATILHO), (e.ABS_BRAKE, GATILHO)]})],
    'edge': [('DualSense Edge Wireless Controller', 5, 0x054c, 0x0df2, 0x8100, {e.EV_KEY: PAD + [e.BTN_TL2, e.BTN_TR2], e.EV_ABS: eixos(BYTE, e.ABS_X, e.ABS_Y, e.ABS_RX, e.ABS_RY) + [(e.ABS_Z, GATILHO), (e.ABS_RZ, GATILHO)], **VIBRA}),
             ('DualSense Edge Wireless Controller Motion Sensors', 5, 0x054c, 0x0df2, 0x8100, {e.EV_ABS: [(c, CURTO) for c in range(6)]})],
    # não são controles, mas têm eixos: o touchpad de um notebook e a parte "teclado" de um mouse, com botão de volume
    'notebook': [('ELAN Touchpad', 0x18, 0x04f3, 0x3050, 0x0100, {e.EV_KEY: DEDOS, e.EV_ABS: [(e.ABS_X, CURTO), (e.ABS_Y, CURTO)]}),
                 ('Gaming Mouse Keyboard', 3, 0x0951, 0x16e4, 0x0111, {e.EV_KEY: [e.KEY_A, e.KEY_B], e.EV_ABS: [(e.ABS_VOLUME, CURTO)]})],
}
SEDE = dict(X=e.BTN_SOUTH, CIRCULO=e.BTN_EAST, QUADRADO=e.BTN_X, TRIANGULO=e.BTN_Y, L1=e.BTN_TL, R1=e.BTN_TR, SELECT=e.BTN_SELECT, START=e.BTN_START)
EM_ORDEM = {b: 0x120 + i for i, b in enumerate('TRIANGULO CIRCULO X QUADRADO L1 R1 L2 R2 SELECT START'.split())}
SONY = {**SEDE, 'QUADRADO': e.BTN_WEST, 'TRIANGULO': e.BTN_NORTH, 'L2': e.BTN_TL2, 'R2': e.BTN_TR2}
BOTOES = {'ps4': SONY, 'edge': SONY, 'xbox': SEDE, 'novo_xbox': SEDE,
          'novo_bt': {**SEDE, 'L2': e.BTN_TL2, 'R2': e.BTN_TR2}, 'usb': EM_ORDEM, 'novo': EM_ORDEM}
CHAPEUS = {'CIMA': (e.ABS_HAT0Y, -1), 'DIREITA': (e.ABS_HAT0X, 1), 'BAIXO': (e.ABS_HAT0Y, 1), 'ESQUERDA': (e.ABS_HAT0X, -1)}
TUDO = [*CHAPEUS, *'TRIANGULO CIRCULO QUADRADO L1 R1 L2 R2 SELECT X START'.split()]


class Controle:
    """Um controle de mentira. O jogo o vê por um atalho em `entrada`, a pasta que é o /dev/input dele."""
    def __init__(self, tipo, entrada):
        self.tipo, self.entrada, self.motor, self.forca = tipo, entrada, [], {}
        self.nos = [UInput(tem, nome, fab, prod, ver, bar) for nome, bar, fab, prod, ver, tem in TIPOS[tipo]]
        self.no = self.nos[1 if tipo == 'novo' else 0]  # o dos botões
        if e.EV_FF in TIPOS[tipo][0][5]:
            threading.Thread(target=self.escuta, daemon=True).start()
        time.sleep(.2)  # o udev dá a permissão
        for no in self.nos:
            os.symlink(real / Path(no.device.path).name, entrada / Path(no.device.path).name)

    def escuta(self):  # guarda em motor o que o jogo manda: True quando liga, False quando para
        try:
            for ev in self.no.read_loop():
                if ev.type == e.EV_UINPUT and ev.code == e.UI_FF_UPLOAD:
                    pedido = self.no.begin_upload(ev.value)
                    pedido.retval = 0
                    self.forca[pedido.effect.id] = pedido.effect.u.ff_rumble_effect.strong_magnitude > 0
                    self.no.end_upload(pedido)
                elif ev.type == e.EV_UINPUT and ev.code == e.UI_FF_ERASE:
                    pedido = self.no.begin_erase(ev.value)
                    pedido.retval = 0
                    self.no.end_erase(pedido)
                elif ev.type == e.EV_FF and ev.code in self.forca and (liga := bool(ev.value and self.forca[ev.code])) != (self.motor or [False])[-1]:
                    self.motor.append(liga)
        except OSError:
            pass  # desligado

    def aperta(self, botao, sim):
        if botao in CHAPEUS:
            self.no.write(e.EV_ABS, CHAPEUS[botao][0], CHAPEUS[botao][1] * sim)
        elif botao in BOTOES[self.tipo]:
            self.no.write(e.EV_KEY, BOTOES[self.tipo][botao], sim)
        else:  # L2 e R2 que são eixos
            self.no.write(e.EV_ABS, e.ABS_Z if botao == 'L2' else e.ABS_RZ, 255 * sim)
        self.no.syn()

    def desliga(self):
        for no in self.nos:
            (self.entrada / Path(no.device.path).name).unlink(missing_ok=True)
            no.close()


class Vibracao:
    """Liga a vibração nas opções e a aciona numa porta, na memória do PS2 dentro do jogo (tabela em 0x651ED0)."""
    def __init__(self, pid):
        while 'bwrap' in Path(f'/proc/{pid}/comm').read_text():
            pid = int(Path(f'/proc/{pid}/task/{pid}/children').read_text().split()[0])
        self.mem = open(f'/proc/{pid}/mem', 'r+b', buffering=0)
        elf = (jogo / 'SLUS_210.87').read_bytes()
        tabela, partes = struct.unpack_from('<I', elf, 0x1c)[0], struct.unpack_from('<H', elf, 0x2c)[0]
        rotina = 0x2735E0  # a que manda a vibração: serve para achar onde a memória do PS2 começa
        for _, onde, ini, _, tam, _, _, _ in struct.iter_unpack('<8I', elf[tabela:tabela + 32 * partes]):
            if ini <= rotina < ini + tam:
                codigo = elf[onde + rotina - ini:][:64]
        for linha in Path(f'/proc/{pid}/maps').read_text().splitlines():
            ini, fim = (int(x, 16) for x in linha.split()[0].split('-'))
            for a in range(ini, fim, 8 << 20) if 'rw' in linha and 32 << 20 <= fim - ini <= 2 << 30 and '/dev/' not in linha else ():
                try:
                    self.mem.seek(a)
                    k = self.mem.read(min((8 << 20) + 64, fim - a)).find(codigo)
                except OSError:  # memória da placa de vídeo
                    break
                if k >= 0:
                    self.base = a + k - rotina
                    return

    def aciona(self, porta):
        for onde, valor in ((0x651EC4, b'\x03\0\0\0'), (0x651ED0 + 8 * (porta - 1), bytes([1, 200, 0, 0, 0, 0, 50, 0]))):  # 50 quadros
            self.mem.seek(self.base + onde)
            self.mem.write(valor)


def toques(controle, lista, t0, passo):
    return [(t0 + i * passo, controle, b) for i, b in enumerate(lista)]


# Menus pelo roteiro do próprio jogo (MKSM_AUTO_HOLD, no relógio das leituras do controle); a luta começa perto dos 45 s.
PULA = ','.join(f'x@{t}-{t}.2,s@{t + 1}.5-{t + 1}.7,s@{t + 2}-{t + 2}.2' for t in range(36, 60, 3))
HISTORIA = 'x@17-17.2,x@21-21.2,d@28-28.2,x@32-32.2,' + PULA
SO_MENU = {'MKSM_AUTO_PAD': 'xs', 'MKSM_AUTO_PAD_UNTIL': '14'}  # passa os avisos até o menu principal (~27 s)
KOOP = [(28, 'A', 'BAIXO'), (30, 'A', 'X'), (33, 'A', 'X'), (35, 'B', 'X'), (38, 'A', 'X'), *toques('A', ['START'] * 5, 48, 1.7)]  # A confirma (jogador 1), B entra
# caso: (segundos, [(variáveis, {controle: (tipo, liga em, desliga em)}, [(segundo, controle ou 'motor', botão ou porta)]) de cada jogo], desde quando conferir)
CASOS = {
    'todos_os_botoes': (43, [(SO_MENU, {'A': (tipo, 0, 0)}, toques('A', TUDO, 29, .7)) for tipo in ('edge', 'novo', 'novo_xbox', 'novo_bt')], 26),
    # com o PS4 ligado, põe o X no primeiro botão do genérico: só o genérico muda
    'mapear': (47, [({**SO_MENU, 'MKSM_GFX_SCRIPT': '28f,28.4e,' + ','.join(f'{28.8 + .4 * i:.1f}d' for i in range(10)) + ',32.8x,38c'},
                     {'A': ('ps4', 0, 0), 'B': ('usb', 0, 0)}, [(26, 'A', 'L1'), (36, 'B', 'TRIANGULO'), (39.5, 'B', 'X'), (41, 'A', 'BAIXO'), (42.5, 'A', 'X')])], 36),
    # na luta, um só: PS4, um Xbox ligado no meio, o genérico que estava parado, com o mapa dele no mksm.ini, e o PS4 desligado e ligado de novo
    'historia': (68, [({**SO_MENU, 'MKSM_AUTO_HOLD': HISTORIA, 'PS2X_PADG_00790006_QUADRADO': '5', 'PS2X_PADG_00790006_TRIANGULO': '8'},
                       {'N': ('notebook', 0, 0), 'A': ('ps4', 0, 60), 'B': ('xbox', 54, 0), 'C': ('usb', 0, 0), 'D': ('ps4', 62, 0)},
                       [(53, 'A', 'L1'), (55, 'motor', 1), (55.3, 'B', 'R1'), (57, 'A', 'L1'), (57.3, 'motor', 1), (59.5, 'C', 'TRIANGULO'), (64, 'D', 'R1'), (65, 'motor', 1)])], 50),
    # na luta os dois juntos; o Xbox desliga e o genérico assume o lugar dele
    'koop': (67, [(SO_MENU, {'A': ('xbox', 0, 60.5), 'B': ('ps4', 0, 0), 'C': ('usb', 0, 0)}, [(25, 'B', 'L1'), *KOOP, (58, 'A', 'L1'), (58, 'B', 'R1'), (59.5, 'A', 'L1'), (62.5, 'B', 'R1'), (62.5, 'C', 'L1')])], 50),
    # dois PS4 num notebook: são oito aparelhos com eixos, e o raylib só olha quatro
    'dois_ps4': (67, [(SO_MENU, {'N': ('notebook', 0, 0), 'A': ('ps4', 0, 0), 'B': ('ps4', 0, 0)}, [*KOOP, (58, 'A', 'L1'), (58, 'B', 'R1'), (59.5, 'motor', 1), (62.5, 'motor', 2)])], 50),
    # dois jogos em Ko-op online: o anfitrião troca do PS4 para o genérico; o convidado liga um genérico no meio
    'online': (72, [({**SO_MENU, 'MKSM_ONLINE': 'hospedar:47877', 'MKSM_AUTO_HOLD': 'd@15-15.2,' + HISTORIA}, {'A': ('ps4', 0, 0), 'B': ('usb', 0, 0)}, [(63, 'A', 'L1'), (66, 'B', 'QUADRADO')]),
                    ({'MKSM_ONLINE': 'entrar:127.0.0.1:47877', 'MKSM_AUTO_HOLD': 'x@23-23.2'}, {'A': ('xbox', 0, 0), 'B': ('usb', 61, 0)}, [(60, 'A', 'R1'), (64, 'B', 'QUADRADO')])], 55),
}
ESPERADO = {  # {porta: o que chegou nela}, um dicionário por jogo; X, Start e baixo dos roteiros não contam
    'todos_os_botoes': [{1: TUDO, 2: []}] * 4,
    'mapear': [{1: ['TRIANGULO', 'BAIXO', 'X'], 2: []}],
    'historia': [{1: ['L1', 'R1', 'L1', 'QUADRADO', 'R1'], 2: []}],
    'koop': [{1: ['L1', 'L1', 'L1'], 2: ['R1', 'R1']}],
    'dois_ps4': [{1: ['L1'], 2: ['R1']}],
    'online': [{1: ['L1', 'QUADRADO'], 2: []}, {1: ['R1', 'QUADRADO'], 2: []}],
}
MOTORES = {  # quem vibrou, e parou
    'historia': {'A': [True, False] * 2, 'B': [True, False], 'D': [True, False]},  # aos 55,3 s a troca é no meio: para num e segue no outro
    'dois_ps4': {'A': [True, False], 'B': [True, False]},
}


def abre(caso, i):
    pasta = raiz / f'{caso}{i}'
    entrada = pasta / 'input'
    entrada.mkdir(parents=True)
    (pasta / 'mksm.ini').write_text('')
    shutil.copytree(cartao, pasta / 'mc0')
    env = {k: v for k, v in os.environ.items() if not re.match(r'MKSM_(?!MODS)|PS2X_', k)}
    env.update({'MKSM_INI': str(pasta / 'mksm.ini'), 'MKSM_CARTAO': str(pasta / 'mc0'), 'MKSM_DIAG_CONTROLE': '1', 'MKSM_SKIP_INTRO': '1', 'MKSM_PAD_CLOCK': 'reads',
                'MKSM_ONLINE_TESTE': '1', 'PS2X_VOL_MASTER': '0', 'PS2X_SCALE': '1', 'PS2X_FXAA': '0', **CASOS[caso][1][i][0]})
    caixa = ['bwrap', '--dev-bind', '/', '/', '--dev-bind', '/dev/input', real, '--bind', entrada, '/dev/input', '--die-with-parent', '--']
    return entrada, lambda: subprocess.Popen([*caixa, exe, jogo / 'SLUS_210.87'], cwd=pasta, env=env, stdout=open(pasta / 'log.txt', 'wb'), stderr=subprocess.STDOUT)


def roda(caso, i, motores):  # um jogo, numa thread; o convidado do online abre depois do anfitrião
    time.sleep(i)
    dura, jogos, _ = CASOS[caso]
    _, ligados, roteiro = jogos[i]
    fatos = [(liga, 'liga', c, tipo) for c, (tipo, liga, _) in ligados.items()] + [(sai, 'desliga', c, None) for c, (_, _, sai) in ligados.items() if sai]
    for t, c, b in roteiro:
        fatos += [(t, 'motor', c, b)] if c == 'motor' else [(t, 'aperta', c, b), (t + .3, 'solta', c, b)]
    fatos += [(min(t for t, que, _, _ in fatos if que == 'motor') - 20, 'acha', None, None)] if any(f[1] == 'motor' for f in fatos) else []
    fatos.sort(key=lambda f: f[0])
    entrada, comeca = abre(caso, i)
    controles, vibracao = {}, None
    while fatos and fatos[0][0] == 0:
        _, _, c, tipo = fatos.pop(0)
        controles[c] = Controle(tipo, entrada)
    p, t0 = comeca(), time.time()
    while time.time() - t0 < dura and p.poll() is None:
        while fatos and time.time() - t0 >= fatos[0][0]:
            _, que, c, x = fatos.pop(0)
            if que == 'liga':
                controles[c] = Controle(x, entrada)
            elif que == 'desliga':
                controles[c].desliga()
            elif que == 'acha':  # leva um segundo ou dois: antes, enquanto ninguém aperta nada
                vibracao = Vibracao(p.pid)
            elif que == 'motor':
                vibracao.aciona(x)
            else:
                controles[c].aperta(x, que == 'aperta')
        time.sleep(.005)
    motores[caso, i] = {c: list(x.motor) for c, x in controles.items()}
    p.send_signal(signal.SIGTERM)
    try:
        p.wait(20)
    except subprocess.TimeoutExpired:
        p.kill()
    for c, x in controles.items():
        if not ligados[c][2]:
            x.desliga()


def confere(caso, motores):
    certo = True
    for i, portas in enumerate(ESPERADO[caso]):
        log, visto = ((raiz / f'{caso}{i}' / n).read_text(encoding='utf-8', errors='replace') for n in ('log.txt', 'controle.log'))
        for porta, quer in portas.items():
            tem, antes = [], []  # cada linha diz tudo o que está apertado: conta só o que entrou nela
            for t, p, linha in re.findall(r'^([\d.]+) porta (\d):(.*)', visto, re.M):
                if int(p) == porta:
                    tem += [b for b in linha.split() if b not in antes and float(t) >= CASOS[caso][2] - 1]
                    antes = linha.split()
            if caso not in ('todos_os_botoes', 'mapear'):  # misturados com o que passa os menus e as cenas
                tem = [b for b in tem if b not in ('X', 'START', 'BAIXO', 'v')]
            if tem != quer:
                certo = False
                print(f'     {caso}, jogo {i + 1}, porta {porta}: chegou {tem}, esperado {quer}')
        for c, quer in MOTORES.get(caso, {}).items():
            if motores[caso, i][c] != quer:
                certo = False
                print(f'     {caso}, motor do controle {c}: {motores[caso, i][c]}, esperado {quer}')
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


casos, erros, motores = sys.argv[3:] or list(CASOS), 0, {}
while casos:
    lote = []
    while casos and (not lote or sum(len(CASOS[c][1]) for c in lote + casos[:1]) <= 3):  # com quatro na luta, a fase carrega tarde demais
        lote.append(casos.pop(0))
    fios = [threading.Thread(target=roda, args=(c, i, motores)) for c in lote for i in range(len(CASOS[c][1]))]
    for f in fios:
        f.start()
    for f in fios:
        f.join()
    erros += sum([not confere(c, motores) for c in lote])
print('logs em', raiz) if erros else shutil.rmtree(raiz, ignore_errors=True)
sys.exit(erros != 0)
