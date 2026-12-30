// xinput1_4.dll de mentira: um controle de Xbox.
// FALSO_XBOX="L@0-999,1000@30-30.3,x+@32-33": em hexadecimal, o botão do XInput (1000 A, 2000 B, 4000 X, 8000 Y, 100 LB, 200 RB, 40 L3, 80 R3,
// 10 start, 20 back, 1 2 4 8 = cima, baixo, esquerda, direita); x+ x- y+ y- = analógico esquerdo.
#include "roteiro.h"
typedef struct { WORD botoes; BYTE l2, r2; SHORT lx, ly, rx, ry; } Gamepad;
typedef struct { DWORD pacote; Gamepad g; } Estado;
typedef struct { BYTE tipo, subtipo; WORD opcoes; Gamepad g; WORD vibra[2]; } Capacidades;
static char R[8192];
static DWORD le(DWORD i, Gamepad *g)
{
    static int lido;
    if (!lido)
        lido = 1, GetEnvironmentVariableA("FALSO_XBOX", R, sizeof R);
    memset(g, 0, sizeof *g);
    if (i != 0 || !vale(R, "L"))
        return ERROR_DEVICE_NOT_CONNECTED;
    for (unsigned b = 1; b <= 0x8000; b <<= 1)
    {
        char k[8];
        snprintf(k, sizeof k, "%x", b);
        g->botoes |= vale(R, k) ? (WORD)b : 0;
    }
    g->lx = vale(R, "x+") ? 32767 : vale(R, "x-") ? -32768 : 0;
    g->ly = vale(R, "y+") ? 32767 : vale(R, "y-") ? -32768 : 0;
    return 0;
}
EXPORTA DWORD WINAPI XInputGetState(DWORD i, Estado *s) { s->pacote = GetTickCount(); return le(i, &s->g); }
EXPORTA DWORD WINAPI XInputGetCapabilities(DWORD i, DWORD opcoes, Capacidades *c)
{
    Gamepad g;
    (void)opcoes;
    memset(c, 0, sizeof *c);
    c->tipo = c->subtipo = 1, c->g.botoes = 0xF3FF, c->g.l2 = c->g.r2 = 255;
    return le(i, &g);
}
