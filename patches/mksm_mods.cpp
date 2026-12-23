// Pasta de mod do GAMEDATA.WAD (PLANO_LUTADORES_NOVOS.md L1, GUIA_PERSONAGEM_NOVO.md).
//
// O disco é virtual: o stub do CD dá a cada arquivo procurado um setor inicial em sequência (registerCdFile). Cada pedaço do
// WAD (.WAD a .WAJ) tem capacidade lógica de 0x19000000 bytes, mas usa menos (o .WAI usa 55 MB); a sobra de cada pedaço vira
// área de mod: os setores são reservados logo depois dele, e os arquivos seguintes (os outros pedaços, os filmes) andam.
// Ao ler o índice do WAD (o começo do .WAD), as entradas com arquivo em mods/wad/<ID>.bin passam a ser entradas simples
// (bit 63 = 0: offset de 32 bits no arquivo lógico, tamanho de 32 bits) apontando para a área de mod do pedaço onde
// couberam. Pasta: MKSM_MODS, ou "mods" na pasta atual.
#include "mksm_mods.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <vector>

namespace mksm_mods
{
    namespace
    {
        constexpr uint32_t kSetor = 0x800, kPedaco = 0x19000000u, kPrimeiroId = 30;
        const char *const kPedacos[7] = {"gamedata.wad", "gamedata.wae", "gamedata.waf", "gamedata.wag",
                                         "gamedata.wah", "gamedata.wai", "gamedata.waj"};
        // tamanho real de cada pedaço no disco do jogo (usado só para planejar antes de o jogo procurar os arquivos)
        struct Mod
        {
            uint32_t id = 0;
            std::filesystem::path arquivo;
            uint64_t bytes = 0;
            int pedaco = -1;      // onde coube
            uint64_t offset = 0;  // no arquivo lógico do WAD
            uint32_t descomprimido = 0; // EWDF: tamanho descomprimido (0 = arquivo cru)
            int lutador = -1;     // arquivo de lutador novo (não entra no índice no boot, só por aplica)
        };
        struct LutadorReg
        {
            Lutador info;
            std::filesystem::path modelo, texturas;
        };
        std::vector<LutadorReg> g_lutadores;
        uint8_t *g_indice = nullptr; // índice do WAD na RAM (cópia do jogo), achado na leitura
        uint32_t g_nIndice = 0;
        struct Troca
        {
            uint32_t id;
            uint64_t original, nova;
        };
        std::vector<Troca> g_trocas; // entradas trocadas por aplica()
        // linhas das tabelas de pacote trocadas por aplica() (corpo=): endereço e bytes originais
        constexpr uint32_t kTabPacote = 0x4D6988u, kLinhaPacote = 0x30u, kTabArquivos = 0x4D5E2Cu, kLinhaArquivos = 0x20u;
        std::vector<std::pair<uint32_t, std::vector<uint8_t>>> g_linhas;
        struct Pedaco
        {
            uint64_t tamanho = 0; // real
            uint32_t base = 0, setores = 0, extras = 0;
            bool registrado = false;
        };
        std::once_flag g_once;
        std::vector<Mod> g_mods;
        Pedaco g_pedacos[7];
        std::mutex g_mutex;

        int indicePedaco(const std::string &nome)
        {
            for (int i = 0; i < 7; ++i)
                if (nome == kPedacos[i])
                    return i;
            return -1;
        }

