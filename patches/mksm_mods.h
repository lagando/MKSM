// Pasta de mod do GAMEDATA.WAD (PLANO_LUTADORES_NOVOS.md L1): mods/wad/<ID>.bin substitui a entrada <ID> do WAD, de
// qualquer tamanho, sem mexer nos arquivos do jogo. Só o stub do CD (Kernel/Stubs) usa; fora do ps2_runtime.h.
#pragma once
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>

namespace mksm_mods
{
    // Setores a reservar depois deste arquivo do disco (0 se não for um pedaço do WAD ou não há mods).
    uint32_t setoresExtras(const std::string &nomeMinusculo);
    // O stub registrou o arquivo no disco virtual (setor inicial e tamanho).
    void registra(const std::string &nomeMinusculo, uint32_t baseLbn, uint32_t setores, uint64_t bytes);
    // Leitura de setores da área de mod (depois de um pedaço do WAD); false se não for dela.
    bool le(uint32_t lbn, uint8_t *dst, size_t bytes);
    // Depois de uma leitura do disco: se trouxe o índice do WAD, aponta as entradas com mod para a área de mod.
    void corrige(uint32_t lbn, uint8_t *dst, size_t bytes);
    // Lê a pasta de mods e planeja onde cada um fica (uma vez; pastaJogo = a pasta do ELF, com os pedaços do WAD).
    void prepara(const std::filesystem::path &pastaJogo);
}
