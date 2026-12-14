// Medidor de determinismo (PLANO_ONLINE.md, O1): hash da memória a cada leitura do controle 1, para comparar duas rodadas.
// Só o runtime inclui este arquivo (fora do ps2_runtime.h, para não recompilar o código gerado).
#pragma once
#include <cstdint>

namespace mksm_det
{
    // Memórias a medir; chamado uma vez, quando o runtime cria a memória.
    void registra(const uint8_t *ee, const uint8_t *scratchpad, const uint8_t *iop);
    // A cada leitura do controle 1 (o "quadro" do lockstep): grava os hashes e, nas leituras pedidas, a memória inteira.
    void quadro(uint64_t leitura);
    // Save state carregado: com o medidor ligado, a contagem de leituras recomeça do 0, para as duas rodadas contarem do mesmo
    // ponto (o load cai num tempo de relógio, não numa leitura fixa).
    void carregou();
    bool zeraLeituras(); // o controle pergunta a cada leitura (e zera o pedido)
}
