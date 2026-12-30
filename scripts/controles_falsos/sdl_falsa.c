// SDL2.dll de mentira: um controle de PS4 sem fio (o que o jogo lê pela SDL2).
// FALSO_SDL="L@0-999,b0@30-30.3,e0+@32-33": b<n> = SDL_GameControllerButton (0 X, 1 bola, 2 quadrado, 3 triângulo, 4 share, 6 options, 7 L3,
// 8 R3, 9 L1, 10 R1, 11 a 14 cima, baixo, esquerda, direita), e<n>+ ou e<n>- = eixo no máximo (0 e 1 analógico esquerdo, 4 L2, 5 R2).
#include "roteiro.h"
static char R[8192];
static int ligado, numero = 6, controle;
static int tem(char tipo, int n, const char *sinal)
{
    char k[16];
    snprintf(k, sizeof k, "%c%d%s", tipo, n, sinal);
    return ligado && vale(R, k);
}
EXPORTA void SDL_SetMainReady(void) {}
EXPORTA int SDL_SetHint(const char *nome, const char *valor) { (void)nome, (void)valor; return 1; }
EXPORTA int SDL_Init(uint32_t partes) { (void)partes; GetEnvironmentVariableA("FALSO_SDL", R, sizeof R); return 0; }
EXPORTA int SDL_PollEvent(uint32_t *e)
{
    if (vale(R, "L") == ligado)
        return 0;
    ligado = !ligado;
    e[0] = ligado ? 0x653 : 0x654, e[1] = 0, e[2] = ligado ? 0 : (uint32_t)numero; // chegou: a posição na lista; saiu: o número dele
    numero += ligado;
    return 1;
}
EXPORTA void *SDL_GameControllerOpen(int i) { return i == 0 ? &controle : 0; }
EXPORTA void *SDL_GameControllerFromInstanceID(int32_t i) { return i == numero ? &controle : 0; }
EXPORTA void SDL_GameControllerClose(void *c) { (void)c; }
EXPORTA uint16_t SDL_GameControllerGetVendor(void *c) { (void)c; return 0x054C; }
EXPORTA uint16_t SDL_GameControllerGetProduct(void *c) { (void)c; return 0x09CC; }
EXPORTA uint8_t SDL_GameControllerGetButton(void *c, int b) { (void)c; return (uint8_t)tem('b', b, ""); }
EXPORTA int16_t SDL_GameControllerGetAxis(void *c, int e) { (void)c; return tem('e', e, "+") ? 32767 : tem('e', e, "-") ? -32768 : 0; }
