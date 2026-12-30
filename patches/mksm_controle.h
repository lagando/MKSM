#pragma once
// Controles no Windows. O raylib lê pelo XInput e pelo DirectInput, e o DirectInput não entende um controle de PS4, PS5 ou
// Switch que a Steam (ou outro programa) pôs no modo completo: ele aparece ligado e nenhum botão chega. Esses são lidos pela
// SDL2.dll que já vem com o FFmpeg; os outros seguem no raylib (o GLFW conhece 94 modelos que a SDL2 não conhece).
// Quem lê controle inclui este header e continua com os nomes do raylib: as macros do fim trocam as funções. No Linux o
// raylib lê todos, e nada muda.
#include "ps2_host_backend.h"

namespace mksm_controle
{
    // MKSM_DIAG_CONTROLE=1 no mksm.ini: que aparelhos o jogo vê, de quem é cada um e o que chega em cada porta do jogo, em
    // controle.log ao lado do mksm.ini (no Windows o jogo não tem console). Em ps2_pad.cpp.
    extern const bool diag;
    void registra(const char *fmt, ...);
#ifdef _WIN32
    void atualiza(); // thread da janela, logo depois de cada EndDrawing (é nele que o raylib lê os controles)
    bool ligado(int n);
    bool apertado(int n, int botao);
    bool apertouAgora(int n, int botao);
    float eixo(int n, int qual); // só os dois analógicos; L2 e R2 chegam como botões
    const char *nome(int n);
    // Genéricos: os lidos pelo DirectInput. A lista que diz onde fica cada botão pode errar, e cada modelo pode ter o próprio mapa.
    constexpr int kModelos = 8;
    int modelo(int n);               // do controle n: 1 a kModelos; os outros (PS4, PS5, Switch, Xbox), 0
    const char *nomeDoModelo(int m); // fabricante e produto, "00790006"; nullptr = ainda não apareceu (só a thread da janela)
#else
    inline void atualiza() {}
    constexpr int kModelos = 0;
    inline int modelo(int) { return 0; }
    inline const char *nomeDoModelo(int) { return nullptr; }
#endif
}

#if defined(_WIN32) && !defined(MKSM_CONTROLE_CPP)
#define IsGamepadAvailable mksm_controle::ligado
#define IsGamepadButtonDown mksm_controle::apertado
#define IsGamepadButtonPressed mksm_controle::apertouAgora
#define GetGamepadAxisMovement mksm_controle::eixo
#define GetGamepadName mksm_controle::nome
#endif
