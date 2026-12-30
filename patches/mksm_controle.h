#pragma once
// Quem lê controle inclui este header e continua com os nomes do raylib: as macros do fim trocam as funções.
// Windows: o raylib lê pelo XInput e pelo DirectInput, e o DirectInput não entende um controle de PS4, PS5 ou Switch que a
// Steam (ou outro programa) pôs no modo completo: ele aparece ligado e nenhum botão chega. Esses são lidos pela SDL2.dll que já
// vem com o FFmpeg; os outros seguem no raylib (o GLFW conhece 94 modelos que a SDL2 não conhece).
// Linux: o raylib só olha os quatro primeiros aparelhos com eixos, e muitos não são controles (um PS4 conta como três, o
// touchpad do notebook e alguns mouses também): com dois PS4, o segundo ficava de fora. Aqui só os controles ocupam as vagas.
#include "ps2_host_backend.h"

namespace mksm_controle
{
    // MKSM_DIAG_CONTROLE=1 no mksm.ini: que aparelhos o jogo vê, de quem é cada um e o que chega em cada porta do jogo, em
    // controle.log ao lado do mksm.ini (no Windows o jogo não tem console). Em ps2_pad.cpp.
    extern const bool diag;
    void registra(const char *fmt, ...);
    void atualiza(); // thread da janela, logo depois de cada EndDrawing (é nele que o raylib lê os controles)
    bool ligado(int n);
    bool apertado(int n, int botao);
    bool apertouAgora(int n, int botao);
    float eixo(int n, int qual); // só os dois analógicos; L2 e R2 chegam como botões
    const char *nome(int n);
    // Genéricos (todos menos PS4, PS5, Switch e Xbox): a lista que diz onde fica cada botão pode errar, e cada modelo pode ter o
    // próprio mapa.
    constexpr int kModelos = 8;
    int modelo(int n);               // do controle n: 1 a kModelos; os outros, 0
    const char *nomeDoModelo(int m); // fabricante e produto, "00790006"; nullptr = ainda não apareceu (só a thread da janela)
#ifdef __linux__
    int evento(int n); // o /dev/input/event<N> do controle n (vibração), -1 = nenhum
#endif
}

#ifndef MKSM_CONTROLE_CPP
#define IsGamepadAvailable mksm_controle::ligado
#define IsGamepadButtonDown mksm_controle::apertado
#define IsGamepadButtonPressed mksm_controle::apertouAgora
#define GetGamepadAxisMovement mksm_controle::eixo
#define GetGamepadName mksm_controle::nome
#endif
