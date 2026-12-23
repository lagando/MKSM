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

    // Lutadores novos (PLANO_LUTADORES_NOVOS.md §1b, L2): mods/lutadores/<nome>.txt com numero=, nome=, vaga=, modelo=,
    // texturas= (arquivos EWDF do scripts/wad.py mod, caminho relativo ao .txt). O número é o do lado de fora (92 em
    // diante); o jogo só vê a vaga física emprestada. corpo=<n> usa o pacote do lutador n do jogo (as linhas dele nas
    // tabelas 0x4D6988 e 0x4D5E2C são copiadas para a vaga enquanto ela estiver emprestada; o lutador n não muda).
    struct Lutador
    {
        int numero = -1, vaga = -1;
        int corpo = -1;   // pacote (esqueleto, animações, efeitos) de outro lutador do jogo, copiado para a vaga; -1 = o da vaga
        int arquivos = -1; // vaga cujas entradas de modelo e texturas servem os arquivos dele (-1 = a própria vaga). Com a vaga de
                           // um lutador do jogo (Kleber na 0), use outra (a 6): as entradas do Liu Kang não mudam, e o Liu
                           // Kang e o Kleber jogam juntos (o hookLoadChar troca os IDs só na carga do jogador dele)
        std::string nome;
        std::string golpeL3; // golpe no L3: "<doador>_<botão>" (ex.: 81_R1O, o R1 + bola do Kintaro), como no GOLPE_*; vazio = nenhum
        std::string golpeL2[3]; // L2 + quadrado, triângulo e bola (golpe_l2q/t/o), no mesmo formato. Cada botão pode ter o seu
                                // doador; o Kung Lao (1) vem da partida ou da reserva, e os outros dividem uma vaga de doador
                                // escondido por sala (ARQUITETURA.md, "Golpe no L3")
        std::string regiao;   // região da árvore do RPG onde ele começa (sangue, pedra, espirito ou furia); vazia = a da vaga
    };
    const Lutador *lutador(int numero);           // nullptr se não for um lutador registrado
    int lutadorNoIndice(int i);                   // i-ésimo registrado (número), -1 depois do último
    // Antes de montar a sala: os lutadores novos escolhidos (até 2; -1 = nenhum) pegam a vaga deles no índice do WAD na
    // RAM (modelo e texturas, IDs lidos da tabela de pacotes 0x4D6988); as vagas não usadas voltam às entradas originais.
    // Devolve a vaga física de cada um (ou o próprio número, se não for lutador novo).
    void aplica(uint8_t *rdram, const int numeros[2], int vagas[2]);
    // IDs de modelo e texturas onde estão os arquivos do lutador novo (linha da vaga "arquivos=" na tabela 0x4D6988), para a
    // carga do jogador dele; false se ele usa as entradas da própria vaga.
    bool idsDosArquivos(const uint8_t *rdram, int numero, uint32_t &modelo, uint32_t &texturas);

}