        // Lê a pasta e distribui os mods pelas sobras dos pedaços (maior sobra primeiro). Precisa do tamanho real de cada
        // pedaço: pega do arquivo ao lado do primeiro registrado (todos estão na mesma pasta).
        void planeja(const std::filesystem::path &pastaJogo)
        {
            const char *env = std::getenv("MKSM_MODS");
            const std::filesystem::path raiz = env && *env ? std::filesystem::path(env) : std::filesystem::path("mods");
            std::error_code ec;
            for (const auto &e : std::filesystem::directory_iterator(raiz / "wad", ec))
            {
                const std::string nome = e.path().filename().string();
                char *fim = nullptr;
                const unsigned long id = std::strtoul(nome.c_str(), &fim, 10);
                if (!e.is_regular_file() || fim == nome.c_str() || std::strcmp(fim, ".bin") != 0 || id < kPrimeiroId)
                    continue;
                Mod m{static_cast<uint32_t>(id), e.path(), e.file_size(ec)};
                // embrulhado em EWDF (scripts/wad.py mod): a entrada fica do tipo comprimido, como a original (servida crua,
                // a fonte do menu sumia: o carregador usa o cabeçalho EWDF)
                char cab[8] = {};
                std::ifstream f(e.path(), std::ios::binary);
                if (f.read(cab, 8) && std::memcmp(cab, "EWDF", 4) == 0)
                    std::memcpy(&m.descomprimido, cab + 4, 4);
                g_mods.push_back(m);
            }
            for (const auto &e : std::filesystem::directory_iterator(raiz / "lutadores", ec))
            {
                if (!e.is_regular_file() || e.path().extension() != ".txt")
                    continue;
                LutadorReg r;
                std::ifstream f(e.path());
                for (std::string linha; std::getline(f, linha);)
                {
                    const size_t eq = linha.find('=');
                    if (linha.empty() || linha[0] == '#' || eq == std::string::npos)
                        continue;
                    std::string k = linha.substr(0, eq), v = linha.substr(eq + 1);
                    while (!v.empty() && (v.back() == '\r' || v.back() == ' '))
                        v.pop_back();
                    if (k == "numero") r.info.numero = std::atoi(v.c_str());
                    else if (k == "vaga") r.info.vaga = std::atoi(v.c_str());
                    else if (k == "corpo") r.info.corpo = std::atoi(v.c_str());
                    else if (k == "arquivos") r.info.arquivos = std::atoi(v.c_str());
                    else if (k == "nome") r.info.nome = v;
                    else if (k == "regiao") r.info.regiao = v;
                    else if (k == "golpe_l3") r.info.golpeL3 = v;
                    else if (k == "golpe_l2q") r.info.golpeL2[0] = v;
                    else if (k == "golpe_l2t") r.info.golpeL2[1] = v;
                    else if (k == "golpe_l2o") r.info.golpeL2[2] = v;
                    else if (k == "modelo") r.modelo = e.path().parent_path() / v;
                    else if (k == "texturas") r.texturas = e.path().parent_path() / v;
                }
                // 92 em diante: abaixo disso são os números do jogo
                if (r.info.numero < 92 || r.info.vaga < 0 || r.info.vaga > 90 || r.info.nome.empty() || lutador(r.info.numero))
                {
                    std::fprintf(stderr, "[mods] %s: registro incompleto ou número repetido (numero>=92, nome, vaga 0-90)\n", e.path().string().c_str());
                    continue;
                }
                const int k = static_cast<int>(g_lutadores.size());
                for (const auto *arq : {&r.modelo, &r.texturas})
                    if (!arq->empty())
                    {
                        Mod m{0, *arq, std::filesystem::file_size(*arq, ec)};
                        char cab[8] = {};
                        std::ifstream a(*arq, std::ios::binary);
                        if (!a.read(cab, 8) || std::memcmp(cab, "EWDF", 4) != 0)
                        {
                            std::fprintf(stderr, "[mods] %s: precisa estar em EWDF (scripts/wad.py mod)\n", arq->string().c_str());
                            continue;
                        }
                        std::memcpy(&m.descomprimido, cab + 4, 4);
                        m.lutador = k;
                        m.id = arq == &r.modelo ? 1u : 2u; // 1 = modelo, 2 = texturas (o ID de verdade vem da vaga)
                        g_mods.push_back(m);
                    }
                g_lutadores.push_back(r);
            }
            if (g_mods.empty())
                return;
            for (int i = 0; i < 7; ++i)
            {
                std::error_code e2;
                for (const auto &f : std::filesystem::directory_iterator(pastaJogo, e2))
                {
                    std::string n = f.path().filename().string();
                    std::transform(n.begin(), n.end(), n.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                    if (n == kPedacos[i])
                        g_pedacos[i].tamanho = f.file_size(e2);
                }
            }
            // pedaço da entrada original (lido do índice do .WAD): o mod vai de preferência nele. O jogo carrega algumas
            // entradas antes de procurar os pedaços seguintes no disco (a fonte do menu, no boot, antes do .WAI): num
            // pedaço ainda não procurado, ela nem era pedida
            std::vector<int> original(g_mods.size(), -1);
            {
                std::ifstream wad;
                for (const auto &f : std::filesystem::directory_iterator(pastaJogo, ec))
                {
                    std::string n = f.path().filename().string();
                    std::transform(n.begin(), n.end(), n.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                    if (n == kPedacos[0])
                        wad.open(f.path(), std::ios::binary);
                }
                uint32_t n = 0;
                wad.seekg(0xC);
                wad.read(reinterpret_cast<char *>(&n), 4);
                for (size_t k = 0; wad && k < g_mods.size(); ++k)
                {
                    if (g_mods[k].lutador >= 0 || g_mods[k].id - kPrimeiroId >= n)
                        continue;
                    uint64_t e = 0;
                    wad.seekg(0x20 + static_cast<std::streamoff>(g_mods[k].id - kPrimeiroId) * 8);
                    wad.read(reinterpret_cast<char *>(&e), 8);
                    const uint64_t off = e >> 63 ? (e & 0x3FFFFF) * kSetor : (e & 0xFFFFFFFFu);
                    original[k] = static_cast<int>(off / kPedaco);
                }
                for (size_t k = 0; k < g_mods.size(); ++k)
                    g_mods[k].pedaco = original[k]; // provisório: o pedaço preferido
            }
            std::sort(g_mods.begin(), g_mods.end(), [](const Mod &a, const Mod &b) { return a.bytes > b.bytes; });
            uint64_t usado[7];
            for (int i = 0; i < 7; ++i)
                usado[i] = (g_pedacos[i].tamanho + kSetor - 1) / kSetor * kSetor;
            for (Mod &m : g_mods)
            {
                const int pref = m.pedaco;
                int melhor = pref >= 0 && pref < 7 && g_pedacos[pref].tamanho && usado[pref] + m.bytes <= kPedaco ? pref : -1;
                for (int i = 0; (pref < 0 || melhor != pref) && i < 7; ++i) // sem espaço no pedaço da original (ou sem original): o de maior sobra
                    if (g_pedacos[i].tamanho && usado[i] + m.bytes <= kPedaco && (melhor < 0 || usado[i] < usado[melhor]))
                        melhor = i;
                if (melhor < 0)
                {
                    std::fprintf(stderr, "[mods] %u: não coube em nenhum pedaço do WAD (%llu bytes)\n", m.id, static_cast<unsigned long long>(m.bytes));
                    continue;
                }
                m.pedaco = melhor;
                m.offset = static_cast<uint64_t>(melhor) * kPedaco + usado[melhor];
                usado[melhor] += (m.bytes + kSetor - 1) / kSetor * kSetor;
            }
            for (int i = 0; i < 7; ++i)
                g_pedacos[i].extras = static_cast<uint32_t>((usado[i] - (g_pedacos[i].tamanho + kSetor - 1) / kSetor * kSetor) / kSetor);
            std::fprintf(stderr, "[mods] %zu arquivos (%zu lutadores novos) em %s\n", g_mods.size(), g_lutadores.size(), raiz.string().c_str());
        }

        // entrada do índice que aponta para o mod: cru = simples (offset e tamanho de 32 bits); EWDF = comprimida (bit 63;
        // setor nos bits 0–21; EWDF + 8 nos bits 22–40; buffer de saída nos 41–62), como as do jogo (MODDING.md §8)
        uint64_t entrada(const Mod &m)
        {
            const uint64_t saida = ((static_cast<uint64_t>(m.descomprimido) + 15) & ~15ull) + 16;
            return m.descomprimido ? (1ull << 63) | (saida << 41) | ((m.bytes + 8) << 22) | (m.offset / kSetor)
                                   : (static_cast<uint64_t>(m.bytes) << 32) | static_cast<uint32_t>(m.offset);
        }
    }

    const Lutador *lutador(int numero)
    {
        for (const LutadorReg &r : g_lutadores)
            if (r.info.numero == numero)
                return &r.info;
        return nullptr;
    }

    bool idsDosArquivos(const uint8_t *rdram, int numero, uint32_t &modelo, uint32_t &texturas)
    {
        const Lutador *l = lutador(numero);
        if (!l || l->arquivos < 0 || l->arquivos > 90 || l->arquivos == l->vaga)
            return false;
        const uint32_t linha = kTabPacote + static_cast<uint32_t>(l->arquivos) * kLinhaPacote;
        std::memcpy(&modelo, rdram + linha + 0xCu, 4);
        std::memcpy(&texturas, rdram + linha + 0x10u, 4);
        return true;
    }

    int lutadorNoIndice(int i) { return i >= 0 && i < static_cast<int>(g_lutadores.size()) ? g_lutadores[static_cast<size_t>(i)].info.numero : -1; }

    void aplica(uint8_t *rdram, const int numeros[2], int vagas[2])
    {
        std::lock_guard<std::mutex> trava(g_mutex);
        Lutador usados[2];
        for (int j = 0; j < 2; ++j)
        {
            const Lutador *l = lutador(numeros[j]);
            if (l) usados[j] = *l;
            vagas[j] = l ? l->vaga : numeros[j];
        }
        if (!g_indice)
            return;
        auto escreve = [](uint32_t id, uint64_t valor) {
            if (id >= kPrimeiroId && id - kPrimeiroId < g_nIndice)
                std::memcpy(g_indice + 0x20 + static_cast<size_t>(id - kPrimeiroId) * 8, &valor, 8);
        };
        for (const Troca &t : g_trocas) // volta tudo e reaplica: troca de lutador entre salas
            escreve(t.id, t.original);
        g_trocas.clear();
        for (const auto &[ender, bytes] : g_linhas)
            std::memcpy(rdram + ender, bytes.data(), bytes.size());
        g_linhas.clear();
        for (int j = 0; j < 2; ++j)
        {
            if (!lutador(numeros[j]))
                continue;
            const Lutador *l = &usados[j];
            // IDs de modelo (+0xC) e texturas (+0x10) da própria vaga: os arquivos do lutador novo vão sempre nas entradas
            // dela (nunca nas do corpo, que é um lutador do jogo e continua igual)
            const uint32_t linha = kTabPacote + static_cast<uint32_t>(l->vaga) * kLinhaPacote;
            const uint32_t linhaArq = l->arquivos >= 0 && l->arquivos <= 90 ? kTabPacote + static_cast<uint32_t>(l->arquivos) * kLinhaPacote : linha;
            uint32_t ids[3] = {};
            std::memcpy(&ids[1], rdram + linhaArq + 0xCu, 4);
            std::memcpy(&ids[2], rdram + linhaArq + 0x10u, 4);
            // corpo de outro lutador: as duas linhas dele (arquivos do pacote) vão para a vaga, menos modelo e texturas
            // quando o lutador novo traz os dele
            if (l->corpo >= 0 && l->corpo <= 90 && l->corpo != l->vaga)
            {
                for (const auto [tab, tam] : {std::pair{kTabPacote, kLinhaPacote}, std::pair{kTabArquivos, kLinhaArquivos}})
                {
                    const uint32_t de = tab + static_cast<uint32_t>(l->corpo) * tam, para = tab + static_cast<uint32_t>(l->vaga) * tam;
                    g_linhas.emplace_back(para, std::vector<uint8_t>(rdram + para, rdram + para + tam));
                    std::memmove(rdram + para, rdram + de, tam);
                }
                for (const Mod &m : g_mods)
                    if (m.lutador >= 0 && g_lutadores[static_cast<size_t>(m.lutador)].info.numero == l->numero)
                        std::memcpy(rdram + linha + (m.id == 1u ? 0xCu : 0x10u), &ids[m.id], 4);
            }
            for (const Mod &m : g_mods)
            {
                if (m.lutador < 0 || m.pedaco < 0 || g_lutadores[static_cast<size_t>(m.lutador)].info.numero != l->numero)
                    continue;
                const uint32_t id = ids[m.id];
                if (id < kPrimeiroId || id - kPrimeiroId >= g_nIndice)
                    continue;
                uint64_t antes = 0;
                std::memcpy(&antes, g_indice + 0x20 + static_cast<size_t>(id - kPrimeiroId) * 8, 8);
                g_trocas.push_back({id, antes, entrada(m)});
                escreve(id, entrada(m));
            }
            std::fprintf(stderr, "[mods] %s (%d) na vaga %d\n", l->nome.c_str(), l->numero, l->vaga);
        }
    }

    uint32_t setoresExtras(const std::string &nome)
    {
        const int i = indicePedaco(nome);
        return i < 0 ? 0u : g_pedacos[i].extras;
    }

    void registra(const std::string &nome, uint32_t baseLbn, uint32_t setores, uint64_t bytes)
    {
        (void)bytes;
        const int i = indicePedaco(nome);
        if (i < 0)
            return;
        std::lock_guard<std::mutex> trava(g_mutex);
        g_pedacos[i].base = baseLbn, g_pedacos[i].setores = setores, g_pedacos[i].registrado = true;
    }

    bool le(uint32_t lbn, uint8_t *dst, size_t bytes)
    {
        if (g_mods.empty())
            return false;
        for (int i = 0; i < 7; ++i)
        {
            const Pedaco &p = g_pedacos[i];
            if (!p.registrado || !p.extras || lbn < p.base + p.setores || lbn >= p.base + p.setores + p.extras)
                continue;
            // offset lógico do setor pedido
            const uint64_t pos = static_cast<uint64_t>(i) * kPedaco + static_cast<uint64_t>(lbn - p.base) * kSetor;
            std::memset(dst, 0, bytes);
            for (const Mod &m : g_mods)
            {
                if (m.pedaco != i || pos + bytes <= m.offset || pos >= m.offset + m.bytes)
                    continue;
                const uint64_t ini = std::max(pos, m.offset), fim = std::min(pos + bytes, m.offset + m.bytes);
                std::ifstream f(m.arquivo, std::ios::binary);
                f.seekg(static_cast<std::streamoff>(ini - m.offset));
                f.read(reinterpret_cast<char *>(dst + (ini - pos)), static_cast<std::streamsize>(fim - ini));
            }
            return true;
        }
        return false;
    }

    void corrige(uint32_t lbn, uint8_t *dst, size_t bytes)
    {
        if (g_mods.empty() || !g_pedacos[0].registrado || lbn != g_pedacos[0].base || bytes < 0x20 || std::memcmp(dst, "PWF ", 4) != 0)
            return;
        uint32_t n = 0;
        std::memcpy(&n, dst + 0xC, 4);
        std::lock_guard<std::mutex> trava(g_mutex);
        for (const Mod &m : g_mods)
        {
            const uint64_t pos = 0x20 + static_cast<uint64_t>(m.id - kPrimeiroId) * 8;
            if (m.lutador >= 0 || m.pedaco < 0 || m.id - kPrimeiroId >= n || pos + 8 > bytes)
                continue;
            const uint64_t e = entrada(m);
            std::memcpy(dst + pos, &e, 8);
        }
        // o jogo guarda o índice e consulta a cada carga: aplica() reescreve aqui as entradas das vagas emprestadas
        g_indice = dst, g_nIndice = static_cast<uint32_t>(std::min<uint64_t>(n, (bytes - 0x20) / 8));
        for (const Troca &t : g_trocas) // índice relido: as vagas emprestadas continuam emprestadas
            if (t.id - kPrimeiroId < g_nIndice)
                std::memcpy(dst + 0x20 + static_cast<size_t>(t.id - kPrimeiroId) * 8, &t.nova, 8);
        std::fprintf(stderr, "[mods] índice do WAD corrigido\n");
    }

    void prepara(const std::filesystem::path &pastaJogo) { std::call_once(g_once, planeja, pastaJogo); }
}
