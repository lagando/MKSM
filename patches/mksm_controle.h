#pragma once
// Controles no Windows. O raylib lê pelo XInput e pelo DirectInput, e o DirectInput não entende um controle de PS4, PS5 ou
// Switch que a Steam (ou outro programa) pôs no modo completo: ele aparece ligado e nenhum botão chega. Esses são lidos pela
// SDL2.dll que já vem com o FFmpeg; os outros seguem no raylib (o GLFW conhece 94 modelos que a SDL2 não conhece).
// Quem lê controle inclui este header e continua com os nomes do raylib: as macros do fim trocam as funções. No Linux o
// raylib lê todos, e nada muda.
#include "ps2_host_backend.h"

namespace mksm_controle
{
#ifdef _WIN32
    void atualiza(); // thread da janela, logo depois de cada EndDrawing (é nele que o raylib lê os controles)
    bool ligado(int n);
    bool apertado(int n, int botao);
    bool apertouAgora(int n, int botao);
    float eixo(int n, int qual); // só os dois analógicos; L2 e R2 chegam como botões
    const char *nome(int n);
#else
    inline void atualiza() {}
#endif
}

#if defined(_WIN32) && !defined(MKSM_CONTROLE_CPP)
#define IsGamepadAvailable mksm_controle::ligado
#define IsGamepadButtonDown mksm_controle::apertado
#define IsGamepadButtonPressed mksm_controle::apertouAgora
#define GetGamepadAxisMovement mksm_controle::eixo
#define GetGamepadName mksm_controle::nome
#endif
