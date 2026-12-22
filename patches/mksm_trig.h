// Seno, cosseno e arco-tangente determinísticos (só soma, multiplicação, divisão e floor de float, exatos no IEEE-754): os
// da biblioteca do Linux (glibc) e os do Windows (MinGW) diferem na última casa, e no Ko-op online o Linux e o Windows
// dessincronizavam (PLANO_ONLINE.md O2, §3 item 5). Usados pelos stubs do jogo (__kernel_sinf/cosf, sceVu0Rot*, ecossin) e
// pelo RPG. Erro máximo: 5e-9 no seno e no cosseno perto de ±pi/2 (o polinômio) mais a redução, ~2e-6 rad no arco-tangente.
// Só o runtime inclui (fora do ps2_runtime.h).
#pragma once
#include <cmath>
#include <cstdlib>

namespace mksm_trig
{
    constexpr float kPi = 3.14159265358979f, kMeioPi = 1.57079632679490f, kDoisPi = 6.28318530717959f;

    inline float reduz(float x) { return x - std::floor(x * (1.0f / kDoisPi) + 0.5f) * kDoisPi; } // [-pi, pi]

    inline float seno(float x)
    {
        x = reduz(x);
        if (x > kMeioPi) x = kPi - x;
        else if (x < -kMeioPi) x = -kPi - x; // [-pi/2, pi/2]
        const float x2 = x * x;
        return x * (1.0f + x2 * (-1.0f / 6.0f + x2 * (1.0f / 120.0f + x2 * (-1.0f / 5040.0f + x2 * (1.0f / 362880.0f + x2 * (-1.0f / 39916800.0f + x2 * (1.0f / 6227020800.0f)))))));
    }

    inline float cosseno(float x)
    {
        x = std::fabs(reduz(x));
        float sinal = 1.0f;
        if (x > kMeioPi) x = kPi - x, sinal = -1.0f; // cos(x) = -cos(pi - x)
        const float x2 = x * x;
        return sinal * (1.0f + x2 * (-0.5f + x2 * (1.0f / 24.0f + x2 * (-1.0f / 720.0f + x2 * (1.0f / 40320.0f + x2 * (-1.0f / 3628800.0f + x2 * (1.0f / 479001600.0f)))))));
    }

    inline float atanPoli(float z) // |z| <= 1
    {
        const float z2 = z * z;
        return z * (0.99997726f + z2 * (-0.33262347f + z2 * (0.19354346f + z2 * (-0.11643287f + z2 * (0.05265332f + z2 * -0.01172120f)))));
    }

    inline float atan2(float y, float x)
    {
        if (x == 0.0f && y == 0.0f) return 0.0f;
        const float ax = std::fabs(x), ay = std::fabs(y);
        float a = ax >= ay ? atanPoli(ay / ax) : kMeioPi - atanPoli(ax / ay);
        if (x < 0.0f) a = kPi - a;
        return y < 0.0f ? -a : a;
    }

    inline float atan(float z) { return atan2(z, 1.0f); }

    // Nos stubs do jogo: no modo determinístico (o online: MKSM_DETERMINISTICO=1), as de cima; fora dele, as da biblioteca do
    // PC, como sempre (as de cima custam o dobro de um sinf da glibc, ~12 contra ~6 ns por seno + cosseno, e o jogo offline não
    // pode ficar mais lento nem mudar).
    inline bool modoDeterministico()
    {
        static const bool on = [] { const char *v = std::getenv("MKSM_DETERMINISTICO"); return v && *v == '1'; }();
        return on;
    }
    inline float senoJogo(float x) { return modoDeterministico() ? seno(x) : std::sin(x); }
    inline float cossenoJogo(float x) { return modoDeterministico() ? cosseno(x) : std::cos(x); }
    inline float atanJogo(float z) { return modoDeterministico() ? atan(z) : std::atan(z); }
    inline float atan2Jogo(float y, float x) { return modoDeterministico() ? atan2(y, x) : std::atan2(y, x); }
}
