// Medidor de determinismo (PLANO_ONLINE.md, O1).
// MKSM_DET_LOG=<arquivo>: uma linha por leitura do controle 1: "leitura ee_jogo ee_runtime scratchpad iop" (hashes de 64 bits;
// ee_jogo = os 32 MB do PS2, ee_runtime = os 32 MB a mais que o runtime usa: textos traduzidos, doadores). Desligado, só um teste.
// MKSM_DET_DUMP_AT=<leituras separadas por vírgula>: grava det_ee_<k>.bin (64 MB) e det_iop_<k>.bin (2 MB) nessas leituras.
// Comparar duas rodadas: scripts/determinismo.py.
#include "mksm_determinismo.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace mksm_det
{
    namespace
    {
        constexpr size_t kEe = 64u * 1024u * 1024u, kEeJogo = 32u * 1024u * 1024u, kSpr = 16u * 1024u, kIop = 2u * 1024u * 1024u;
        const uint8_t *g_ee = nullptr, *g_spr = nullptr, *g_iop = nullptr;
        std::FILE *g_log = nullptr;
        const char *g_dumps = nullptr;
        bool g_ligado = false, g_zerar = false;

        // Quatro faixas independentes (a multiplicação de uma não espera a da outra): ~3 ms nos 64 MB.
        uint64_t hash(const uint8_t *p, size_t n)
        {
            uint64_t h[4] = {0x9E3779B97F4A7C15ull, 0xC2B2AE3D27D4EB4Full, 0x165667B19E3779F9ull, 0x27D4EB2F165667C5ull};
            for (size_t i = 0; i + 32 <= n; i += 32)
                for (int k = 0; k < 4; ++k)
                {
                    uint64_t w;
                    std::memcpy(&w, p + i + k * 8, 8);
                    h[k] = (h[k] ^ w) * 0x100000001B3ull;
                    h[k] ^= h[k] >> 31;
                }
            return h[0] ^ (h[1] * 3) ^ (h[2] * 5) ^ (h[3] * 7);
        }

        bool pedeDump(uint64_t leitura)
        {
            for (const char *c = g_dumps; c && *c;)
            {
                char *fim = nullptr;
                if (std::strtoull(c, &fim, 10) == leitura)
                    return true;
                c = fim && *fim == ',' ? fim + 1 : "";
            }
            return false;
        }

        void grava(const std::string &nome, const uint8_t *p, size_t n)
        {
            if (std::FILE *f = std::fopen(nome.c_str(), "wb"))
                std::fwrite(p, 1, n, f), std::fclose(f);
        }
    }

    void registra(const uint8_t *ee, const uint8_t *scratchpad, const uint8_t *iop)
    {
        g_ee = ee, g_spr = scratchpad, g_iop = iop;
        if (const char *arq = std::getenv("MKSM_DET_LOG"); arq && *arq && ee)
            g_log = std::fopen(arq, "w");
        g_dumps = std::getenv("MKSM_DET_DUMP_AT");
        g_ligado = g_log || g_dumps;
    }

    void carregou() { g_zerar = g_ligado; }
    bool zeraLeituras()
    {
        const bool z = g_zerar;
        g_zerar = false;
        return z;
    }

    void quadro(uint64_t leitura)
    {
        if (!g_ligado)
            return;
        if (g_log)
        {
            std::fprintf(g_log, "%llu %016llx %016llx %016llx %016llx\n", static_cast<unsigned long long>(leitura),
                         static_cast<unsigned long long>(hash(g_ee, kEeJogo)), static_cast<unsigned long long>(hash(g_ee + kEeJogo, kEe - kEeJogo)),
                         static_cast<unsigned long long>(g_spr ? hash(g_spr, kSpr) : 0u), static_cast<unsigned long long>(g_iop ? hash(g_iop, kIop) : 0u));
            if (leitura % 50u == 0u)
                std::fflush(g_log);
        }
        if (g_dumps && pedeDump(leitura))
        {
            grava("det_ee_" + std::to_string(leitura) + ".bin", g_ee, kEe);
            if (g_iop)
                grava("det_iop_" + std::to_string(leitura) + ".bin", g_iop, kIop);
        }
    }
}
