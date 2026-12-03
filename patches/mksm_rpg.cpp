// Modo RPG do Shaolin Monks (PLANO_RPG.md). Endereços achados nas tarefas A1-A7 (anotados no plano):
//   XP:          saldo de cada jogador em [0x4D8B80]+0x4BA4+(j-1)*0x60; func_174C30 e o combate (func_1744A0) gravam nele.
//   Dano:        func_284FE0(objeto, dano) desconta a vida em obj+0x398 (máxima em obj+0x3A0); dano <= 0 cura.
//   Jogadores:   objeto do jogador 1 em [0x6826A8], do 2 em [0x6826AC].
//   Vida máxima: save+0x90 (blocos) × save+0x94 (vida por bloco, da tabela 0x4EBC58 por upgrade e modo).
//   Quadro:      func_183978 copia a vida do jogador para o save a cada quadro de jogo.
//   Dificuldade: func_1DAF90(1 Normal, 2 Hard) grava save+0xD4; jogo novo chama de 0x130908 (ra 0x130910), carregar de 0x1304E8.
// Com o modo desligado, cada troca chama a original sem tocar em nada (regra 1 do plano).
#include "mksm_rpg.h"
#include "ps2x/iop/savestate_io.h"
#include "ps2_runtime.h"
#include "ps2_runtime_macros.h"

#include <algorithm>
#include <functional>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <iterator>
#include <cstdint>
#include "mksm_itens.inc"
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <vector>

bool mksmBloomEnabled(); // ps2_runtime.cpp: menu Gráfico / MKSM_BLOOM
namespace mksm_rpg
{
    namespace
    {
        double envNumber(const char *name, double fallback)
        {
            const char *v = std::getenv(name);
            if (!v || !*v)
                return fallback;
            std::string s(v);
            std::replace(s.begin(), s.end(), ',', '.'); // "0,1" no mksm.ini
            char *end = nullptr;
            const double d = std::strtod(s.c_str(), &end);
            return end != s.c_str() && std::isfinite(d) ? d : fallback;
        }

        struct Config
        {
            double xpFirst = envNumber("RPG_XP_PRIMEIRO", 300), xpStep = envNumber("RPG_XP_AUMENTO", 100), xpAccel = envNumber("RPG_XP_ACELERA", 50);
            int maxLevel = std::clamp(static_cast<int>(envNumber("RPG_NIVEL_MAX", 100)), 2, 1000);
            int pointsPerLevel = std::clamp(static_cast<int>(envNumber("RPG_PONTOS_POR_NIVEL", 1)), 1, 100);
            int cap = std::max(0, static_cast<int>(envNumber("RPG_TETO_ATRIBUTO", 20))); // 0 = sem teto
            int capWisdom = std::max(0, static_cast<int>(envNumber("RPG_TETO_SABEDORIA", 5))); // a Sabedoria acelera os níveis: teto próprio
            bool loseXpOnDeath = envNumber("RPG_PERDE_XP_AO_MORRER", 1) != 0; // morreu e continuou: perde o XP desde o checkpoint
            // Acréscimo por degrau (usuário, 17/11): +100 até o nível 10, +200 do 10 ao 29, +300 do 30 em diante.
            double xpExtra[3] = {envNumber("RPG_XP_EXTRA_1", 100), envNumber("RPG_XP_EXTRA_2", 200), envNumber("RPG_XP_EXTRA_3", 300)};
            double perPoint[AttrCount] = {envNumber("RPG_FORCA_POR_PONTO", 5),  envNumber("RPG_DEFESA_POR_PONTO", 3),
                envNumber("RPG_VIDA_POR_PONTO", 5),   envNumber("RPG_ROUBO_POR_PONTO", 1),
                envNumber("RPG_REGEN_POR_PONTO", 0.1), envNumber("RPG_SABEDORIA_POR_PONTO", 3)};
                double enemyDamage = envNumber("RPG_INIMIGO_DANO", 30), enemyHealth = envNumber("RPG_INIMIGO_VIDA", 30);
                double enemyPerLevel = envNumber("RPG_INIMIGO_POR_NIVEL", 0);
        };
        const Config &cfg()
        {
            static const Config c;
            return c;
        }

        // Custo do nível k para o k+1 (PLANO_RPG.md 3.2): 300, 400, 550, 750... mais o acréscimo da faixa (400, 500, 650, 850...).
        int64_t stepCost(const Config &c, int k)
        {
            const double extra = k < 10 ? c.xpExtra[0] : k < 30 ? c.xpExtra[1] : c.xpExtra[2];
            const double cost = c.xpFirst + c.xpStep * (k - 1) + c.xpAccel * (k - 1.0) * (k - 2.0) / 2.0 + extra;
            return std::max<int64_t>(1, std::llround(cost));
        }
        // XP ganho em que o nível começa (o 1 começa em 0).
        int64_t levelStartXp(const Config &c, int level)
        {
            int64_t base = 0;
            for (int k = 1; k < level && k < c.maxLevel; ++k)
                base += stepCost(c, k);
            return base;
        }
        // Teto de pontos de um atributo (0 = sem teto).
        int capFor(const Config &c, int attr)
        {
            if (attr != Sabedoria || c.capWisdom == 0)
                return c.cap;
            return c.cap ? std::min(c.cap, c.capWisdom) : c.capWisdom;
        }
        // Nível do XP ganho, com o XP dentro do nível e o custo do degrau (0 no máximo).
        int levelFor(const Config &c, int64_t xp, int64_t *inLevel = nullptr, int64_t *step = nullptr)
        {
            int level = 1;
            int64_t base = 0;
            while (level < c.maxLevel && xp >= base + stepCost(c, level))
                base += stepCost(c, level++);
            if (inLevel)
                *inLevel = level < c.maxLevel ? xp - base : 0;
            if (step)
                *step = level < c.maxLevel ? stepCost(c, level) : 0;
            return level;
        }

        // Fração do efeito de um atributo com n pontos (0,15 = 15%), com os limites de 3.3.
        double effect(const Config &c, int attr, int n)
        {
            const double e = c.perPoint[attr] * n / 100.0;
            if (attr == Defesa)
                return std::min(e, 0.9);
            if (attr == Regen)
                return std::min(e, 0.1);
            return e;
        }
        double enemyScale(const Config &c, double base, int level) { return 1.0 + (base + c.enemyPerLevel * (level - 1)) / 100.0; }
        // Dano que o jogador causa e recebe, já com o Desafio RPG (3.11).
        int32_t dealtDamage(const Config &c, int32_t base, int forca, int level)
        {
            const double d = base * (1.0 + effect(c, Forca, forca)) / enemyScale(c, c.enemyHealth, level);
            return std::max<int32_t>(1, static_cast<int32_t>(std::lround(d)));
        }
        int32_t takenDamage(const Config &c, int32_t base, int defesa, int level)
        {
            const double d = base * enemyScale(c, c.enemyDamage, level) * (1.0 - effect(c, Defesa, defesa));
            return std::max<int32_t>(1, static_cast<int32_t>(std::lround(d)));
        }

        // Um perfil por jogador: no co-op cada um tem XP, nível e pontos próprios.
        struct Player
        {
            int64_t xpGained = 0;
            int points[AttrCount] = {};
            double xpCarry = 0.0, regenCarry = 0.0;
            int shownLevel = 1, levelUps = 0;
            int64_t lastXp = -1; // saldo de XP do jogo visto no último quadro (-1: ainda não visto)
        };
        struct State
        {
            bool active = false, armed = false, coop = false;
            Player players[2];
            double healCarry = 0.0;
        };
        std::mutex g_mutex;
        State g_state;
        std::atomic<bool> g_inStory{false}; // a janela mostra o RPG só numa partida de história ou co-op
        int g_fighter[2] = {-1, -1}; // escolhido na tela de dificuldade (fica para o próximo jogo novo)
        bool g_fighterPending = false; // jogo novo começou: gravar na primeira sala montada

        int spentLocked(const Player &p) { int n = 0; for (int v : p.points) n += v; return n; }
        int levelLocked(const Player &p) { return levelFor(cfg(), p.xpGained); }
        int freeLocked(const Player &p) { return (levelLocked(p) - 1) * cfg().pointsPerLevel - spentLocked(p); }
        Player *playerLocked(int i) { return i >= 0 && i < 2 ? &g_state.players[i] : nullptr; }

        std::filesystem::path cardFile(int port, int slot)
        {
            std::filesystem::path dir = ".";
            if (const char *ini = std::getenv("MKSM_INI"); ini && *ini)
                dir = std::filesystem::path(ini).parent_path();
            return dir / ("rpg_mc" + std::to_string(port) + "_slot" + std::to_string(slot + 1) + ".ini");
        }

        // Arquivo do save (A5): cabeçalho de 0x1328 bytes e 9 slots a cada 0x5430 bytes; os primeiros 0x5400 de cada um
        // são o bloco do save da RAM. (Com passo 0x5400, o slot 2 em diante não batia ao carregar: o RPG não voltava.)
        constexpr size_t kHeader = 0x1328, kSlotStride = 0x5430, kSlotSize = 0x5400;
        static_assert(kHeader + 8 * kSlotStride + kSlotSize <= 198876, "9 slots dentro do arquivo do save");
        std::vector<uint8_t> g_card[2]; // cópia do arquivo do cartão (último lido ou gravado)
        std::string g_cardPath[2];
        std::vector<uint8_t> readFile(const std::string &path)
        {
            std::ifstream in(path, std::ios::binary);
            return std::vector<uint8_t>(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        }
        const char *kKeys[AttrCount] = {"FORCA", "DEFESA", "VIDA", "ROUBO", "REGENERACAO", "SABEDORIA"};
        const char *kSuffix[2] = {"", "_J2"}; // as chaves do jogador 2 terminam em _J2

        // Lê o perfil de um cartão. Fronteira de confiança: o arquivo pode ter sido editado à mão.
        bool readCard(int port, int slot, State &out)
        {
            std::ifstream in(cardFile(port, slot));
            if (!in)
                return false;
            const Config &c = cfg();
            State s;
            s.active = true;
            for (std::string line; std::getline(in, line);)
            {
                const size_t eq = line.find('=');
                if (eq == std::string::npos)
                    continue;
                const std::string key = line.substr(0, eq);
                const long long value = std::atoll(line.c_str() + eq + 1);
                for (int j = 0; j < 2; ++j)
                {
                    if (key == std::string("XP_GANHO") + kSuffix[j])
                        s.players[j].xpGained = std::clamp<long long>(value, 0, 1000000000000LL);
                    for (int a = 0; a < AttrCount; ++a)
                        if (key == std::string(kKeys[a]) + kSuffix[j])
                            s.players[j].points[a] = static_cast<int>(std::clamp<long long>(value, 0, capFor(c, a) ? capFor(c, a) : 100000));
                }
            }
            for (Player &p : s.players)
            {
                if (spentLocked(p) > (levelFor(c, p.xpGained) - 1) * c.pointsPerLevel)
                    std::fill(std::begin(p.points), std::end(p.points), 0);
                p.shownLevel = levelFor(c, p.xpGained);
            }
            out = s;
            return true;
        }

        void writeCardLocked(int port, int slot)
        {
            const std::filesystem::path path = cardFile(port, slot);
            std::error_code ec;
            if (!g_state.active)
            {
                std::filesystem::remove(path, ec); // um jogo normal gravou por cima: o save deixou de ser RPG
                return;
            }
            std::ofstream out(path, std::ios::trunc);
            out << "# Modo RPG do slot " << slot + 1 << " do memory card " << port + 1 << " (o save fica no mc" << port << "/). Copie junto com o save.\n";
            out << "NIVEL=" << levelLocked(g_state.players[0]) << '\n';
            for (int j = 0; j < 2; ++j)
            {
                const Player &p = g_state.players[j];
                out << "XP_GANHO" << kSuffix[j] << '=' << p.xpGained << '\n';
                for (int a = 0; a < AttrCount; ++a)
                    out << kKeys[a] << kSuffix[j] << '=' << p.points[a] << '\n';
            }
        }

        uint32_t rd32(const uint8_t *rdram, uint32_t addr)
        {
            uint32_t v = 0;
            std::memcpy(&v, rdram + (addr & PS2_RAM_MASK), 4);
            return v;
        }
        void wr32(uint8_t *rdram, uint32_t addr, uint32_t v) { std::memcpy(rdram + (addr & PS2_RAM_MASK), &v, 4); }
        // Tudo que enxertamos (item, agarrão, R1/R2+botão, L1 de finalizar, agarrão correndo, golpes e especiais do Kung Lao) é
        // só do jogador: 0xB9000–0xBD000, 0xD0000–0xD6000 e 0xD8000–0xDC000 (ARQUITETURA.md §1).
        bool isGraft(uint32_t n) { return (n >= 0xB9000u && n < 0xBD000u) || (n >= 0xD0000u && n < 0xD6000u) || (n >= 0xD8000u && n < 0xDC000u); }
        // x está na lista que começa em n (até 400 nós: a maior, a do Kintaro 81, tem ~200)?
        bool inChain(const uint8_t *rdram, uint32_t n, uint32_t x)
        {
            for (int k = 0; n && k < 400; n = rd32(rdram, n + 0x24u), ++k)
                if (n == x) return true;
            return false;
        }
        // Nó cujo próximo (+0x24) fecha um ciclo na lista de golpes que começa em n; 0 se a lista termina. Floyd, com teto.
        uint32_t listCycleEdge(const uint8_t *rdram, uint32_t n)
        {
            const auto next = [&](uint32_t a) { return a ? rd32(rdram, a + 0x24u) : 0u; };
            uint32_t slow = n, fast = n;
            for (int i = 0; i < 4000; ++i)
            {
                slow = next(slow), fast = next(next(fast));
                if (!slow || !fast)
                    return 0;
                if (slow == fast)
                {
                    for (slow = n; slow != fast; slow = next(slow), fast = next(fast)) {} // início do ciclo
                    uint32_t last = slow;
                    for (int k = 0; k < 4000 && next(last) != slow; ++k)
                        last = next(last);
                    return last;
                }
            }
            return 0;
        }
        // Vagas de R1/R2 + botão para os especiais que o agarrão no R2 escondia e para o golpe do L1 sozinho (o L1 só finaliza
        // chefe) (hookFrame): src = nós próprios da lista em pé, dst = botão da cópia (0x80 quadrado, 0x10 triângulo, 0x20 bola),
        // mod = o segurado da cópia (+0x08: 0x10000 R1, 0x20000 R2). No R1, nesta ordem: "R2 + botão" no mesmo botão; R2
        // sozinho; R1 sozinho; L1 sozinho; "R2 + botão" em qualquer vaga. Os sozinhos sem vaga no R1 vão para um R2 + botão livre.
        // Ocupada = nó próprio com esse segurado e esse botão; o botão da raiz sem condição fica por último (ela casa antes das
        // cópias). sobra = nó com R2 segurado sem cópia, ou cópia no R2: o agarrão tem de esperar.
        constexpr uint32_t kMaxCopies = 10;
        uint32_t planR1Copies(const uint8_t *rdram, uint32_t root, uint32_t src[kMaxCopies], uint32_t dst[kMaxCopies], uint32_t mod[kMaxCopies], bool &sobra)
        {
            static const uint32_t slots[3] = {0x80u, 0x10u, 0x20u}, alone[3] = {0x2u, 0x8u, 0x4u}; // R2, R1 e L1 sozinhos
            const auto own = [](uint32_t n) { return !isGraft(n); };
            const uint32_t rootBt = rd32(rdram, root + 0x8u) == 0u ? rd32(rdram, root + 0x14u) : 0u;
            uint32_t busy[2] = {0u, 0u}, nsrc = 0; // vagas ocupadas no R1 e no R2
            for (uint32_t n = root, k = 0; n && k < 300; n = rd32(rdram, n + 0x24u), ++k)
                if (own(n))
                    for (uint32_t s : slots)
                        if (rd32(rdram, n + 0x14u) == s)
                            busy[0] |= rd32(rdram, n + 0x8u) & 0x10000u ? s : 0u, busy[1] |= rd32(rdram, n + 0x8u) & 0x20000u ? s : 0u;
            const auto pick = [&](int m, uint32_t same) -> uint32_t {
                if (same) return busy[m] & same ? 0u : same;
                for (int last = 0; last < 2; ++last)
                    for (uint32_t s : slots)
                        if (!(busy[m] & s) && (s == rootBt) == (last == 1)) return s;
                return 0u; };
            const auto taken = [&](uint32_t n) { for (uint32_t i = 0; i < nsrc; ++i) if (src[i] == n) return true; return false; };
            // passos 0 e 4: "R2 + botão" (mesmo botão / qualquer) no R1; 1–3: R2, R1 e L1 sozinhos no R1; 5–7: os mesmos no R2
            for (int pass = 0; pass < 8; ++pass)
                for (uint32_t n = root, k = 0; n && k < 300 && nsrc < kMaxCopies; n = rd32(rdram, n + 0x24u), ++k)
                {
                    const uint32_t f8 = rd32(rdram, n + 0x8u), b = rd32(rdram, n + 0x14u);
                    if (!own(n) || rd32(rdram, n + 0xCu) != 0u || taken(n)) continue;
                    const uint32_t want = pass >= 1 && pass <= 3 ? alone[pass - 1] : pass >= 5 ? alone[pass - 5] : 0u;
                    const bool r2b = f8 == 0x20000u && (b == 0x80u || b == 0x10u || b == 0x20u);
                    if (!(pass == 0 || pass == 4 ? r2b : f8 == 0u && b == want)) continue;
                    const int m = pass >= 5 ? 1 : 0;
                    if (const uint32_t s = pick(m, pass == 0 ? b : 0u))
                        busy[m] |= s, src[nsrc] = n, dst[nsrc] = s, mod[nsrc++] = m ? 0x20000u : 0x10000u;
                }
            sobra = false;
            for (uint32_t n = root, k = 0; n && k < 300; n = rd32(rdram, n + 0x24u), ++k)
                if (own(n) && (rd32(rdram, n + 0x8u) & 0x20000u) && !taken(n)) sobra = true;
            for (uint32_t i = 0; i < nsrc; ++i)
                if (mod[i] == 0x20000u) sobra = true;
            return nsrc;
        }
        // Lutador sem golpes: a lista em pé, fora os enxertos (isGraft), só tem o nó vazio (anim 0xFFFF).
        bool onlyEmptyNodes(const uint8_t *rdram, uint32_t root)
        {
            for (uint32_t n = root, k = 0; n && k < 300; n = rd32(rdram, n + 0x24u), ++k)
                if (!isGraft(n) && rd32(rdram, n) != 0xFFFFu) return false;
            return true;
        }
        // Botão de um golpe (+0x14 apertado; f8 = o R1/R2 segurado do +0x08) e uma troca de golpe entre lutadores (GOLPE_*, abaixo).
        struct Botao { uint32_t bt, f8; };
        struct Troca { Botao recebe; int32_t doador; Botao doa; };
        // Golpes de um doador (lutadores sem golpes, hookFrame): cópias rasas, em base, encadeadas e terminando em next, dos nós
        // da lista que começa em src que são golpe básico (botão de face sem o X, sem direção, +0x08 só com bits 0xF00, +0x0C = 0)
        // ou especial de R1 + quadrado, triângulo ou bola (+0x08 com o R1, 0x10000, e o número do especial, 0x10000000,
        // 0x20000000 ou 0x40000000; com as variações de direção e as condições de nível em +0x0C, func_1B89E0: o nível comprado
        // na loja em save+0x1C4 + jogador×0x1C + especial, 1 num jogo novo). O R1 + R2 (0x80000000) fica de fora: R1 + R2 é
        // livre fora do Versus. Os golpes cujo botão de face + R1/R2 está em skip (as trocas do jogador) também ficam de fora.
        // As sublistas (combos) continuam as do doador. Devolve quantas copiou (até max).
        uint32_t copyBorrowedNodes(uint8_t *rdram, uint32_t src, uint32_t base, uint32_t next, uint32_t max, const Botao *skip = nullptr, uint32_t nskip = 0)
        {
            uint32_t nb = 0;
            for (uint32_t n = src, k = 0; n && n < PS2_RAM_SIZE && k < 400 && nb < max; n = rd32(rdram, n + 0x24u), ++k)
            {
                const uint32_t b = rd32(rdram, n + 0x14u), f8 = rd32(rdram, n + 0x8u);
                const bool basic = !(f8 & ~0xF00u) && !rd32(rdram, n + 0xCu) && b && !(b & ~0xB0u);
                const bool special = (f8 & 0x10000u) && (f8 & 0x70000000u) && !(f8 & 0x80000000u) && (b & 0xB0u) && !(b & 0x2u);
                bool trocado = false;
                for (uint32_t i = 0; i < nskip && !trocado; ++i)
                    trocado = (b & 0xB0u) == skip[i].bt && (f8 & 0x30000u) == skip[i].f8;
                if ((!basic && !special) || trocado) continue;
                std::memcpy(rdram + base + nb++ * 0x38u, rdram + n, 0x38);
            }
            for (uint32_t i = 0; i < nb; ++i)
                wr32(rdram, base + i * 0x38u + 0x24u, i + 1 < nb ? base + (i + 1) * 0x38u : next);
            return nb;
        }
        // Golpe de qualquer lutador em qualquer lutador de fora do Versus (pedido do usuário, 02/12): no mksm.ini (o jogar.sh exporta
        // cada linha), GOLPE_<quem recebe>_<botão>=<doador>_<botão>, com os números da escolha de lutador (kFighters, ps2_runtime.cpp).
        // Botões: Q quadrado, T triângulo, O bola, com R1 ou R2 na frente para segurado (R1T = R1 + triângulo). Um valor que não é troca
        // (=0; o vazio some no Jogar.bat do Windows) desliga uma troca de fábrica. O doador tem de estar carregado: um jogador, um inimigo da fase, o Kung Lao escondido (jogador 3) ou
        // um dos jogadores 4 e 5 escondidos, que o hookLoadChar carrega para as trocas (até dois doadores por sala).
        bool lerBotao(const char *s, Botao &b)
        {
            b = {0u, 0u};
            if (s[0] == 'R' && (s[1] == '1' || s[1] == '2'))
                b.f8 = s[1] == '1' ? 0x10000u : 0x20000u, s += 2;
            b.bt = s[0] == 'Q' ? 0x80u : s[0] == 'T' ? 0x10u : s[0] == 'O' ? 0x20u : 0u;
            return b.bt && s[1] == '\0';
        }
        constexpr const char *kBotoes[9] = {"Q", "T", "O", "R1Q", "R1T", "R1O", "R2Q", "R2T", "R2O"};
        // Trocas de fábrica, valem sem a chave no mksm.ini: nos 12 sem golpes (que usam os do Kung Lao), R1 + bola é a bola de fogo do
        // Liu Kang (golpe à distância) no lugar do giro do Kung Lao, que fica ruim em alguns corpos (pedido do usuário, 03/12; antes,
        // 02/12, a Sonya tinha golpes do Jax, mas golpe de inimigo emprestado de quem foi carregado escondido não acerta: o do Versus
        // acerta. PLANO_AJUSTES.md A4 e A5). R1 + quadrado e R1 + triângulo ficam os do Kung Lao.
        struct TrocaPadrao { int32_t recebe; const char *botao, *valor; };
        constexpr TrocaPadrao kTrocasPadrao[] = {{53, "R1O", "0_R1Q"}, {70, "R1O", "0_R1Q"}, {72, "R1O", "0_R1Q"}, {73, "R1O", "0_R1Q"},
                                                 {75, "R1O", "0_R1Q"}, {63, "R1O", "0_R1Q"}, {85, "R1O", "0_R1Q"}, {76, "R1O", "0_R1Q"},
                                                 {77, "R1O", "0_R1Q"}, {5, "R1O", "0_R1Q"},  {6, "R1O", "0_R1Q"},  {23, "R1O", "0_R1Q"}};
        uint32_t trocasDe(int32_t f, Troca out[9])
        {
            uint32_t n = 0;
            for (const char *bn : kBotoes)
            {
                char chave[32];
                std::snprintf(chave, sizeof chave, "GOLPE_%d_%s", static_cast<int>(f), bn);
                const char *v = std::getenv(chave);
                for (const TrocaPadrao &pd : kTrocasPadrao)
                    if (!v && pd.recebe == f && std::strcmp(pd.botao, bn) == 0)
                        v = pd.valor;
                const char *sep = v ? std::strchr(v, '_') : nullptr;
                Troca t{};
                if (!sep || !lerBotao(bn, t.recebe) || !lerBotao(sep + 1, t.doa))
                    continue;
                t.doador = std::atoi(v);
                if (t.doador >= 0 && t.doador < 91 && t.doador != f)
                    out[n++] = t;
            }
            return n;
        }
        // O nó do doador para um botão: o primeiro da lista dele (fora os enxertos) com esse botão (+0x14 exato) e esse R1/R2
        // segurado; os básicos (sem R1/R2) sem condição; entre as versões de nível de um especial (+0x0C), a do nível 1. 0 se não há.
        uint32_t donorNode(const uint8_t *rdram, uint32_t root, Botao b)
        {
            uint32_t first = 0;
            for (uint32_t n = root, k = 0; n && n < PS2_RAM_SIZE && k < 400; n = rd32(rdram, n + 0x24u), ++k)
            {
                const uint32_t f8 = rd32(rdram, n + 0x8u), fc = rd32(rdram, n + 0xCu);
                if (isGraft(n) || rd32(rdram, n + 0x14u) != b.bt || (f8 & 0x30000u) != b.f8 || (!b.f8 && ((f8 & ~0xF00u) || fc)))
                    continue;
                if (!fc || (fc & 0x1Fu) == 0x1u)
                    return n;
                if (!first)
                    first = n;
            }
            return first;
        }
        // Lutador carregado em cada jogador escondido (índices 2, 3 e 4 das tabelas por jogador: o 2 é o Kung Lao da reserva, o 3 e
        // o 4 os doadores das trocas; hookLoadChar), guardado na RAM do jogo em 0xDC000 (livre): "MKSX" e três números (-1 = vazio).
        // Na RAM, e não numa variável do runtime, porque o save state de depuração devolve a RAM sem refazer a carga da sala.
        constexpr uint32_t kExtraInfo = 0xDC000u, kExtraMagic = 0x58534B4Du;
        int32_t extraFighter(const uint8_t *rdram, uint32_t i)
        {
            return rd32(rdram, kExtraInfo) == kExtraMagic ? static_cast<int32_t>(rd32(rdram, kExtraInfo + 4u + i * 4u)) : -1;
        }
        void setExtraFighter(uint8_t *rdram, uint32_t i, int32_t f)
        {
            if (rd32(rdram, kExtraInfo) != kExtraMagic)
                for (uint32_t k = 0; k < 3; ++k) wr32(rdram, kExtraInfo + 4u + k * 4u, 0xFFFFFFFFu);
            wr32(rdram, kExtraInfo, kExtraMagic);
            wr32(rdram, kExtraInfo + 4u + i * 4u, static_cast<uint32_t>(f));
        }
        // Lista em pé (registrada, com endereços) de um doador carregado: a da tabela de listas, se o jogo a gravou para o bloco
        // (jogadores e inimigos da fase); senão a da vaga do jogador escondido que o carregou (0x6FB148 + índice×8 + 4: para eles o
        // jogo registra a lista mas não grava a tabela; medido em 02/12 no Kung Lao da reserva, 207 nós e as 175 sublistas com
        // endereço). 0 se o doador não está carregado.
        uint32_t donorList(const uint8_t *rdram, int32_t d)
        {
            if (d < 0 || d >= 256)
                return 0u;
            if (const uint32_t t = rd32(rdram, 0x5CCF88u + static_cast<uint32_t>(d) * 0x6Cu))
                return t;
            for (uint32_t i = 0; i < 3; ++i)
                if (extraFighter(rdram, i) == d)
                    if (const uint32_t r = rd32(rdram, 0x6FB148u + (i + 2u) * 8u + 4u); r && r < PS2_RAM_SIZE)
                        return r;
            return 0u;
        }
        // Lista do ar do Kung Lao (pulo + botão, campo +0x0C da tabela de listas; usuário, 03/12): a da tabela quando ele é jogador
        // (também o jogador 2 escondido do single); na reserva, a raiz registrada (donorList) + 0x2CA00, a mesma distância dentro
        // do pacote dele (medido em 03/12 com ele jogador 2 e na reserva; as listas da reserva já têm endereços). Conferida pelo
        // primeiro nó (R1 + quadrado, 0x1C1, o especial do ar); 0 se não der.
        uint32_t klAirList(const uint8_t *rdram)
        {
            const uint32_t kl = rd32(rdram, 0x5CCF88u + 0x6Cu);
            uint32_t ar = kl ? rd32(rdram, 0x5CCF88u + 0x6Cu + 0xCu) : 0u;
            if (!kl)
                if (const uint32_t raiz = donorList(rdram, 1))
                    ar = raiz + 0x2CA00u;
            return ar && ar + 0x38u < PS2_RAM_SIZE && rd32(rdram, ar) == 0x1C1u && rd32(rdram, ar + 0x14u) == 0x80u &&
                           (rd32(rdram, ar + 0x8u) & 0x10000u)
                       ? ar
                       : 0u;
        }
        // Agarrão que espera (lutadores com "R2 + botão" que sobrou): o agarrão no R2 descendo sairia antes do botão. Um passo
        // por quadro; devolve o botão do nó do agarrão (+0x14): 0xFFFF não casa; 0 casa sem botão (com gf = 0x20000, só com o
        // R2 segurado). Sai ao soltar um toque curto (< kGrabHold quadros) ou com o R2 segurado de kGrabHold a kGrabHold + 20
        // quadros, se nenhum golpe saiu nesse meio-tempo (used, marcado no hookMatch).
        struct GrabWait { int frames; bool used; };
        constexpr int kGrabHold = 12; // 0,2 s
        uint32_t grabWaitStep(GrabWait &w, bool r2, uint32_t &gf)
        {
            gf = 0u;
            if (r2)
            {
                if (!w.used && ++w.frames >= kGrabHold && w.frames < kGrabHold + 20) { gf = 0x20000u; return 0u; }
                return 0xFFFFu;
            }
            const bool tap = !w.used && w.frames > 0 && w.frames < kGrabHold;
            w = {};
            return tap ? 0u : 0xFFFFu;
        }
        uint32_t saveBlock(const uint8_t *rdram) { return rd32(rdram, 0x4D8B80u); }
        // Lutador de cada jogador na história: save+0xCC (1) e save+0xD0 (2). Sozinho (save+0x88 = 0) só o jogador 1
        // está em campo — o 0xD0 guarda o último escolhido na tela, não um jogador 2. No co-op (0x88 = 1) os dois contam.
        // O objeto em 0x6826AC não serve de sinal: ele existe em solo também, com vida de inimigo.
        int fighterId(const uint8_t *rdram, uint32_t save, int j)
        {
            if (!save || j < 0 || j > 1 || (j == 1 && rd32(rdram, save + 0x88u) != 1u))
                return -1;
            return static_cast<int>(rd32(rdram, save + (j ? 0xD0u : 0xCCu)));
        }
        bool inGameplay(const uint8_t *rdram) // fora de pausa, menu e carregamento (N21)
        {
            return rd32(rdram, 0x4F4B68u) == 1u && rd32(rdram, 0x6BEE2Cu) == 0u && rd32(rdram, 0x4C49E8u) == 0u;
        }

        PS2Runtime::RecompiledFunction g_origBossBlock, g_origFatFull, g_origFat, g_origFatOver, g_origDamage, g_origFrame, g_origDifficulty, g_origRoom;

        // func_1CEE00 monta a sala e lê o lutador de cada jogador em save+0xCC/0xD0 (PLANO_PERSONAGENS.md).
        void hookRoom(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            {
                std::lock_guard<std::mutex> lock(g_mutex);
                static const bool testEveryRoom = std::getenv("MKSM_TEST_LUTADOR") != nullptr; // roteiro de teste: também no Versus
                // Depuração: MKSM_LUTADOR="81" ou "81,81" força o lutador do jogador 1 (e 2) em toda sala montada.
                if (const char *v = std::getenv("MKSM_LUTADOR"); v && *v)
                {
                    g_fighter[0] = std::atoi(v);
                    if (const char *c = std::strchr(v, ',')) g_fighter[1] = std::atoi(c + 1);
                    g_fighterPending = true;
                }
                if (g_fighterPending || testEveryRoom)
                    if (const uint32_t save = saveBlock(rdram))
                    {
                        for (int j = 0; j < 2; ++j)
                            if (g_fighter[j] >= 0)
                                wr32(rdram, save + (j ? 0xD0u : 0xCCu), static_cast<uint32_t>(g_fighter[j]));
                        g_fighterPending = false;
                    }
            }
            g_origRoom(rdram, ctx, runtime);
        }

        // Estátuas da Warrior Shrine (pedido do usuário, 03/12):
        // (1) Depois da luta secreta do Ermac, o roteiro desligava os gatilhos das outras estátuas (ações "(d)_d_stat*" e "(d)_d_*r2":
        //     activatetrigger com o 1º valor 0). Ao entrar numa sala, o 0 vira 1 e elas continuam respondendo.
        // (2) Falar 3 vezes com uma estátua solta chefes. A 3ª mensagem dela (messagetext: texto 0x76 Liu Kang, 0x77 Goro, 0x78 Kano,
        //     0x79 Johnny Cage, 0x75 Raiden, 0x74 Sonya) põe o modelo de cada lutador diferente numa vaga da lista de modelos da fase
        //     (0x64E958: +0x24 aponta para as vagas, 20 bytes cada, +4 o lutador; na Warrior Shrine 0 Ermac, 1 Stone Johnny Cage,
        //     2 Order of Light Monk, que não ficam em campo) pela fila do modelstream (0x6F8398: índice de escrita, de leitura e 4
        //     posições {vaga, lutador}; o carregador func_30B418 tira o modelo da vaga, some com os objetos daquele lutador e põe o
        //     novo). Com tudo na vaga 0, o 2º modelo tirava o 1º e nenhum chefe nascia (medido em 03/12). E troca a definição de
        //     aparecimento 15, a do Ermac (0x6FB570 + 15×0xAC0): cada ponto de aparecimento (+0x18 + n×0x78: +0 lutador,
        //     +0x18/+0x1C/+0x20 posição X/Y/Z inteira, Y é a altura, negativo para cima) traz um lutador e o +0xAB8 (16 bits) diz quantos
        //     pontos há; cada chefe ganha uma cópia do 1º ponto posta em volta do jogador. Uns 5 s depois (mais 2 s por modelo a mais),
        //     chama a func_3272F8(0x6FB570, 15, -1, 0), como o callspawn 15 do roteiro. Quando os chefes somem, a definição e os
        //     modelos das vagas voltam (a luta secreta do Ermac carrega o modelo dele sozinha, mas as vagas 1 e 2 não); só na mesma sala.
        //     Na 3ª mensagem, o texto da estátua (tabela [0x5E3768] + texto×4, um ponteiro por texto; "\n" quebra a linha) aponta
        //     para uma frase de luta (FRASE_LIU, FRASE_GORO, FRASE_KANO, FRASE_CAGE, FRASE_RAIDEN, FRASE_SONYA do mksm.ini, ou a de fábrica;
        //     "0" deixa o texto do jogo) até a mensagem seguinte.
        // Medido em 03/12: o Shao Kahn aparece e luta na Warrior Shrine. O modelo do Ermac vem com a fase; um chefe sem o modelo na fila
        // não aparece e a câmera da luta fica presa. Raiden e Sonya não existem como inimigo (sem IA): a estátua do Raiden solta
        // Johnny Cage, Jax e Sub-Zero, a da Sonya três Jax e a do Goro três Shokan (o 31, guerreiro cortado da raça do Goro; pedidos do
        // usuário: o Goro não cabe, abaixo, e o Kintaro 58 aparece e trava o jogo, medido em 03/12). O estado fica na RAM em 0xDD800
        // ("MKS2", sobrevive ao save state): +4 estátua pendente (índice + 1), +8 espera, +0xC estátua com chefes em campo,
        // +0x10 definição 15 guardada (1), +0x14 quadros sem chefe, +0x18 última sala, +0x20 roteiro achado (só na Warrior Shrine),
        // +0x24 valores da ação "(a)_d_ermac" (o roteiro liga esse gatilho, o 3, antes do callspawn 15; sem ele a definição não traz
        // ninguém: medido em 03/12), +0x30 ação falsa para o activatetrigger, +0x40 valores das 12 ações, +0x80 cópia dos valores do
        // gatilho 3, +0xA0 contadores (um byte por estátua), +0xA8 entrada da tabela de textos trocada e +0xAC o ponteiro original,
        // +0xB0 vagas de modelo trocadas (um bit por vaga) e +0xB4 o lutador original de cada vaga,
        // +0x100 cópia dos primeiros 0x180 bytes da definição 15 (cabeçalho e 3 pontos) e +0x280 o +0xAB8 dela, +0x300 a frase.
        constexpr uint32_t kEst = 0xDD800u, kEstMagic = 0x32534B4Du, kDef15 = 0x6FB570u + 15u * 0xAC0u;
        struct Estatua { uint32_t texto; int32_t chefes[3]; const char *chave, *frase; };
        constexpr Estatua kEstatuas[] = {
            {0x76u, {64}, "FRASE_LIU", "The statue's eyes burn red...\nLagando sends Shao Kahn\nto defend the shrine!"},
            {0x77u, {31, 31, 31}, "FRASE_GORO", "The ground trembles...\nLagando sends three Shokan\nwarriors to defend the shrine!"},
            {0x78u, {54}, "FRASE_KANO", "A blade flashes in the dark...\nLagando sends Kano\nto defend the shrine!"},
            {0x79u, {71}, "FRASE_CAGE", "The statue cracks a smile...\nLagando sends Johnny Cage\nto defend the shrine!"},
            {0x75u, {71, 74, 69}, "FRASE_RAIDEN", "Thunder roars over the shrine!\nRaiden and Lagando send\nEarthrealm warriors for you!"},
            {0x74u, {74, 74, 74}, "FRASE_SONYA", "Metal fists pound the stone...\nLagando sends three Jax\nto defend the shrine!"}};
        static_assert(std::size(kEstatuas) <= 8u, "um contador por estátua em +0xA0");
        constexpr const char *kEstatuaGatilhos[] = {"(d)_d_statliu", "(d)_d_statgoro", "(d)_d_statkano", "(d)_d_statcage", "(d)_d_statraid",
                                                     "(d)_d_statsony", "(d)_d_liur2",   "(d)_d_goror2",   "(d)_d_kanor2",   "(d)_d_cager2",
                                                     "(d)_d_raidr2",   "(d)_d_sonyr2"};
        bool g_spawnEstatua = false, g_religarEstatuas = false;
        // Endereço de nome (com o \0) entre ini e fim, ou 0.
        uint32_t achaNome(const uint8_t *rdram, uint32_t ini, uint32_t fim, const char *nome)
        {
            const char *a = reinterpret_cast<const char *>(rdram + ini), *b = reinterpret_cast<const char *>(rdram + fim);
            const size_t n = std::strlen(nome) + 1;
            const char *p = std::search(a, b, std::boyer_moore_horspool_searcher(nome, nome + n));
            return p == b ? 0u : static_cast<uint32_t>(reinterpret_cast<const uint8_t *>(p) - rdram);
        }
        // Frase do mksm.ini para a caixa de texto do jogo: "\n" escrito vira quebra de linha, letra acentuada (UTF-8) vira a sem
        // acento (a fonte do jogo é a americana) e outro caractere fora do ASCII sai; até 0xFF bytes.
        std::string fraseJogo(const char *s)
        {
            static constexpr char kSemAcento[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty"; // U+00C0 a U+00FF
            std::string o;
            for (const unsigned char *p = reinterpret_cast<const unsigned char *>(s); *p && o.size() < 0xFFu; ++p)
                if (p[0] == '\\' && p[1] == 'n')
                    o += '\n', ++p;
                else if (p[0] == 0xC3u && p[1] >= 0x80u && p[1] <= 0xBFu)
                    o += kSemAcento[p[1] - 0x80u], ++p;
                else if ((p[0] >= 0x20u && p[0] < 0x7Fu) || p[0] == '\n')
                    o += static_cast<char>(p[0]);
            return o;
        }
        // A entrada da tabela de textos que aponta para a frase volta ao texto do jogo (se ninguém mudou a tabela).
        void devolveTexto(uint8_t *rdram)
        {
            if (const uint32_t e = rd32(rdram, kEst + 0xA8u); e && rd32(rdram, e) == kEst + 0x300u)
                wr32(rdram, e, rd32(rdram, kEst + 0xACu));
            wr32(rdram, kEst + 0xA8u, 0u);
        }
        void restauraDef15(uint8_t *rdram)
        {
            if (rd32(rdram, kEst + 0x10u) == 1u)
                std::memcpy(rdram + kDef15, rdram + kEst + 0x100u, 0x180u), wr32(rdram, kDef15 + 0xAB8u, rd32(rdram, kEst + 0x280u));
            wr32(rdram, kEst + 0x10u, 0u);
        }
        bool chefeDe(const Estatua &e, int32_t bloco) { return bloco > 0 && std::find(std::begin(e.chefes), std::end(e.chefes), bloco) != std::end(e.chefes); }
        void enfileiraModelo(uint8_t *rdram, uint32_t vaga, uint32_t lutador)
        {
            const uint32_t q = 0x6F8398u, idx = rd32(rdram, q) & 3u;
            wr32(rdram, q + 8u + idx * 8u, vaga), wr32(rdram, q + 0xCu + idx * 8u, lutador), wr32(rdram, q, (idx + 1u) & 3u);
        }
        // Na 3ª mensagem: guarda a definição 15, põe cada lutador diferente numa vaga de modelo (guardando o original) e escreve um
        // ponto de aparecimento por chefe. Devolve quantos modelos pediu.
        uint32_t preparaChefes(uint8_t *rdram, const Estatua &e)
        {
            // Unidades de modelo de cada lutador: tabela 0x4D698C + lutador×48, +0 (os Goros 47 e 57: 2; os outros: 1). A func_309DE8
            // procura unidades seguidas livres (status +0x10 & 6 == 4 nas unidades em [0x64E958 + 0x1C]); na Warrior Shrine só as
            // unidades 0 a 2 servem (Ermac, Stone Johnny Cage, monge; a 3 tem status 0) e o carregador só solta a da vaga pedida, então
            // um lutador de 2 unidades nunca cabe e a carga esperava para sempre: o jogo travava (medido em 03/12 com o Goro). Sem luta.
            for (const int32_t f : e.chefes)
                if (f > 0 && rd32(rdram, 0x4D698Cu + static_cast<uint32_t>(f) * 48u) != 1u)
                    return 0u;
            // A definição tem de ser a 15: o roteiro liga o aparecimento dela ao gatilho 3; uma cópia na 17 (vazia) não traz ninguém
            // (medido em 03/12).
            if (rd32(rdram, kEst + 0x10u) != 1u)
            {
                std::memcpy(rdram + kEst + 0x100u, rdram + kDef15, 0x180u);
                wr32(rdram, kEst + 0x280u, rd32(rdram, kDef15 + 0xAB8u)), wr32(rdram, kEst + 0x10u, 1u);
            }
            const uint32_t vagasA = rd32(rdram, 0x64E958u + 0x24u);
            // Os chefes nascem em volta do jogador (na frente da estátua com que ele falou), não no ponto do Ermac: aquele fica no
            // tablado da estátua dele, do outro lado da sala, e os grandes (Shokan) não desciam de lá (medido em 03/12).
            float pos[3];
            std::memcpy(pos, rdram + 0x5E3780u + 0x33C0u + 0x80u, sizeof pos);
            const bool perto = std::isfinite(pos[0]) && std::isfinite(pos[1]) && std::isfinite(pos[2]);
            const int32_t dx[] = {300, -300, 0}, dz[] = {0, 0, -300};
            int32_t naVaga[3] = {};
            uint32_t vagas = 0, usadas = 0, n = 0;
            for (const int32_t f : e.chefes)
            {
                if (f <= 0)
                    continue;
                uint32_t v = 0;
                while (v < vagas && naVaga[v] != f)
                    ++v;
                if (v == vagas) // lutador novo: a vaga seguinte
                {
                    naVaga[vagas++] = f;
                    wr32(rdram, kEst + 0xB4u + 4u * v, vagasA >= 0x80000u && vagasA < PS2_RAM_SIZE ? rd32(rdram, vagasA + v * 20u + 4u) : ~0u);
                    usadas |= 1u << v;
                    enfileiraModelo(rdram, v, static_cast<uint32_t>(f));
                }
                const uint32_t p = kDef15 + 0x18u + n * 0x78u;
                std::memcpy(rdram + p, rdram + kEst + 0x100u + 0x18u, 0x78u); // o ponto original do Ermac como modelo
                wr32(rdram, p, static_cast<uint32_t>(f));
                if (perto)
                {
                    wr32(rdram, p + 0x18u, static_cast<uint32_t>(static_cast<int32_t>(pos[0]) + dx[n]));
                    wr32(rdram, p + 0x1Cu, static_cast<uint32_t>(static_cast<int32_t>(pos[1])));
                    wr32(rdram, p + 0x20u, static_cast<uint32_t>(static_cast<int32_t>(pos[2]) + dz[n]));
                }
                ++n;
            }
            const uint16_t pontos = static_cast<uint16_t>(n);
            std::memcpy(rdram + kDef15 + 0xAB8u, &pontos, 2);
            wr32(rdram, kEst + 0xB0u, usadas);
            return vagas;
        }
        // Depois da luta: os modelos originais voltam às vagas trocadas (o carregador some com os chefes mortos que sobraram).
        void restauraModelos(uint8_t *rdram)
        {
            for (uint32_t v = 0; v < 3u; ++v)
                if (const uint32_t f = rd32(rdram, kEst + 0xB4u + 4u * v); (rd32(rdram, kEst + 0xB0u) >> v & 1u) && f > 0u && f < 0x100u)
                    enfileiraModelo(rdram, v, f);
            wr32(rdram, kEst + 0xB0u, 0u);
        }
        void estatuaSala(uint8_t *rdram)
        {
            if (rd32(rdram, kEst) != kEstMagic)
                std::memset(rdram + kEst, 0, 0x400), wr32(rdram, kEst, kEstMagic);
            const uint32_t sala = rd32(rdram, 0x6427B0u);
            if (sala == rd32(rdram, kEst + 0x18u))
                return;
            devolveTexto(rdram);
            wr32(rdram, kEst + 4u, 0u), wr32(rdram, kEst + 0xCu, 0u), wr32(rdram, kEst + 0x10u, 0u), wr32(rdram, kEst + 0xB0u, 0u); // a sala nova traz as definições e os modelos dela
            wr32(rdram, kEst + 0x18u, sala), wr32(rdram, kEst + 0x20u, 0u);
            const uint32_t liu = achaNome(rdram, 0x1000000u, 0x2000000u, kEstatuaGatilhos[0]); // o roteiro da fase (~0x1955C9C)
            if (!liu)
                return;
            wr32(rdram, kEst + 0x20u, liu);
            wr32(rdram, kEst + 0x24u, 0u);
            std::memset(rdram + kEst + 0x40u, 0, 12u * 4u);
            if (const uint32_t e = achaNome(rdram, liu - 0x2000u, liu + 0x2000u, "(a)_d_ermac"))
                if (const uint32_t c = achaNome(rdram, e, e + 0x40u, "activatetrigger"))
                    wr32(rdram, kEst + 0x24u, ((c + 16u + 3u) & ~3u) + 4u);
            uint32_t n = 0;
            for (const char *nm : kEstatuaGatilhos) // as 12 ações ficam juntas, a poucos KB umas das outras
                if (const uint32_t a = achaNome(rdram, liu - 0x2000u, liu + 0x2000u, nm))
                    if (const uint32_t c = achaNome(rdram, a, a + 0x40u, "activatetrigger"))
                    {
                        const uint32_t v = ((c + 16u + 3u) & ~3u) + 4u; // depois do nome do comando, um contador e os valores
                        if (rd32(rdram, v) == 0u)
                            wr32(rdram, v, 1u);
                        if (n < 12u)
                            wr32(rdram, kEst + 0x40u + 4u * n++, v); // religados ao entrar (save feito depois da luta do Ermac)
                    }
            g_religarEstatuas = n > 0u;
        }
        void estatuaQuadro(uint8_t *rdram)
        {
            estatuaSala(rdram);
            if (const uint32_t e = rd32(rdram, kEst + 4u); e && e <= std::size(kEstatuas)) // chefes pendentes: espera os modelos
            {
                const uint32_t t = rd32(rdram, kEst + 8u);
                if (t > 1u)
                    wr32(rdram, kEst + 8u, t - 1u);
                else
                    wr32(rdram, kEst + 4u, 0u), wr32(rdram, kEst + 0xCu, e), wr32(rdram, kEst + 0x14u, 0u), g_spawnEstatua = true;
            }
            else if (const uint32_t c = rd32(rdram, kEst + 0xCu); c && c <= std::size(kEstatuas)) // em campo: sem nenhum (10 s), volta o Ermac
            {
                bool vivo = false;
                for (uint32_t k = 3; k < 16 && !vivo; ++k)
                {
                    const uint32_t o = 0x5E3780u + k * 0x33C0u, st = rd32(rdram, o + 0x210u);
                    vivo = chefeDe(kEstatuas[c - 1u], static_cast<int16_t>(rd32(rdram, o + 0x1E0Cu) >> 16)) && rd32(rdram, o + 0x70u) == 0u &&
                           st >= 0x80000u && st < PS2_RAM_SIZE && rd32(rdram, st + 0x398u) > 0u;
                }
                const uint32_t ausente = vivo ? 0u : rd32(rdram, kEst + 0x14u) + 1u;
                wr32(rdram, kEst + 0x14u, ausente);
                if (ausente > 600u)
                    restauraDef15(rdram), restauraModelos(rdram), wr32(rdram, kEst + 0xCu, 0u);
            }
        }
        PS2Runtime::RecompiledFunction g_origMsg, g_origSpawnDef, g_origTrigger, g_origDesp, g_origDespAll;
        void hookDesp(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime) { g_origDesp(rdram, ctx, runtime); }
        void hookDespAll(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime) { g_origDespAll(rdram, ctx, runtime); }
        void hookSpawnDef(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime) { g_origSpawnDef(rdram, ctx, runtime); }
        void hookTrigger(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime) { g_origTrigger(rdram, ctx, runtime); }
        // messagetext (func_180810): a1+8 aponta para os valores da ação; o 1º é o número do texto.
        void hookMsg(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            const uint32_t a1 = getRegU32(ctx, 5), args = a1 && a1 + 12u < PS2_RAM_SIZE ? rd32(rdram, a1 + 8u) : 0u;
            if (args && args + 4u < PS2_RAM_SIZE && rd32(rdram, kEst) == kEstMagic && rd32(rdram, kEst + 0x20u))
            {
                std::lock_guard<std::mutex> lock(g_mutex);
                const uint32_t texto = rd32(rdram, args);
                for (uint32_t i = 0; i < std::size(kEstatuas); ++i)
                    if (kEstatuas[i].texto == texto)
                    {
                        devolveTexto(rdram); // a frase da luta sai na mensagem de estátua seguinte (o jogo chama o messagetext toda hora com o texto 0x44)
                        if (rd32(rdram, kEst + 4u) || rd32(rdram, kEst + 0xCu) || ++rdram[kEst + 0xA0u + i] < 3u)
                            break;
                        rdram[kEst + 0xA0u + i] = 0;
                        const uint32_t modelos = preparaChefes(rdram, kEstatuas[i]);
                        if (!modelos)
                        {
                            std::fprintf(stderr, "[rpg] estátua sem luta: chefe com modelo de mais de uma unidade (não cabe na sala)\n");
                            break;
                        }
                        wr32(rdram, kEst + 4u, i + 1u), wr32(rdram, kEst + 8u, 300u + 120u * (modelos - 1u));
                        const char *ini = std::getenv(kEstatuas[i].chave);
                        const std::string frase = fraseJogo(ini && *ini ? ini : kEstatuas[i].frase);
                        const uint32_t tab = rd32(rdram, 0x5E3768u), ent = tab + texto * 4u;
                        if (!(ini && std::strcmp(ini, "0") == 0) && !frase.empty() && tab >= 0x80000u && ent + 4u < PS2_RAM_SIZE)
                        {
                            std::memset(rdram + kEst + 0x300u, 0, 0x100u);
                            std::memcpy(rdram + kEst + 0x300u, frase.data(), frase.size());
                            wr32(rdram, kEst + 0xA8u, ent), wr32(rdram, kEst + 0xACu, rd32(rdram, ent)), wr32(rdram, ent, kEst + 0x300u);
                        }
                        break;
                    }
            }
            g_origMsg(rdram, ctx, runtime);
        }

        // Depuração: MKSM_SALA=0x0F começa o jogo novo nessa sala em vez do Goro's Lair (0x60), como o "Level Select" do jogo
        // (MODDING.md: grava a sala em 0x5E2FC4 e 0x6427B0 e chama func_1BB8A8). Só na chamada do jogo novo (volta em 0x1310AC);
        // a do boot (0x1296FC) fica. Serve para testar lutadores perto de inimigos e de chefes, junto com o MKSM_LUTADOR.
        PS2Runtime::RecompiledFunction g_origStartRoom;
        void hookStartRoom(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            static const char *sala = std::getenv("MKSM_SALA");
            if (sala && *sala && getRegU32(ctx, 31) == 0x1310ACu)
            {
                const uint32_t s = static_cast<uint32_t>(std::strtoul(sala, nullptr, 0));
                ctx->r[4] = _mm_set_epi64x(0, s);
                wr32(rdram, 0x5E2FC4u, s), wr32(rdram, 0x6427B0u, s);
            }
            g_origStartRoom(rdram, ctx, runtime);
        }

        // XP ganho: a subida do saldo de cada jogador desde o último quadro, com a Sabedoria. O saldo do jogo não muda
        // (regra 6). Medido no quadro porque o crédito do combate (func_1744A0) grava o saldo direto, sem func_174C30.
        // Queda do saldo: com o menu de pausa aberto (Select, 0x6BEE2C; menu do jogo, 0x4C49E8) é compra de golpe, que não
        // tira nível; fora dele é o jogo voltando ao checkpoint (morreu e continuou: medido, o saldo volta ao do checkpoint).
        // Aí o RPG perde o mesmo XP (com a Sabedoria), sem cair abaixo do começo do nível atual: o XP desde o checkpoint
        // não conta duas vezes e os pontos já gastos continuam valendo.
        void creditXpLocked(const uint8_t *rdram, uint32_t save, int players)
        {
            for (int j = 0; j < players; ++j)
            {
                Player &p = g_state.players[j];
                const int64_t now = static_cast<int32_t>(rd32(rdram, save + 0x4BA4u + j * 0x60u));
                const int64_t before = p.lastXp;
                p.lastXp = now;
                if (before < 0 || now == before) // primeiro quadro (ou save recém-carregado) ou nada mudou
                    continue;
                if (now < before)
                {
                    const bool menu = rd32(rdram, 0x6BEE2Cu) == 1u || rd32(rdram, 0x4C49E8u) == 1u;
                    if (!menu && cfg().loseXpOnDeath)
                    {
                        const double scale = 1.0 + effect(cfg(), Sabedoria, p.points[Sabedoria]);
                        const int64_t lost = std::llround(static_cast<double>(before - now) * scale);
                        p.xpGained = std::max(levelStartXp(cfg(), levelLocked(p)), p.xpGained - lost);
                        p.xpCarry = 0.0;
                    }
                    continue;
                }
                const double gain = (now - before) * (1.0 + effect(cfg(), Sabedoria, p.points[Sabedoria])) + p.xpCarry;
                const int64_t whole = static_cast<int64_t>(gain);
                p.xpCarry = gain - whole;
                p.xpGained += whole;
                const int level = levelLocked(p);
                if (level > p.shownLevel)
                    p.levelUps += level - p.shownLevel, p.shownLevel = level;
            }
        }

        // Dano: Defesa e Desafio no que cada jogador recebe; Força, Desafio e Roubo de vida no que causam.
        // Chamada por func_1CBF48 (o golpe: dano base menos a armadura da vítima, vezes a força do atacante) com
        // o objeto do atacante em a2: no co-op, a Força e o Roubo de vida são de quem bateu.
        void hookDamage(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            const uint32_t target = getRegU32(ctx, 4), attacker = getRegU32(ctx, 6);
            const int32_t damage = static_cast<int32_t>(getRegU32(ctx, 5));
            int32_t heal = 0;
            uint32_t healed = 0;
            {
                std::lock_guard<std::mutex> lock(g_mutex);
                const int32_t targetMax = static_cast<int32_t>(rd32(rdram, target + 0x3A0u));
                // Cura (dano <= 0) e morte instantânea (abismo, fatality: o dano é a vida inteira) passam iguais.
                const uint32_t save = saveBlock(rdram);
                const bool story = save && rd32(rdram, save + 0x88u) <= 1u; // 0 sozinho, 1 co-op; o Versus fica de fora
                const bool normalHit = story && damage > 0 && (targetMax <= 0 || damage < targetMax);
                const uint32_t objs[2] = {rd32(rdram, 0x6826A8u), rd32(rdram, 0x6826ACu)};
                int32_t scaled = damage;
                if (g_state.active && normalHit)
                {
                    const Config &c = cfg();
                    if (target == objs[0] || (target == objs[1] && objs[1]))
                    {
                        const Player &p = g_state.players[target == objs[0] ? 0 : 1];
                        scaled = takenDamage(c, damage, p.points[Defesa], levelLocked(p));
                    }
                    else if (attacker != 0 && (attacker == objs[0] || attacker == objs[1]))
                    {
                        const int who = attacker == objs[0] ? 0 : 1;
                        const Player &p = g_state.players[who];
                        scaled = dealtDamage(c, damage, p.points[Forca], levelLocked(p));
                        const double h = scaled * effect(c, Roubo, p.points[Roubo]) + g_state.healCarry;
                        heal = static_cast<int32_t>(h);
                        g_state.healCarry = h - heal;
                        healed = objs[who];
                    }
                    else // atacante que não é o objeto de um jogador (projétil, armadilha): Força do jogador 1, média no co-op
                    {
                        const Player &p1 = g_state.players[0], &p2 = g_state.players[1];
                        const bool two = g_state.coop && objs[1];
                        const int forca = two ? (p1.points[Forca] + p2.points[Forca] + 1) / 2 : p1.points[Forca];
                        const int level = two ? (levelLocked(p1) + levelLocked(p2) + 1) / 2 : levelLocked(p1);
                        scaled = dealtDamage(c, damage, forca, level);
                    }
                }


                // Chefes jogáveis: os golpes deles foram feitos para bater no jogador (pouca vida), então na história
                // eles causam pouco: na história batem 1,5×. Vale com ou sem RPG, só para o lutador escolhido pelo jogador.
                // Muitos golpes acertam por outro objeto (projétil, onda, arma): o bônus vale para todo dano em quem
                // não é jogador, desde que um jogador seja chefe (no co-op, o maior bônus dos dois).
                struct BossTuning { int id; double dealt, taken; };
                static constexpr BossTuning kBossTuning[] = {
                    {64, 1.5, 1.0}, {47, 1.5, 1.0}, {57, 1.5, 1.0}, {81, 1.5, 1.0}, {58, 1.5, 1.0},
                }; // Shao Kahn, Goro (2) e Kintaro (2)
                if (normalHit)
                {
                    const BossTuning *t[2] = {nullptr, nullptr};
                    for (int j = 0; j < 2; ++j)
                        if (objs[j])
                            for (const BossTuning &bt : kBossTuning)
                                if (bt.id == fighterId(rdram, save, j))
                                    t[j] = &bt;
                    const bool targetIsPlayer = target == objs[0] || (objs[1] && target == objs[1]);
                    if (targetIsPlayer)
                    {
                        const BossTuning *tt = t[target == objs[0] ? 0 : 1];
                        if (tt)
                            scaled = std::max<int32_t>(1, static_cast<int32_t>(std::lround(scaled * tt->taken)));
                    }
                    else
                    {
                        double dealt = 1.0;
                        if (attacker == objs[0] || (objs[1] && attacker == objs[1]))
                            dealt = t[attacker == objs[0] ? 0 : 1] ? t[attacker == objs[0] ? 0 : 1]->dealt : 1.0;
                        else
                            for (const BossTuning *tt : t)
                                if (tt)
                                    dealt = std::max(dealt, tt->dealt);
                        if (dealt != 1.0)
                            scaled = static_cast<int32_t>(std::lround(scaled * dealt));
                    }
                }
                if (scaled != damage)
                    SET_GPR_S32(ctx, 5, scaled);
            }

            g_origDamage(rdram, ctx, runtime);
            if (heal > 0 && healed)
            {
                const int32_t hp = static_cast<int32_t>(rd32(rdram, healed + 0x398u)), max = static_cast<int32_t>(rd32(rdram, healed + 0x3A0u));
                if (hp > 0 && hp < max)
                    wr32(rdram, healed + 0x398u, static_cast<uint32_t>(std::min(max, hp + heal)));
            }
        }

        // Protótipo da função multalityLocked para ser chamada no hookFrame
        void multalityLocked(uint8_t *rdram);
        void lendKungLaoFinishers(uint8_t *rdram);

        // A cada quadro de jogo: vida máxima com o atributo Vida e Regeneração. Sozinho, o jogador tem toda a
        // vida (save+0x90 × save+0x94); no co-op (save+0x88 = 1) a vida é um total dividido: cada um tem metade,
        // aqui com a Vida de cada um, e save+0x94 fica na média (o jogo soma as duas metades no save).
        // Botões só do jogador (func_16C968(objeto, nó) põe na fila o nó que já casou e devolve 1): os nós enxertados (isGraft)
        // não valem para inimigos (no lugar, o golpe próprio do mesmo botão, ownTwin), e o L1 original da Mileena/Jade não vale
        // para o jogador (L1 livre; o golpe foi copiado para R1+bola). A lista de golpes é uma só por bloco.
        // Negar (devolver 0) não faz o casador procurar outro nó: ele zera os botões apertados, volta a lista ativa e sai do quadro.
        PS2Runtime::RecompiledFunction g_origMatch;
        GrabWait g_grabWait[2] = {}; // agarrão que espera, por jogador (grabWaitStep)
        uint32_t g_moved[2][kMaxCopies] = {}; // originais do R2, R1 e L1 sozinhos que ganharam cópia em R1/R2 + botão (negados ao jogador)
        float rdf(uint8_t *rdram, uint32_t a) { const uint32_t u = rd32(rdram, a); float f; std::memcpy(&f, &u, 4); return f; }
        void wrf(uint8_t *rdram, uint32_t a, float f) { uint32_t u; std::memcpy(&u, &f, 4); wr32(rdram, a, u); }
        // Jogar o item enxertado: o Liu Kang vira sozinho para o inimigo; a Mileena & cia. jogavam para onde estavam virados.
        // Vira o jogador para o inimigo mais perto. Objetos de personagem: 0x5E3780 + i*0x33C0 (1 e 2 = jogadores);
        // +0x80/+0x88 = X/Z, +0x94 = direção (4096 por volta), frente = (-sen, -cos); matriz em +0x150/+0x158/+0x170/+0x178.
        struct Aim { float th; int ticks; } g_aim[2] = {};
        void setFacing(uint8_t *rdram, uint32_t player, float th)
        {
            wrf(rdram, player + 0x94u, th * 4096.0f / 6.2831853f);
            const float c = std::cos(th), sn = std::sin(th);
            wrf(rdram, player + 0x150u, c); wrf(rdram, player + 0x158u, -sn); wrf(rdram, player + 0x170u, sn); wrf(rdram, player + 0x178u, c);
        }
        void faceNearestEnemy(uint8_t *rdram, uint32_t player)
        {
            const float px = rdf(rdram, player + 0x80u), pz = rdf(rdram, player + 0x88u);
            float best = 4000.0f * 4000.0f, dx = 0, dz = 0;
            bool found = false;
            for (uint32_t i = 3; i < 16; ++i)
            {
                const uint32_t o = 0x5E3780u + i * 0x33C0u;
                if (rd32(rdram, o + 0x230u) != 2u) continue;
                const float ex = rdf(rdram, o + 0x80u), ez = rdf(rdram, o + 0x88u);
                if (ex == 0.0f && ez == 0.0f) continue;
                const float d2 = (ex - px) * (ex - px) + (ez - pz) * (ez - pz);
                if (d2 < best) { best = d2; dx = ex - px; dz = ez - pz; found = true; }
            }
            if (!found) return;
            const float th = std::atan2(-dx, -dz);
            setFacing(rdram, player, th);
            g_aim[player == 0x5E6B40u ? 0 : 1] = {th, 20}; // o jogo desfaz o giro nos quadros seguintes: reaplica até soltar
        }
        bool isPlayerObj(uint32_t o) { return o == 0x5E6B40u || o == 0x5E6B40u + 0x33C0u; }
        // Lutadores sem a lista de golpes completa: todos menos os monges e o Versus (Liu Kang 0, Kung Lao 1, Scorpion 82,
        // Baraka 83, Reptile 84, Sub-Zero 88, Kitana 89, Johnny Cage 90). Ganham item, agarrão, agarrão correndo e L1 de
        // finalizar. Do 91 em diante o jogo trava (PLANO_PERSONAGENS.md §2c).
        bool foraVersus(int32_t b) { return b >= 2 && b < 91 && b != 82 && b != 83 && b != 84 && b != 88 && b != 89 && b != 90; }
        // Inimigo com o bloco de um jogador (a lista é uma por bloco; os inimigos também passam pelo casador, medido em 02/12):
        // o nó próprio depois do enxerto que casou que o casador teria escolhido no lugar dele: o primeiro com o mesmo botão cujas
        // exigências de segurado no +0x08 (0x100–0x80000, func_16B950: direções, botões de face, R1, R2, L1, L2) batem com os
        // segurados do inimigo (held, obj+0x278); os que pedem um segurado que ele não tem são pulados, como no jogo (o R1 +
        // triângulo antes do triângulo). Desiste (0) em condição que não sabe conferir (+0x0C, outros bits do +0x08, proibidos ou
        // ignorados) ou sem nó próprio com esse botão.
        uint32_t ownTwin(const uint8_t *rdram, uint32_t node, uint32_t held)
        {
            static const uint32_t pad[12] = {0x2000u, 0x8000u, 0x1000u, 0x4000u, 0x80u, 0x40u, 0x10u, 0x20u, 0x8u, 0x2u, 0x4u, 0x1u};
            const uint32_t bt = rd32(rdram, node + 0x14u);
            for (uint32_t n = rd32(rdram, node + 0x24u), k = 0; n && k < 300; n = rd32(rdram, n + 0x24u), ++k)
            {
                if (isGraft(n) || rd32(rdram, n + 0x14u) != bt)
                    continue;
                const uint32_t f8 = rd32(rdram, n + 0x8u);
                if ((f8 & ~0xFFF00u) || rd32(rdram, n + 0xCu) || rd32(rdram, n + 0x18u))
                    return 0u;
                uint32_t need = 0u;
                for (uint32_t b = 0; b < 12; ++b)
                    if (f8 & (0x100u << b)) need |= pad[b];
                if ((held & need) == need)
                    return n;
            }
            return 0u;
        }
        // Barra de fatality: cada acerto soma o byte +0x66 do registro da animação do atacante (func_1757D0, func_175998 e
        // func_175668, conforme o alvo; só do 2º acerto do combo em diante, func_174B90; medido em 02/12). As animações de inimigo
        // têm 0, então os golpes próprios de quem não é do Versus nunca enchiam a barra. Põe `gain` onde é 0 nos golpes próprios da
        // lista que começa em root e nas sublistas (combos); os enxertos ficam de fora (as animações deles são do Kung Lao).
        // cnt/tab = registro global (0x6B3000/0x6B3008). Muda o registro (não um gancho que põe e tira em volta da chamada: a função
        // recompilada pode parar num ponto do escalonador e terminar depois, fora do gancho; ARQUITETURA.md, armadilhas).
        // shortcut: um valor só para todos os golpes (os do Liu Kang dão de 5 a 40); por golpe, se o usuário pedir.
        uint32_t giveBarGain(uint8_t *rdram, uint32_t root, uint8_t gain, uint32_t cnt, uint32_t tab)
        {
            uint32_t stack[16], sp = 0, changed = 0, visits = 0;
            stack[sp++] = root;
            while (sp && visits < 2000)
                for (uint32_t n = stack[--sp]; n && n < PS2_RAM_SIZE && visits < 2000; n = rd32(rdram, n + 0x24u), ++visits)
                {
                    if (isGraft(n))
                        continue;
                    const uint32_t a = rd32(rdram, n) & 0xFFFFu;
                    const uint32_t rec = a != 0xFFFFu && a < cnt && tab ? rd32(rdram, tab + a * 4u) : 0u;
                    if (rec && rec + 0x67u <= PS2_RAM_SIZE && rdram[rec + 0x66u] == 0u)
                        rdram[rec + 0x66u] = gain, ++changed;
                    if (const uint32_t sub = rd32(rdram, n + 0x20u); sub && sp < 16)
                        stack[sp++] = sub;
                }
            return changed;
        }
        void hookMatch(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            const uint32_t obj = getRegU32(ctx, 4), node = getRegU32(ctx, 5);
            const bool player = isPlayerObj(obj);
            const bool copia = isGraft(node);
            const int32_t blk = player ? static_cast<int16_t>(rd32(rdram, obj + 0x1E0Cu) >> 16) : -1;
            const uint32_t bt = rd32(rdram, node + 0x14u);
            const uint32_t own = obj == 0x5E6B40u ? 0u : 1u;
            // de quem são os enxertos: o jogador 2 com o mesmo bloco do 1 usa os do 1 (hookFrame)
            const uint32_t j = own == 1u && blk == static_cast<int16_t>(rd32(rdram, 0x5E6B40u + 0x1E0Cu) >> 16) ? 0u : own;
            if (player)
            {
                const uint32_t held = rd32(rdram, obj + 0x278u); // segurados, no formato do controle (+0x14): R2 0x2, R1 0x8
                // Agarrão que espera: um golpe que sai com o R2 segurado (ou o próprio agarrão) gasta o R2 até ele subir.
                if ((held & 0x2u) || node == 0xB9000u + own * 0x800u + 0x118u)
                    g_grabWait[own].used = true;
                // R1/R2 + botão: as cópias vêm logo depois da raiz; se a raiz é o mesmo botão sem R1/R2 (o quadrado do Ermac chefe),
                // ela casa antes. Com o R1 (ou o R2) segurado, sai a cópia no lugar dela; a lista ativa continua a de antes.
                // Trocas de golpe (GOLPE_*) na Mileena, na Jade, no Ermac chefe e no Kintaro 81: as cópias de R1 + botão deles são
                // feitas à parte (hookFrame) e o plano das trocas não passa por eles; aqui, quando o nó que casou tem o botão de uma
                // troca, vai para a fila o nó do doador (como a troca da raiz pela cópia, abaixo).
                if (blk == 66 || blk == 67 || blk == 68 || blk == 81)
                {
                    Troca tr[9];
                    const uint32_t f8 = rd32(rdram, node + 0x8u) & 0x30000u;
                    for (uint32_t t = 0, ntr = trocasDe(blk, tr); t < ntr; ++t)
                        if (tr[t].recebe.bt == bt && tr[t].recebe.f8 == f8)
                            if (const uint32_t dn = donorNode(rdram, donorList(rdram, tr[t].doador), tr[t].doa); dn && dn != node)
                            {
                                ctx->r[5] = _mm_set_epi64x(0, dn);
                                g_origMatch(rdram, ctx, runtime);
                                ctx->r[4] = _mm_set_epi64x(0, obj); ctx->r[5] = _mm_set_epi64x(0, node);
                                setReturnU32(ctx, 0u);
                                return;
                            }
                }
                const uint32_t mods = (held & 0x8u ? 0x10000u : 0u) | (held & 0x2u ? 0x20000u : 0u); // R1/R2 segurados, no formato do +0x08
                if (!copia && mods && !(rd32(rdram, node + 0x8u) & 0x30000u) && blk >= 0 &&
                    node == rd32(rdram, 0x5CCF88u + static_cast<uint32_t>(blk) * 0x6Cu))
                    for (uint32_t n = rd32(rdram, node + 0x24u), k = 0; n && k < 40; n = rd32(rdram, n + 0x24u), ++k)
                        if (n >= 0xB9000u && n < 0xBA000u && (rd32(rdram, n + 0x8u) & mods) && rd32(rdram, n + 0x14u) == bt)
                        {
                            ctx->r[5] = _mm_set_epi64x(0, n);
                            g_origMatch(rdram, ctx, runtime);
                            ctx->r[4] = _mm_set_epi64x(0, obj); ctx->r[5] = _mm_set_epi64x(0, node);
                            setReturnU32(ctx, 0u);
                            return;
                        }
            }
            // Inimigo com o bloco de um jogador: o enxerto que casou para ele (o agarrão no R2) escondia o golpe próprio do mesmo
            // botão (Shadow Priest, Mercs, Mask Guard...), e negar só faz o casador sair. Vai para a fila o nó próprio (ownTwin), como
            // na troca da raiz acima (a sublista dele não entra). As cópias em R1/R2 + botão continuam negadas (a IA teria de segurar R1/R2).
            if (!player && copia && !(rd32(rdram, node + 0x8u) & 0x30000u))
                if (const uint32_t twin = ownTwin(rdram, node, rd32(rdram, obj + 0x278u)))
                {
                    ctx->r[5] = _mm_set_epi64x(0, twin);
                    g_origMatch(rdram, ctx, runtime);
                    ctx->r[4] = _mm_set_epi64x(0, obj); ctx->r[5] = _mm_set_epi64x(0, node);
                    setReturnU32(ctx, 0u);
                    return;
                }
            // Jogador: o L1 sem condição (+0x08 = 0) da Mileena/Jade/Ermac chefe sai (foi copiado para R1+bola); no Ermac
            // também o R1 sozinho (copiado para R1+triângulo) e o R2 dele (copiado para R1+R2; o R2 vira agarrão); nos outros,
            // os originais do R2, do R1 e do L1 sozinhos que ganharam cópia em R1/R2 + botão (g_moved).
            // O R2/R1 próprio do Ermac chefe e o R2 do Kintaro 81 só saem da lista em pé (obj+0x24C = raiz da tabela): nas listas de
            // segurar item deles (próprias), o R2 arremessa a arma (usuário, 03/12: o Kintaro não largava a arma de jeito nenhum).
            const bool emPe = blk >= 0 && rd32(rdram, obj + 0x24Cu) == rd32(rdram, 0x5CCF88u + static_cast<uint32_t>(blk) * 0x6Cu);
            if (player ? !copia && rd32(rdram, node + 0x8u) == 0u &&
                             ((bt == 0x4u && (blk == 66 || blk == 67 || blk == 68)) || (emPe && blk == 68 && (bt == 0x8u || bt == 0x2u)) || (emPe && blk == 81 && bt == 0x2u) ||
                              std::find(std::begin(g_moved[j]), std::end(g_moved[j]), node) != std::end(g_moved[j]))
                       : copia)
            { setReturnU32(ctx, 0u); return; }
            g_origMatch(rdram, ctx, runtime);
            // só nos lutadores que ganharam o item (os do Versus já miram sozinhos); qualquer lista em pé, anim 0x9A = jogar
            if (player && foraVersus(blk) && rd32(rdram, node) == 0x9Au && rd32(rdram, obj + 0x275Cu) != 0u && getRegU32(ctx, 2) != 0u)
                faceNearestEnemy(rdram, obj);
        }


        // Gerente de golpes finais do Kung Lao (o 2º de 8, 0x5BB2B8 + k*0x610; bloco em +0): emprestado ao jogador de fora do Versus
        // quando o Kung Lao não joga (hookFrame, "Fatality emprestada").
        constexpr uint32_t kGerenteKL = 0x5BB2B8u + 0x610u;
        // L1 de finalizar (+0x0C 0x2000 chama func_125AF0(índice do objeto): "há quem finalizar?"; o jogo procura o gerente pelo bloco
        // de quem apertou): com dois jogadores de fora do Versus no Ko-op, o gerente emprestado passa para quem apertou antes da
        // procura (muda antes e deixa: ARQUITETURA.md §5, gancho que age depois). Os dois têm fatality, um de cada vez.
        PS2Runtime::RecompiledFunction g_origCanFinish;
        void hookCanFinish(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            const uint32_t idx = getRegU32(ctx, 4);
            if (idx < 2u)
            {
                const uint32_t save = saveBlock(rdram), modo = save ? rd32(rdram, save + 0x88u) : 9u;
                const uint32_t ativos[2] = {rd32(rdram, 0x6826A8u), modo == 1u ? rd32(rdram, 0x6826ACu) : 0u};
                const auto bloco = [&](uint32_t j) { return static_cast<int32_t>(static_cast<int16_t>(rd32(rdram, 0x5E6B40u + j * 0x33C0u + 0x1E0Cu) >> 16)); };
                const bool klJoga = (ativos[0] && bloco(0) == 1) || (ativos[1] && bloco(1) == 1);
                const uint32_t atual = rd32(rdram, kGerenteKL);
                if (ativos[idx] && !klJoga && foraVersus(bloco(idx)) && (atual == 1u || foraVersus(static_cast<int32_t>(atual))))
                    wr32(rdram, kGerenteKL, static_cast<uint32_t>(bloco(idx)));
            }
            g_origCanFinish(rdram, ctx, runtime);
        }

        // Terceiro lutador na reserva: sem o Kung Lao na partida, os lutadores fora do Versus não têm par de agarrão. Depois da
        // carga do jogador 2 (o jogo carrega um até no single), o Kung Lao inteiro é carregado como "jogador 3" (func_1CE6E8(3, 1, …)) na área de memória 0x60
        // (livre), criada nos 32 MB extras (0x2000000–0x3000000). Ele não entra na fase: só as animações ficam registradas.
        // Base para um terceiro/quarto jogador no futuro (PLANO_PERSONAGENS.md).
        constexpr uint32_t kReserveArea = 0x60u, kReserveSlot = 0xCu; // jogador 3 (Kung Lao)
        // Jogadores 4 e 5 escondidos (pedido do usuário, 02/12): doadores das trocas de golpe, nas áreas 0x61 e 0x62 criadas em
        // 0x3000000 e 0x3800000 (8 MB cada; um lutador carregado assim usa ~3,3 MB), com as vagas de pedido 0xD e 0xE (livres).
        constexpr uint32_t kDonorArea = 0x61u, kDonorSlot = 0xDu;
        PS2Runtime::RecompiledFunction g_origLoadChar, g_origRequest, g_origRegAnims;
        // Carrega `fighter` como o jogador escondido `player` (func_1CE6E8 com os argumentos da carga do jogador 2) na área `area`,
        // criada em [base, base + size) dos 32 MB extras (cópia da área 0x21 com outro lugar). Falso se a área não estiver livre.
        bool loadHidden(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime, const R5900Context &args, uint32_t player, int32_t fighter,
                        uint32_t area, uint32_t base, uint32_t size)
        {
            const uint32_t e = 0x64E998u + area * 0x68u, model = 0x64E998u + 0x21u * 0x68u, e0 = rd32(rdram, e);
            if (e0 != 0u && e0 != 0xFFFFFFFFu && e0 != base)
                return false; // a área não está livre: não arrisca (0xFFFFFFFF = "UNDEFINED MEMORY BLOCK", livre)
            std::memcpy(rdram + e, rdram + model, 0x68u);
            wr32(rdram, e + 0x0u, base); wr32(rdram, e + 0x4u, size);
            wr32(rdram, e + 0x8u, base); wr32(rdram, e + 0xCu, base + size); wr32(rdram, e + 0x44u, size);
            *ctx = args;
            ctx->r[4] = _mm_set_epi64x(0, player); ctx->r[5] = _mm_set_epi64x(0, fighter); ctx->r[9] = _mm_set_epi64x(0, area);
            g_origLoadChar(rdram, ctx, runtime);
            return true;
        }
        void hookLoadChar(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            static int32_t loaded[2] = {-1, -1};
            const int32_t player = static_cast<int32_t>(getRegU32(ctx, 4)), fighter = static_cast<int32_t>(getRegU32(ctx, 5));
            const R5900Context args = *ctx;
            g_origLoadChar(rdram, ctx, runtime);
            if (player == 1 || player == 2) loaded[player - 1] = fighter;
            if (player != 2) return; // depois da carga do jogador 2 (o jogo carrega um até no single)
            const R5900Context after = *ctx;
            for (uint32_t k = 0; k < 3; ++k) // marcado antes da carga: o registro das animações (hookRegAnims) lê
                setExtraFighter(rdram, k, -1);
            // jogador 3: o Kung Lao, se algum jogador é de fora do Versus e ele não está na partida
            if (loaded[0] != 1 && loaded[1] != 1 && (foraVersus(loaded[0]) || foraVersus(loaded[1])))
            {
                setExtraFighter(rdram, 0, 1);
                if (!loadHidden(rdram, ctx, runtime, args, 3u, 1, kReserveArea, 0x2000000u, 0x1000000u))
                    setExtraFighter(rdram, 0, -1);
            }
            // jogadores 4 e 5: doadores das trocas (GOLPE_*) dos jogadores de fora do Versus que ainda não estão carregados
            const uint32_t save = saveBlock(rdram);
            const int32_t ativos = save && rd32(rdram, save + 0x88u) == 1u ? 2 : 1;
            for (int32_t q = 0; q < ativos; ++q)
            {
                Troca tr[9];
                const uint32_t ntr = foraVersus(loaded[q]) ? trocasDe(loaded[q], tr) : 0u;
                for (uint32_t t = 0; t < ntr; ++t)
                {
                    const int32_t d = tr[t].doador;
                    if (d == loaded[0] || d == loaded[1] || d == extraFighter(rdram, 0) || d == extraFighter(rdram, 1) || d == extraFighter(rdram, 2))
                        continue;
                    const uint32_t k = extraFighter(rdram, 1) < 0 ? 0u : extraFighter(rdram, 2) < 0 ? 1u : 2u;
                    // Um doador por sala: com o segundo (jogador 5, índice 4) a carga da sala trava na tela de LOADING (medido em 03/12
                    // com Jade + Jax e Liu Kang + Jax; com um só, carrega). A troca dele fica sem efeito (o golpe do Kung Lao continua).
                    // shortcut: só o jogador 4; liberar o 5 pede achar a tabela por jogador que o índice 4 estoura (PLANO_AJUSTES.md A4).
                    if (k >= 1u)
                    {
                        std::fprintf(stderr, "[rpg] troca de golpe com o lutador %d ignorada: só um doador por sala\n", static_cast<int>(d));
                        break;
                    }
                    setExtraFighter(rdram, 1 + k, d);
                    if (!loadHidden(rdram, ctx, runtime, args, 4u + k, d, kDonorArea + k, 0x3000000u + k * 0x800000u, 0x800000u))
                        setExtraFighter(rdram, 1 + k, -1);
                }
            }
            *ctx = after;
        }
        // O pedido do pacote de golpes de um jogador escondido usaria a vaga de um jogador de verdade: usa uma vaga livre.
        void hookRequest(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            const uint32_t area = getRegU32(ctx, 9);
            if (area == kReserveArea) ctx->r[5] = _mm_set_epi64x(0, kReserveSlot);
            else if (area == kDonorArea || area == kDonorArea + 1u) ctx->r[5] = _mm_set_epi64x(0, kDonorSlot + (area - kDonorArea));
            g_origRequest(rdram, ctx, runtime);
        }
        // func_3205E0(índice do jogador, …) registra os golpes do lutador lido no objeto do jogador (+0x1E0E). Os jogadores
        // escondidos (índices 2 a 4) não têm objeto (0x5ED2C0 em diante são de inimigos): durante a chamada põe o lutador deles ali e
        // depois devolve o objeto e a vaga 0x6FB148 + índice×8 (o jogo grava a lista registrada nela depois).
        void hookRegAnims(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            const uint32_t idx = getRegU32(ctx, 4);
            const int32_t fighter = idx >= 2u && idx <= 4u ? extraFighter(rdram, idx - 2u) : -1;
            if (fighter < 0) { g_origRegAnims(rdram, ctx, runtime); return; }
            static uint8_t obj[0x33C0];
            uint8_t slot[8];
            const uint32_t o = 0x5E6B40u + idx * 0x33C0u, vaga = 0x6FB148u + idx * 8u;
            std::memcpy(obj, rdram + o, sizeof obj); std::memcpy(slot, rdram + vaga, sizeof slot);
            wr32(rdram, o + 0x1E0Cu, (rd32(rdram, o + 0x1E0Cu) & 0xFFFFu) | (static_cast<uint32_t>(fighter) << 16));
            g_origRegAnims(rdram, ctx, runtime);
            std::memcpy(rdram + o, obj, sizeof obj); std::memcpy(rdram + vaga, slot, sizeof slot);
        }

        void hookFrame(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            {
                std::lock_guard<std::mutex> lock(g_mutex);
                const uint32_t save = saveBlock(rdram), mode = save ? rd32(rdram, save + 0x88u) : 9u;
                if (save && mode <= 1u)
                    lendKungLaoFinishers(rdram), multalityLocked(rdram);
                for (int k = 0; k < 2; ++k)
                    if (g_aim[k].ticks > 0)
                    {
                        const uint32_t o = 0x5E6B40u + k * 0x33C0u;
                        setFacing(rdram, o, g_aim[k].th);
                        --g_aim[k].ticks;
                    }
                // Bloom desligado por padrão (MKSM_BLOOM=1 ou o menu Gráfico liga): limiar 0xFF em 0x4F6E70+0x28 (MODDING.md). Com ele,
                // o renderizador novo copia a imagem a cada leitura do brilho; numa GTX 1050 a luta no telhado do
                // Evil Monastery caía de 60 para ~33 quadros/s.
                // O menu Gráfico liga e desliga a qualquer hora: guarda o limiar do jogo para devolver.
                static uint32_t bloomGame = 0xFFFFFFFFu;
                const uint32_t limiar = rd32(rdram, 0x4F6E98u);
                if (!mksmBloomEnabled())
                {
                    if (limiar != 0xFFu)
                        bloomGame = limiar, wr32(rdram, 0x4F6E98u, 0xFFu);
                }
                else if (limiar == 0xFFu && bloomGame != 0xFFFFFFFFu)
                    wr32(rdram, 0x4F6E98u, bloomGame);
                const uint32_t objs[2] = {rd32(rdram, 0x6826A8u), mode == 1u ? rd32(rdram, 0x6826ACu) : 0u};
                const bool kungLaoJoga = (objs[0] && static_cast<int16_t>(rd32(rdram, 0x5E6B40u + 0x1E0Cu) >> 16) == 1) ||
                                         (objs[1] && static_cast<int16_t>(rd32(rdram, 0x5E6B40u + 0x33C0u + 0x1E0Cu) >> 16) == 1);
                // Golpe correndo: a lista de golpes de cada estado fica em 0x5CCF88 + bloco*0x6C (func_16A750);
                // correndo, o jogo usa a do campo +0x38. Fora do Versus ela não existe (0) e, correndo, nenhum botão
                // fazia nada. Com a lista parada (+0x00) ali, sai o golpe normal do botão.
                // shortcut: um inimigo com o mesmo bloco de um jogador também ganha a lista; raro (Shao contra Shao).
                for (uint32_t j = 0; j < 2; ++j)
                {
                    const int32_t block = static_cast<int16_t>(rd32(rdram, 0x5E6B40u + j * 0x33C0u + 0x1E0Cu) >> 16);
                    const uint32_t entry = 0x5CCF88u + static_cast<uint32_t>(block) * 0x6Cu;
                    if (objs[j] && block >= 0 && block < 256 && rd32(rdram, entry + 0x38u) == 0u)
                        wr32(rdram, entry + 0x38u, rd32(rdram, entry));
                }
                // Golpes no ar (pedido do usuário, 03/12): no pulo o jogo usa a lista do campo +0x0C (medido no Liu Kang: quadrado 0xF4,
                // bola 0x108, triângulo 0x13A). Fora do Versus ela é só o nó vazio, e no ar nenhum botão fazia nada. Para esses, a vaga
                // aponta para a lista do ar do Kung Lao (quadrado 0x1C1, triângulo 0x19C, bola 0x1A4 e os especiais do ar em R1 +
                // botão), que está carregado sempre que há alguém de fora do Versus. Refeito a cada quadro: ao recarregar a sala o
                // jogo remonta a tabela, e o Kung Lao pode mudar de lugar. Quem tem golpe no ar próprio fica como está.
                // shortcut: um inimigo com o mesmo bloco de um jogador também pula com ela; raro (e inimigo quase não pula).
                if (const uint32_t ar = klAirList(rdram))
                    for (uint32_t j = 0; j < 2; ++j)
                    {
                        const int32_t block = static_cast<int16_t>(rd32(rdram, 0x5E6B40u + j * 0x33C0u + 0x1E0Cu) >> 16);
                        if (!objs[j] || !foraVersus(block)) continue;
                        const uint32_t e = 0x5CCF88u + static_cast<uint32_t>(block) * 0x6Cu + 0xCu, atual = rd32(rdram, e);
                        if (atual != ar && (onlyEmptyNodes(rdram, atual) || (atual < PS2_RAM_SIZE && rd32(rdram, atual) == 0x1C1u)))
                            wr32(rdram, e, ar);
                    }
                // Pegar item do chão com R2 nos lutadores sem a lista "segurando item" (Mileena, Jade): nó do Liu Kang
                // (anim 0x98, flag 0x800000 = só em cima de item) depois da raiz da lista em pé (o objeto guarda a raiz),
                // e a lista 17 com o arremesso 0x9A. A tabela é por bloco: um inimigo do mesmo lutador também ganha.
                for (uint32_t j = 0; j < 2; ++j)
                {
                    const int32_t block = static_cast<int16_t>(rd32(rdram, 0x5E6B40u + j * 0x33C0u + 0x1E0Cu) >> 16);
                    std::fill(std::begin(g_moved[j]), std::end(g_moved[j]), 0u);
                    if (!objs[j] || block < 0 || block >= 256) continue;
                    // Ko-op com o mesmo lutador: a lista é uma só por bloco e já foi enxertada para o jogador 1; os nós servem aos dois.
                    if (j == 1 && objs[0] && block == static_cast<int16_t>(rd32(rdram, 0x5E6B40u + 0x1E0Cu) >> 16)) continue;
                    const uint32_t entry = 0x5CCF88u + static_cast<uint32_t>(block) * 0x6Cu, head = 0xB9000u + j * 0x800u;
                    const uint32_t root = rd32(rdram, entry);
                    // Defesa (L2) do Kintaro 81: na tabela de animações por lutador (0x62EEA8 + n*0x370), a vaga 45 (+0xB4) é a
                    // defesa; nos outros é 0x22 (a de jogador, que o jogo conta como defesa; o tutorial do L2 só passa com ela) e
                    // no 81 é a dele de inimigo (0x7C9). shortcut: um Kintaro 81 inimigo também passa a defender com a 0x22.
                    if (block == 81 && rd32(rdram, 0x62EEA8u + 81u * 0x370u + 0xB4u) == 0x7C9u)
                        wr32(rdram, 0x62EEA8u + 81u * 0x370u + 0xB4u, 0x22u);
                    // Agarrão (R2) da Mileena e da Jade, depois do nó de pegar item: um agarrão de outro lutador e o combo de
                    // 14 arremessos por tipo de inimigo (+0x2C), como o do Johnny. O último (chave 0x18AE, alvo agarrado) é o
                    // arremesso: func_16D710 só faz o arremesso em par se o registro da animação (+0x2A) aponta a do agarrado.
                    // Elas não têm par próprio: usa o primeiro par carregado (o outro monge, o parceiro do co-op...); sem
                    // nenhum, o agarrão sai da lista e o R2 só pega item.
                    // Ermac chefe: o R2 original vai para R1+quadrado (cópia logo depois do nó de pegar item; o hookMatch nega a raiz,
                    // o quadrado sozinho, quando a cópia casa, porque a raiz vem antes dela na lista).
                    // Fora do Versus: os outros três nós de pegar item do Versus (0x89, 0xA9, 0x9E: espada e outros; flags 0x100000,
                    // 0x200000, 0x1000000), logo depois do da cabeça. O Kintaro 81 já tem as listas "segurando" de cada tipo; nos
                    // outros, as vagas vazias recebem a cópia (mksm_itens.inc, tirada do 81) em 0xC0000 + j*0x8000.
                    uint32_t tail = head;
                    const bool fora = foraVersus(block);
                    if (fora && root && rd32(rdram, root + 0x24u) == head)
                    {
                        const uint32_t area = 0xC0000u + j * 0x8000u;
                        if (rd32(rdram, entry + kItemSlots[0] * 4u) == 0u)
                        {
                            for (uint32_t k = 0; k < std::size(kItemNodes); ++k)
                                for (uint32_t q = 0; q < 14; ++q)
                                {
                                    uint32_t v = kItemNodes[k][q];
                                    if ((q == 8 || q == 9) && v) v = area + (v - 1u) * 0x38u;
                                    wr32(rdram, area + k * 0x38u + q * 4u, v);
                                }
                            for (uint32_t k = 0; k < std::size(kItemSlots); ++k)
                                if (rd32(rdram, entry + kItemSlots[k] * 4u) == 0u)
                                    wr32(rdram, entry + kItemSlots[k] * 4u, area + kItemHeads[k] * 0x38u);
                        }
                        static const uint32_t extra[3][2] = {{0x89u, 0x100000u}, {0xA9u, 0x200000u}, {0x9Eu, 0x1000000u}};
                        const uint32_t e0 = 0xBC000u + j * 0x800u + 0x578u;
                        if (rd32(rdram, head + 0x24u) != e0)
                        {
                            uint32_t nx = rd32(rdram, head + 0x24u);
                            for (int k = 2; k >= 0; --k)
                            {
                                const uint32_t at = e0 + 0x38u * k;
                                std::memset(rdram + at, 0, 0x38);
                                wr32(rdram, at, extra[k][0]); wr32(rdram, at + 0x8u, extra[k][1]); wr32(rdram, at + 0x10u, 0x141388u);
                                wr32(rdram, at + 0x14u, 0x2u); wr32(rdram, at + 0x1Cu, 0x40u); wr32(rdram, at + 0x24u, nx);
                                nx = at;
                            }
                            wr32(rdram, head + 0x24u, e0);
                        }
                        tail = e0 + 0x38u * 2u;
                    }
                    uint32_t pre = tail;
                    if ((block == 68 || block == 81) && root && rd32(rdram, root + 0x24u) == head)
                    {
                        const uint32_t r2c = head + 0x510u;
                        if (rd32(rdram, tail + 0x24u) != r2c)
                        {
                            uint32_t r2 = 0;
                            for (uint32_t n = root, k = 0; n && k < 200; n = rd32(rdram, n + 0x24u), ++k)
                                if (rd32(rdram, n + 0x14u) == 0x2u && rd32(rdram, n + 0x8u) == 0u && (n < 0xB9000u || n >= 0xBA000u)) { r2 = n; break; }
                            if (r2)
                            {
                                std::memcpy(rdram + r2c, rdram + r2, 0x38);
                                wr32(rdram, r2c + 0x8u, 0x10000u); wr32(rdram, r2c + 0x14u, block == 68 ? 0x80u : 0x2u); // Ermac: R1+quadrado; Kintaro 81: R1+R2 (já tem os R1+botão)
                                wr32(rdram, r2c + 0x24u, rd32(rdram, tail + 0x24u)); wr32(rdram, tail + 0x24u, r2c);
                            }
                        }
                        if (rd32(rdram, tail + 0x24u) == r2c) pre = r2c;
                    }
                    // Todos os de fora do Versus (foraVersus): o agarrão vem antes dos golpes deles na lista, então um R2 próprio só sai
                    // sem o par carregado (o do Ermac e o do 81 foram para R1+quadrado e R1+R2).
                    if (fora && ((block != 68 && block != 81) || pre != tail))
                    {
                        static const uint32_t pares[][2] = {{0x1C2u, 0x1C6u}, {0x10Au, 0x10Eu}, {0xADAu, 0xADEu}, {0xB58u, 0xB5Du}};
                        const uint32_t cnt = rd32(rdram, 0x6B3000u), tab = rd32(rdram, 0x6B3008u);
                        uint32_t agarra = 0, joga = 0;
                        for (const auto &pr : pares)
                        {
                            const uint32_t r = pr[1] < cnt && tab ? rd32(rdram, tab + pr[1] * 4u) : 0u;
                            if (r && r < PS2_RAM_SIZE && static_cast<int16_t>(rd32(rdram, r + 0x28u) >> 16) > 0) { agarra = pr[0]; joga = pr[1]; break; }
                        }
                        // Kintaro 81: a tentativa do par (0x1C2 do Kung Lao) toca mas não acerta no corpo dele (nenhum acerto, func_2FEDB8,
                        // com ele de atacante); a do golpe de segurar dele (0x7BA) acerta, grava o vínculo e o arremesso em par continua o do
                        // par (0x1C6 → 0x1C7). Medido em 01/12 com savestate_kintaro_perto_inimigo.bin (PLANO_JOGADOR3.md §1b).
                        if (agarra && block == 81) agarra = 0x7BAu;
                        const uint32_t grab = head + 0x38u * 5u, throws = grab + 0x38u;
                        const bool ligado = root && rd32(rdram, root + 0x24u) == head && rd32(rdram, pre + 0x24u) == grab;
                        if (ligado && (!agarra || rd32(rdram, grab) != agarra))
                            wr32(rdram, pre + 0x24u, rd32(rdram, grab + 0x24u)); // tira (par sumiu ou mudou)
                        else if (agarra && root && rd32(rdram, root + 0x24u) == head && rd32(rdram, pre + 0x24u) != grab)
                        {
                            static const uint32_t keys[14] = {0x179a,0x17b3,0x17b6,0x17b7,0x17bc,0x17c5,0x17c6,0x17c7,0x17ca,0x17cb,0x17d1,0x17d2,0x17d8,0x18ae};
                            std::memset(rdram + grab, 0, 0x38 * 15);
                            wr32(rdram, grab, agarra); wr32(rdram, grab + 0x10u, 0x141388u); wr32(rdram, grab + 0x14u, 2u);
                            wr32(rdram, grab + 0x1Cu, 0x40u); wr32(rdram, grab + 0x20u, throws); wr32(rdram, grab + 0x24u, rd32(rdram, pre + 0x24u));
                            for (uint32_t i = 0; i < 14; ++i)
                            {
                                const uint32_t at = throws + 0x38u * i;
                                wr32(rdram, at, 0x01000000u | (i == 13 ? joga : 0x23u));
                                wr32(rdram, at + 0x4u, 0x1101u); wr32(rdram, at + 0x10u, 0x640012u); wr32(rdram, at + 0x1Cu, 0x860040u);
                                wr32(rdram, at + 0x24u, i == 13 ? 0u : at + 0x38u); wr32(rdram, at + 0x28u, 1u); wr32(rdram, at + 0x2Cu, keys[i]);
                            }
                            wr32(rdram, pre + 0x24u, grab);
                        }
                    }
                    // Especiais que o R2 escondia (pedido do usuário, 01/12): o R2 é o agarrão em todos e o L1 só finaliza chefe. O golpe
                    // do R2 sozinho, o do R1 sozinho, o do L1 sozinho e os "R2 + botão" ganham cópia em R1 + quadrado, triângulo ou bola
                    // nas vagas que o lutador não usa (sem vaga, os sozinhos vão para um R2 + botão livre; planR1Copies), em head+0x548,
                    // logo depois do agarrão; o hookMatch nega ao jogador os originais dos sozinhos e, com o R1/R2 segurado, troca a raiz
                    // do mesmo botão pela cópia. As cópias são refeitas se não baterem com o plano (save state de outra versão). Os
                    // quatro de antes (Mileena, Jade, Ermac chefe, Kintaro 81) têm as cópias deles.
                    bool sobra = false; // "R2 + botão" sem vaga no R1 (ou cópia no R2): o agarrão espera (abaixo)
                    const uint32_t grabNode = head + 0x118u;
                    if (fora && root && rd32(rdram, root + 0x24u) == head && block != 66 && block != 67 && block != 68 && block != 81)
                    {
                        uint32_t src[kMaxCopies] = {}, dst[kMaxCopies] = {}, mod[kMaxCopies] = {};
                        uint32_t nsrc = planR1Copies(rdram, root, src, dst, mod, sobra), ntroca = 0;
                        // Trocas de golpe (GOLPE_*) dos lutadores com golpes próprios: na frente do plano, no lugar da cópia do mesmo botão
                        // (os sem golpes têm as deles nos emprestados, abaixo). Uma cópia de "R2 + botão" que sai deixa o agarrão esperando.
                        if (!onlyEmptyNodes(rdram, root))
                        {
                            Troca tr[9];
                            const uint32_t ntr = trocasDe(block, tr);
                            for (uint32_t t = 0; t < ntr; ++t)
                            {
                                const uint32_t dn = donorNode(rdram, donorList(rdram, tr[t].doador), tr[t].doa);
                                if (!dn)
                                    continue;
                                uint32_t w = 0;
                                for (uint32_t i = 0; i < nsrc; ++i)
                                    if (i < ntroca || dst[i] != tr[t].recebe.bt || (mod[i] & 0x30000u) != tr[t].recebe.f8)
                                        src[w] = src[i], dst[w] = dst[i], mod[w] = mod[i], ++w;
                                    else if (rd32(rdram, src[i] + 0x8u) & 0x20000u)
                                        sobra = true;
                                nsrc = w < kMaxCopies ? w : kMaxCopies - 1u; // sem vaga: perde a última cópia
                                for (uint32_t i = nsrc; i > ntroca; --i)
                                    src[i] = src[i - 1u], dst[i] = dst[i - 1u], mod[i] = mod[i - 1u];
                                src[ntroca] = dn, dst[ntroca] = tr[t].recebe.bt, mod[ntroca] = tr[t].recebe.f8 | (rd32(rdram, dn + 0x8u) & ~0x30000u);
                                ++ntroca, ++nsrc;
                                if (tr[t].recebe.f8 & 0x20000u)
                                    sobra = true;
                            }
                        }
                        const uint32_t cp = head + 0x548u, cpEnd = cp + kMaxCopies * 0x38u, after = rd32(rdram, pre + 0x24u) == grabNode ? grabNode : pre;
                        bool igual = rd32(rdram, after + 0x24u) == cp || !nsrc; // as cópias ligadas batem com o plano?
                        for (uint32_t i = 0; i < nsrc && igual; ++i)
                            igual = rd32(rdram, cp + i * 0x38u) == rd32(rdram, src[i]) && rd32(rdram, cp + i * 0x38u + 0x8u) == mod[i] &&
                                    rd32(rdram, cp + i * 0x38u + 0x14u) == dst[i];
                        if (!igual || (!nsrc && rd32(rdram, after + 0x24u) == cp))
                        {
                            uint32_t next = rd32(rdram, after + 0x24u);
                            for (uint32_t k = 0; next >= cp && next < cpEnd && k < kMaxCopies + 2u; ++k) next = rd32(rdram, next + 0x24u); // pula as cópias antigas
                            for (uint32_t i = 0; i < nsrc; ++i)
                            {
                                const uint32_t at = cp + i * 0x38u;
                                std::memcpy(rdram + at, rdram + src[i], 0x38);
                                wr32(rdram, at + 0x8u, mod[i]); wr32(rdram, at + 0x14u, dst[i]);
                                wr32(rdram, at + 0x24u, i + 1 < nsrc ? at + 0x38u : next);
                            }
                            wr32(rdram, after + 0x24u, nsrc ? cp : next);
                        }
                        for (uint32_t i = ntroca; i < nsrc; ++i)
                            if (rd32(rdram, src[i] + 0x8u) == 0u) g_moved[j][i] = src[i];
                    }
                    // Agarrão que espera (grabWaitStep): com "R2 + botão" que sobrou, o agarrão não casa ao apertar o R2 (botão 0xFFFF,
                    // impossível); R2 segurado + botão logo depois solta o especial.
                    // shortcut: Ko-op com o mesmo lutador nos dois jogadores: o nó é um só e o agarrão não espera (sem R2 + botão).
                    if (fora && root && rd32(rdram, root + 0x24u) == head && rd32(rdram, pre + 0x24u) == grabNode)
                    {
                        GrabWait &w = g_grabWait[j];
                        uint32_t gb = 2u, gf = 0u;
                        const bool shared = j == 0u && objs[1] && block == static_cast<int16_t>(rd32(rdram, 0x5E6B40u + 0x33C0u + 0x1E0Cu) >> 16);
                        if (sobra && !shared)
                            gb = grabWaitStep(w, (rd32(rdram, 0x5E6B40u + j * 0x33C0u + 0x278u) & 0x2u) != 0u, gf); // +0x278: R2 = 0x2
                        else
                            w = {};
                        if (rd32(rdram, grabNode + 0x14u) != gb) wr32(rdram, grabNode + 0x14u, gb);
                        if (rd32(rdram, grabNode + 0x8u) != gf) wr32(rdram, grabNode + 0x8u, gf);
                    }
                    // Lutadores sem golpes (a lista em pé é só o nó vazio, anim 0xFFFF: Noob Saibot, Smoke, Raiden, Kabal, Sonya,
                    // Shang Tsung 63, Ermac 85, os dois monges, 5, 6 e 23): quadrado, triângulo e bola do Kung Lao, carregado na
                    // reserva, e os especiais dele em R1 + quadrado, triângulo e bola (pedido do usuário, 02/12; no nível comprado na
                    // loja, como nos monges). Cópias rasas dos nós da lista em pé dele (copyBorrowedNodes; hoje 3 básicos e 135
                    // especiais, com as variações de direção), em 0xD8000 + j*0x2000, logo depois do agarrão; os combos (sublistas)
                    // continuam os dele. Saem se a lista dele mudar ou a animação da raiz dela sair da memória.
                    if (fora && root && rd32(rdram, root + 0x24u) == head)
                    {
                        const uint32_t base = 0xD8000u + j * 0x2000u, end = base + 0x2000u, kl = donorList(rdram, 1);
                        const uint32_t after = rd32(rdram, pre + 0x24u) == grabNode ? grabNode : pre;
                        const auto resto = [&]() { uint32_t n = base; for (int k = 0; n >= base && n < end && k < 160; ++k) n = rd32(rdram, n + 0x24u); return n; };
                        const uint32_t cntK = rd32(rdram, 0x6B3000u), tabK = rd32(rdram, 0x6B3008u);
                        const uint32_t a0 = kl && kl < PS2_RAM_SIZE ? rd32(rdram, kl) & 0xFFFFu : 0u;
                        const uint32_t rec = a0 && a0 < cntK && tabK ? rd32(rdram, tabK + a0 * 4u) : 0u;
                        const bool klOk = rec && rec < PS2_RAM_SIZE;
                        // trocas de golpe (GOLPE_*): o nó do doador entra na frente, e o golpe do Kung Lao do mesmo botão sai
                        Troca tr[9];
                        Botao skip[9];
                        const uint32_t ntr = onlyEmptyNodes(rdram, root) ? trocasDe(block, tr) : 0u;
                        uint32_t dn[9] = {}, nskip = 0, sig = klOk ? kl : 0u;
                        for (uint32_t t = 0; t < ntr; ++t)
                            if ((dn[t] = donorNode(rdram, donorList(rdram, tr[t].doador), tr[t].doa)))
                                skip[nskip++] = tr[t].recebe, sig = sig * 31u + dn[t];
                        const bool ok = onlyEmptyNodes(rdram, root) && sig, ligado = rd32(rdram, after + 0x24u) == base;
                        static uint32_t feito[2] = {}; // o que foi copiado (raiz do Kung Lao e nós dos doadores)
                        if (ok && (!ligado || feito[j] != sig))
                        {
                            const uint32_t next = ligado ? resto() : rd32(rdram, after + 0x24u);
                            uint32_t nb = 0;
                            for (uint32_t t = 0; t < ntr; ++t)
                                if (dn[t])
                                {
                                    const uint32_t at = base + nb++ * 0x38u;
                                    std::memcpy(rdram + at, rdram + dn[t], 0x38);
                                    wr32(rdram, at + 0x8u, tr[t].recebe.f8 | (rd32(rdram, dn[t] + 0x8u) & ~0x30000u));
                                    wr32(rdram, at + 0x14u, tr[t].recebe.bt);
                                }
                            const uint32_t nk = klOk ? copyBorrowedNodes(rdram, kl, base + nb * 0x38u, next, 0x2000u / 0x38u - nb, skip, nskip) : 0u;
                            for (uint32_t i = 0; i < nb; ++i)
                                wr32(rdram, base + i * 0x38u + 0x24u, i + 1 < nb ? base + (i + 1) * 0x38u : nk ? base + nb * 0x38u : next);
                            wr32(rdram, after + 0x24u, nb + nk ? base : next);
                            feito[j] = nb + nk ? sig : 0u;
                        }
                        else if (!ok && ligado)
                            wr32(rdram, after + 0x24u, resto()), feito[j] = 0u;
                    }
                    // Barra de fatality com os golpes próprios (giveBarGain, 10 por acerto, o soco do Liu Kang), só com o Kung Lao fora da
                    // partida: aí qualquer jogador de fora do Versus pega o gerente emprestado no L1 (hookCanFinish); sem gerente possível,
                    // encher a barra trava a sala da fatality (PLANO_PERSONAGENS.md, "Barra de fatality"). Com o Kung Lao entrando, os
                    // lutadores são recarregados e os registros voltam a 0.
                    // No Ko-op com o Kung Lao jogando, o parceiro de fora do Versus tem o gerente 0 emprestado (abaixo): também enche.
                    if (fora && root && (!kungLaoJoga || rd32(rdram, kGerenteKL - 0x610u) == static_cast<uint32_t>(block)))
                        giveBarGain(rdram, root, 10u, rd32(rdram, 0x6B3000u), rd32(rdram, 0x6B3008u));
                    // Agarrão correndo (Kung Lao, como no Versus): fora do Versus a lista de correr (+0x38) era a própria lista parada
                    // ("Golpe correndo", acima) e, correndo, o R2 saía como o agarrão parado. Agora ela começa pelo agarrão correndo do
                    // Kung Lao (nó 0x1CD em 0xD0000 + j*0x2000, com os 14 arremessos das mesmas chaves do parado; o último em par,
                    // 0x1CE → 0x1CF; campos +0x04/+0x10/+0x1C como na lista do Kung Lao) e continua na lista parada. Os 5 nós 0x1EC com
                    // +0x08 = 0x80010000 da lista de correr dele são uma variante condicional que existe também na parada: ficam de fora.
                    // Kintaro 81: a tentativa é a do golpe de segurar dele (0x7BA), como no agarrão parado.
                    if (fora && root)
                    {
                        const uint32_t run = 0xD0000u + j * 0x2000u, runThrows = run + 0x38u, cntR = rd32(rdram, 0x6B3000u), tabR = rd32(rdram, 0x6B3008u);
                        const auto carregada = [&](uint32_t a) { const uint32_t rec = a < cntR && tabR ? rd32(rdram, tabR + a * 4u) : 0u; return rec && rec < PS2_RAM_SIZE; };
                        const uint32_t tentativa = block == 81 ? 0x7BAu : 0x1CDu;
                        if (carregada(0x1CDu) && carregada(0x1CEu))
                        {
                            if (rd32(rdram, entry + 0x38u) != run || rd32(rdram, run) != tentativa)
                            {
                                static const uint32_t keysR[14] = {0x179a, 0x17b3, 0x17b6, 0x17b7, 0x17bc, 0x17c5, 0x17c6, 0x17c7, 0x17ca, 0x17cb, 0x17d1, 0x17d2, 0x17d8, 0x18ae};
                                std::memset(rdram + run, 0, 0x38u * 15u);
                                wr32(rdram, run, tentativa); wr32(rdram, run + 0x10u, 0x141388u); wr32(rdram, run + 0x14u, 2u);
                                wr32(rdram, run + 0x1Cu, 0x40u); wr32(rdram, run + 0x20u, runThrows);
                                for (uint32_t i = 0; i < 14; ++i)
                                {
                                    const uint32_t at = runThrows + 0x38u * i;
                                    wr32(rdram, at, 0x01000000u | (i == 13 ? 0x1CEu : 0x23u));
                                    wr32(rdram, at + 0x4u, 0x1501u); wr32(rdram, at + 0x10u, 0x640016u); wr32(rdram, at + 0x1Cu, 0x0DBF0040u);
                                    wr32(rdram, at + 0x24u, i == 13 ? 0u : at + 0x38u); wr32(rdram, at + 0x28u, 1u); wr32(rdram, at + 0x2Cu, keysR[i]);
                                }
                                wr32(rdram, entry + 0x38u, run);
                            }
                            if (rd32(rdram, run + 0x24u) != root)
                                wr32(rdram, run + 0x24u, root);
                        }
                        else if (rd32(rdram, entry + 0x38u) == run)
                            wr32(rdram, entry + 0x38u, root); // Kung Lao saiu da memória: volta a lista parada
                    }
                    // Finalizar o chefe tonto com L1, como no Versus: nó L1 (anim 0x29) com a sublista do Kung Lao (lido de um save:
                    // 23 entradas por tipo de inimigo e a última, chave 0x18AC = alvo pronto para morrer, com a finalização 0x1EF dele).
                    // A animação vem do Kung Lao, carregado na reserva quando não está na partida. Entra antes do primeiro L1 da lista.
                    if (fora)
                    {
                        const uint32_t fin = 0xBC000u + j * 0x800u, cntA = rd32(rdram, 0x6B3000u), tabA = rd32(rdram, 0x6B3008u);
                        const uint32_t rec = 0x1EFu < cntA && tabA ? rd32(rdram, tabA + 0x1EFu * 4u) : 0u;
                        // Só carregada: a 0x1EF não é animação em par (+0x2A, a do agarrado, é 0 em todo save com o Kung Lao); com a
                        // conferência do par, copiada do agarrão, o nó nunca entrava (achado em 01/12).
                        const bool temAnim = rec && rec < PS2_RAM_SIZE;
                        uint32_t prevFin = 0, prevL1 = 0, last = 0;
                        for (uint32_t pv = 0, n = root, k = 0; n && k < 300; pv = n, n = rd32(rdram, n + 0x24u), ++k)
                        {
                            if (n == fin) { prevFin = pv ? pv : 0xFFFFFFFFu; break; }
                            if (!prevL1 && pv && rd32(rdram, n + 0x14u) == 0x4u) prevL1 = pv;
                            last = n;
                        }
                        if (prevFin && !temAnim && prevFin != 0xFFFFFFFFu)
                            wr32(rdram, prevFin + 0x24u, rd32(rdram, fin + 0x24u)); // tira (Kung Lao saiu da memória)
                        else if (!prevFin && temAnim && root && (prevL1 || last))
                        {
                            static const uint16_t keys[24] = {0x17a0,0x17ab,0x17ae,0x17b3,0x17b6,0x17b7,0x17bc,0x17c2,0x17c3,0x17c5,0x17c6,0x17ca,
                                                              0x17d9,0x17dd,0x17de,0x17df,0x17e0,0x17e1,0x17e2,0x17e3,0x17e4,0x17e9,0x17ee,0x18ac};
                            const uint32_t at0 = prevL1 ? prevL1 : last;
                            std::memset(rdram + fin, 0, 0x38u * 25u);
                            wr32(rdram, fin, 0x29u); wr32(rdram, fin + 0xCu, 0x2000u); wr32(rdram, fin + 0x10u, 0x141388u);
                            wr32(rdram, fin + 0x14u, 0x4u); wr32(rdram, fin + 0x1Cu, 0x40u); wr32(rdram, fin + 0x20u, fin + 0x38u);
                            for (uint32_t i = 0; i < 24; ++i)
                            {
                                const uint32_t at = fin + 0x38u * (i + 1);
                                wr32(rdram, at, i == 23 ? 0x0A0501EFu : 0x03000023u); wr32(rdram, at + 0x4u, 0x1F01u);
                                wr32(rdram, at + 0x10u, 0x640020u); wr32(rdram, at + 0x1Cu, 0xE50040u);
                                wr32(rdram, at + 0x24u, i == 23 ? 0u : at + 0x38u); wr32(rdram, at + 0x28u, 1u); wr32(rdram, at + 0x2Cu, keys[i]);
                            }
                            wr32(rdram, fin + 0x24u, rd32(rdram, at0 + 0x24u)); wr32(rdram, at0 + 0x24u, fin);
                        }
                    }
                    // Mileena e Jade: R1 (+0x08 bit 0x10000, como os R1+botão do Versus) + triângulo = cópia do rolamento
                    // (triângulo+bola, que fica) e R1+bola = cópia do golpe do L1. A lista é a mesma das inimigas: o hookMatch
                    // nega as cópias a quem não é jogador e o L1 original ao jogador (L1 livre).
                    // Ermac chefe: R1+triângulo = cópia do R1 sozinho (proibido), R1+bola = cópia do L1. Jade: R1+triângulo = 0x70A
                    // (golpe dela que acerta e não tinha botão).
                    if ((block == 66 || block == 67 || block == 68) && root && rd32(rdram, head + 0x4A0u + 0x14u) != 0x10u)
                    {
                        const uint32_t roll = head + 0x4A0u;
                        uint32_t src = 0, alt = 0, r1 = 0, prevTri = 0, l1 = 0, prevCirc = 0;
                        for (uint32_t p = 0, n = root, k = 0; n && k < 200; p = n, n = rd32(rdram, n + 0x24u), ++k)
                        {
                            const uint32_t bt = rd32(rdram, n + 0x14u);
                            // as origens são nós próprios: o L1 de finalizar (0x29, enxertado) vem antes do L1 delas (de 01/12 a 02/12 o
                            // R1+bola copiava a 0x29); as cópias (bola, triângulo) ainda contam para achar o nó de antes
                            const bool enx = isGraft(n);
                            if (bt == 0x4u && !l1 && !enx) l1 = n;
                            else if (bt == 0x20u && !prevCirc) prevCirc = p;
                            else if (bt == 0x30u && !src && !enx) src = n;
                            else if (bt == 0x90u && !alt && !enx) alt = n; // a Jade não tem triângulo+bola: usa o nó do quadrado+triângulo com outra animação
                            else if (bt == 0x8u && !r1 && !enx) r1 = n;
                            else if (bt == 0x10u && !prevTri) prevTri = p; // os R1+botão vêm antes do botão sozinho, como no Versus
                        }
                        const uint32_t c = head + 0x4D8u;
                        const bool cLigada = prevCirc && rd32(rdram, prevCirc + 0x24u) == c;
                        if (l1 && prevCirc && (!cLigada || rd32(rdram, c) != rd32(rdram, l1))) // cópia do golpe do L1 em R1+bola, antes da bola sozinha (o original fica; hookMatch o nega ao jogador); refeita se não bate com o L1
                        {
                            const uint32_t next = cLigada ? rd32(rdram, c + 0x24u) : rd32(rdram, prevCirc + 0x24u);
                            std::memcpy(rdram + c, rdram + l1, 0x38);
                            wr32(rdram, c + 0x14u, 0x20u); wr32(rdram, c + 0x8u, rd32(rdram, l1 + 0x8u) | 0x10000u);
                            wr32(rdram, c + 0x24u, next); wr32(rdram, prevCirc + 0x24u, c);
                        }
                        if (block == 68) src = r1;
                        else if (!src) src = alt;
                        if (src && prevTri && rd32(rdram, prevTri + 0x24u) != roll) // a Jade não tem triângulo+bola: sem esta checagem, a cópia do L1 era religada a cada quadro e apontava para si mesma (laço infinito na lista)
                        {
                            std::memcpy(rdram + roll, rdram + src, 0x38);
                            wr32(rdram, roll + 0x14u, 0x10u); wr32(rdram, roll + 0x8u, rd32(rdram, src + 0x8u) | 0x10000u);
                            if (block == 67) wr32(rdram, roll, 0x70Au);
                            wr32(rdram, roll + 0x24u, rd32(rdram, prevTri + 0x24u)); wr32(rdram, prevTri + 0x24u, roll);
                        }
                    }
                    const uint32_t held = 0xBA000u + j * 0x1000u;
                    const auto node = [&](uint32_t at, uint32_t anim, uint32_t flags, uint32_t button, uint32_t next) {
                        std::memset(rdram + at, 0, 0x38);
                        wr32(rdram, at, anim); wr32(rdram, at + 0x8u, flags); wr32(rdram, at + 0x10u, 0x141388u);
                        wr32(rdram, at + 0x14u, button); wr32(rdram, at + 0x1Cu, 0x40u); wr32(rdram, at + 0x24u, next); };
                    // Nó de pegar item depois da raiz. Também em quem já tem a lista "segurando item" própria (Kintaro 81, Ermac
                    // chefe), mas não tem o nó: sem ele o R2 não pegava nada. Só se ainda não estiver na lista: dois blocos com a mesma
                    // raiz (o nó vazio dos lutadores sem golpes) reinseririam um na frente do outro e fechariam um laço.
                    if (root && !inChain(rdram, root, head) && (rd32(rdram, entry + 0x44u) == 0u || fora))
                    {
                        node(head, 0x98u, 0x800000u, 0x2u, rd32(rdram, root + 0x24u));
                        wr32(rdram, root + 0x24u, head);
                    }
                    if (!root || (rd32(rdram, entry + 0x44u) != 0u && rd32(rdram, entry + 0x44u) != head + 0x38u)) continue; // já tem (ou já enxertado; a lista curta antiga é trocada)
                    // Lista "segurando item", cópia da do Liu Kang (57 nós): os 4 botões, e por direção do direcional (0x2000,
                    // 0x4000, 0x8000, 0x1000) os botões com e sem o inimigo naquela direção (bit alto, +0x08) e um nó 0xFFFF com
                    // a sublista que mira (+0x10 = 0x140010, +0x1C = alvo). Com só os 4 botões, o item ia reto para a frente.
                    static const uint32_t buttons[4] = {0x80u, 0x10u, 0x20u, 0x2u};
                    static const uint32_t dirs[4][2] = {{0x2000u, 0x0B30u}, {0x4000u, 0x0B3Du}, {0x8000u, 0x0B4Au}, {0x1000u, 0x0B57u}};
                    uint32_t at = held;
                    const auto add = [&](uint32_t anim, uint32_t f8, uint32_t f10, uint32_t button, uint32_t f1c, bool last) {
                        std::memset(rdram + at, 0, 0x38);
                        wr32(rdram, at, anim); wr32(rdram, at + 0x8u, f8); wr32(rdram, at + 0x10u, f10);
                        wr32(rdram, at + 0x14u, button); wr32(rdram, at + 0x1Cu, f1c); wr32(rdram, at + 0x24u, last ? 0u : at + 0x38u);
                        at += 0x38u; return at - 0x38u; };
                    for (uint32_t b : buttons) add(0x9Au, 0u, 0x141388u, b, 0x40u, false);
                    for (const auto &d : dirs)
                    {
                        const uint32_t hi = d[0] << 16;
                        for (uint32_t b : buttons) add(0x9Au, 0u, 0x141388u, d[0] | b, 0x40u, false);
                        for (uint32_t b : buttons) add(0x9Au, hi, 0x141388u, hi | b, 0x40u, false);
                        const uint32_t ff = add(0xFFFFu, 0u, 0x141388u, d[0], 0x40u, false);
                        const uint32_t next = at; // o próximo da lista principal vem depois da sublista
                        at += 0x38u * 4u;
                        uint32_t sub = ff + 0x38u;
                        for (uint32_t i = 0; i < 4; ++i)
                        {
                            const uint32_t sv = at; at = sub;
                            add(0x9Au, 0u, 0x140010u, hi | buttons[i], (d[1] << 16) | 0x40u, i == 3);
                            sub = at; at = sv;
                        }
                        wr32(rdram, ff + 0x20u, ff + 0x38u); wr32(rdram, ff + 0x24u, at);
                        (void)next;
                    }
                    add(0xFFFFu, 0x4u, 0x141388u, 0x100u, 0x40u, true);
                    wr32(rdram, entry + 0x44u, held);
                }
                // Fatality emprestada (pedido do usuário, 01/12): o L1 abre o FINISH HIM só para quem tem gerente de golpes finais
                // (8, um por lutador do Versus, 0x5BB2B8 + k*0x610, bloco em +0; func_121B28/func_125A98 procuram pelo bloco). Com o
                // Kung Lao fora da partida (só na reserva), o gerente dele passa a ser do jogador de fora do Versus (o 1 antes do 2):
                // o L1 abre o FINISH HIM com as setas e as fatalities do Kung Lao. Para quem não é do Versus o jogo não grava o pedido
                // que abre as setas (0x5BAF20 + 0 = obj+0x68; no Liu Kang sai ~60 quadros depois da pose): gravamos com 40 quadros
                // da pose do Kung Lao (0x1EF, que só sai do L1 de finalizar enxertado). Barra 400 e nível de fatality >= 1 seguem
                // as regras do jogo. PLANO_PERSONAGENS.md, "Fatality para quem não tem".
                {
                    constexpr uint32_t kPedido = 0x5BAF20u;
                    const auto blocoDe = [&](uint32_t j) { return static_cast<int32_t>(static_cast<int16_t>(rd32(rdram, 0x5E6B40u + j * 0x33C0u + 0x1E0Cu) >> 16)); };
                    int dono = -1;
                    bool klJoga = false;
                    for (uint32_t j = 0; j < 2; ++j)
                        if (objs[j])
                        {
                            if (blocoDe(j) == 1) klJoga = true;
                            else if (dono < 0 && foraVersus(blocoDe(j))) dono = static_cast<int>(j);
                        }
                    const uint32_t atual = rd32(rdram, kGerenteKL);
                    static int pose = 0;
                    if (atual == 1u || foraVersus(static_cast<int32_t>(atual))) // tabela montada (fora dela, não mexe)
                    {
                        // o gerente fica com quem o pegou no L1 (hookCanFinish) enquanto ele jogar; senão, o primeiro de fora do Versus
                        bool atualJoga = false;
                        for (uint32_t j = 0; j < 2; ++j)
                            if (objs[j] && foraVersus(blocoDe(j)) && static_cast<uint32_t>(blocoDe(j)) == atual)
                                atualJoga = true;
                        const uint32_t quer = klJoga || dono < 0 ? 1u : atualJoga ? atual : static_cast<uint32_t>(blocoDe(static_cast<uint32_t>(dono)));
                        if (atual != quer) wr32(rdram, kGerenteKL, quer);
                        uint32_t o = 0x5E6B40u; // quem tem o bloco do gerente (o que está na pose, se forem os dois)
                        for (uint32_t j = 0, achou = 0; j < 2; ++j)
                            if (objs[j] && static_cast<uint32_t>(blocoDe(j)) == quer && (!achou || rd32(rdram, 0x5E6B40u + j * 0x33C0u + 0x24u) == 0x1EFu))
                                o = 0x5E6B40u + j * 0x33C0u, achou = 1;
                        if (quer != 1u && rd32(rdram, o + 0x24u) == 0x1EFu)
                        {
                            if (++pose == 40 && rd32(rdram, kPedido) == 0u && rd32(rdram, kGerenteKL + 0x2Cu) == 0u)
                                wr32(rdram, kPedido, rd32(rdram, o + 0x68u));
                        }
                        else
                            pose = 0;
                    }
                    // Ko-op com o Kung Lao jogando e um parceiro de fora do Versus (pedido do usuário, 03/12): o gerente do Kung Lao é dele,
                    // então o parceiro ganha o 1º gerente (o do Liu Kang, livre: no Ko-op de dois com o Kung Lao, o Liu Kang não joga) com
                    // as entradas do Kung Lao e o bloco do parceiro. Medido em 03/12 no save do Johnny (gerente 0 com as entradas do Kung
                    // Lao): FINISH HIM, fatality (a carga sob demanda não depende de qual gerente), "FATALITY" e +600 de EXP. O original
                    // fica guardado na RAM em 0xDD000 ("MKSG", sobrevive ao save state) e volta quando o caso acaba; a cada quadro as
                    // entradas são conferidas com as do Kung Lao (a fase pode remontar os gerentes). O pedido das setas é o mesmo de cima.
                    {
                        constexpr uint32_t g0 = kGerenteKL - 0x610u, bak = 0xDD000u, kMagic = 0x47534B4Du; // "MKSG"
                        constexpr uint32_t kEntradas = 0x610u - 0x30u;
                        int parceiro = -1;
                        for (uint32_t j = 0; j < 2; ++j)
                            if (klJoga && objs[j] && foraVersus(blocoDe(j)))
                                parceiro = static_cast<int>(j);
                        const bool guardado = rd32(rdram, bak) == kMagic;
                        if (parceiro >= 0 && (guardado || rd32(rdram, g0) == 0u))
                        {
                            const uint32_t pb = static_cast<uint32_t>(blocoDe(static_cast<uint32_t>(parceiro)));
                            if (!guardado)
                            {
                                wr32(rdram, bak, kMagic), wr32(rdram, bak + 4u, rd32(rdram, g0));
                                std::memcpy(rdram + bak + 0x10u, rdram + g0 + 0x30u, kEntradas);
                            }
                            if (std::memcmp(rdram + g0 + 0x30u, rdram + kGerenteKL + 0x30u, kEntradas) != 0)
                                std::memcpy(rdram + g0 + 0x30u, rdram + kGerenteKL + 0x30u, kEntradas);
                            if (rd32(rdram, g0) != pb)
                                wr32(rdram, g0, pb);
                            static int pose0 = 0;
                            const uint32_t op = 0x5E6B40u + static_cast<uint32_t>(parceiro) * 0x33C0u;
                            if (rd32(rdram, op + 0x24u) == 0x1EFu)
                            {
                                if (++pose0 == 40 && rd32(rdram, kPedido) == 0u && rd32(rdram, g0 + 0x2Cu) == 0u)
                                    wr32(rdram, kPedido, rd32(rdram, op + 0x68u));
                            }
                            else
                                pose0 = 0;
                        }
                        else if (parceiro < 0 && guardado)
                        {
                            std::memcpy(rdram + g0 + 0x30u, rdram + bak + 0x10u, kEntradas);
                            wr32(rdram, g0, rd32(rdram, bak + 4u)), wr32(rdram, bak, 0u);
                        }
                    }
                }
                estatuaQuadro(rdram); // estátuas da Warrior Shrine (acima)
                // Raiden da história com o jogador também de Raiden (bloco 72; usuário, 03/12: "fica outro Raiden no mapa"): o
                // roteiro da cena acha o Raiden pelo bloco e pega o objeto do jogador, então o da história (um objeto de sala) nunca
                // roda a parte dele (+0x3224 fica -1) e fica de pé na sala. Ele fica como o jogo o deixa depois de sair (medido no
                // jogo com o Liu Kang): escondido (+0x70 = 1) e na origem. O Raiden não aparece como inimigo.
                if ((objs[0] && static_cast<int16_t>(rd32(rdram, 0x5E6B40u + 0x1E0Cu) >> 16) == 72) ||
                    (objs[1] && static_cast<int16_t>(rd32(rdram, 0x5E6B40u + 0x33C0u + 0x1E0Cu) >> 16) == 72))
                    for (uint32_t k = 3; k < 16; ++k)
                    {
                        const uint32_t o = 0x5E3780u + k * 0x33C0u;
                        if (static_cast<int16_t>(rd32(rdram, o + 0x1E0Cu) >> 16) == 72 && rd32(rdram, o + 0x70u) == 0u)
                        {
                            wr32(rdram, o + 0x70u, 1u);
                            for (uint32_t c = 0x80u; c <= 0x88u; c += 4u)
                                wr32(rdram, o + c, 0u);
                        }
                    }
                // Guarda contra laço na lista em pé: em 26/11 uma cópia enxertada apontou para si e o jogo travou ao percorrer a
                // lista. Achando laço (só pode vir de um enxerto), corta a aresta que fecha o ciclo antes de o jogo usar a lista.
                for (uint32_t j = 0; j < 2; ++j)
                {
                    const int32_t block = static_cast<int16_t>(rd32(rdram, 0x5E6B40u + j * 0x33C0u + 0x1E0Cu) >> 16);
                    if (!objs[j] || block < 0 || block >= 256)
                        continue;
                    if (const uint32_t cut = listCycleEdge(rdram, rd32(rdram, 0x5CCF88u + static_cast<uint32_t>(block) * 0x6Cu)))
                    {
                        wr32(rdram, cut + 0x24u, 0u);
                        static bool warned = false;
                        if (!warned)
                            warned = true, std::fprintf(stderr, "[rpg] laço na lista de golpes do bloco %d: cortado em 0x%X\n", block, cut);
                    }
                }
                g_state.coop = mode == 1u;
                const int32_t share = mode == 1u ? 2 : 1;
                if (g_state.active && save && mode <= 1u)
                    creditXpLocked(rdram, save, mode == 1u ? 2 : 1);
                if (g_state.active && save && objs[0] && mode <= 1u)
                {
                    const Config &c = cfg();
                    const uint32_t upgrade = std::min(rd32(rdram, save + 0xE0u), 4u);
                    const int32_t base = static_cast<int32_t>(rd32(rdram, 0x4EBC58u + 0x14u * upgrade + 4u * (mode + 1u)));
                    const int32_t units = static_cast<int32_t>(rd32(rdram, save + 0x90u));
                    int32_t want[2];
                    for (int j = 0; j < 2; ++j)
                        want[j] = static_cast<int32_t>(std::lround(base * (1.0 + effect(c, Vida, g_state.players[j].points[Vida]))));
                    const int32_t saveWant = mode == 1u ? (want[0] + want[1]) / 2 : want[0];
                    if (base > 0 && units > 0 && saveWant != static_cast<int32_t>(rd32(rdram, save + 0x94u)))
                        wr32(rdram, save + 0x94u, static_cast<uint32_t>(saveWant));
                    const bool regen = inGameplay(rdram);
                    for (int j = 0; j < 2; ++j)
                    {
                        const uint32_t obj = objs[j];
                        if (!obj || base <= 0 || units <= 0)
                            continue;
                        Player &p = g_state.players[j];
                        int32_t hp = static_cast<int32_t>(rd32(rdram, obj + 0x398u));
                        const int32_t oldMax = static_cast<int32_t>(rd32(rdram, obj + 0x3A0u)), max = units * want[j] / share;
                        if (max != oldMax) // vida a mais entra na vida atual; a menos (redistribuir) só limita
                        {
                            wr32(rdram, obj + 0x3A0u, static_cast<uint32_t>(max));
                            if (hp > 0)
                                hp = std::min(max, hp + std::max(0, max - oldMax));
                        }
                        if (hp > 0 && hp < max && regen)
                        {
                            const double r = max * effect(c, Regen, p.points[Regen]) / 60.0 + p.regenCarry; // 60 quadros/s
                            const int32_t add = static_cast<int32_t>(r);
                            p.regenCarry = r - add;
                            hp = std::min(max, hp + add);
                        }
                        if (hp > 0)
                            wr32(rdram, obj + 0x398u, static_cast<uint32_t>(hp));
                    }
                }
            }
            if (g_religarEstatuas) // fora da trava: liga de novo os gatilhos das estátuas (activatetrigger com os valores do roteiro)
            {
                g_religarEstatuas = false;
                const R5900Context keep = *ctx;
                for (uint32_t k = 0; k < 12u; ++k)
                    if (const uint32_t v = rd32(rdram, kEst + 0x40u + 4u * k); v && rd32(rdram, v) == 1u)
                    {
                        wr32(rdram, kEst + 0x30u + 8u, v);
                        ctx->r[4] = _mm_set_epi64x(0, 0), ctx->r[5] = _mm_set_epi64x(0, kEst + 0x30u);
                        g_origTrigger(rdram, ctx, runtime);
                        *ctx = keep;
                    }
            }
            if (g_spawnEstatua) // fora da trava: a função do jogo pode chamar outros ganchos
            {
                g_spawnEstatua = false;
                const R5900Context keep = *ctx;
                // Depois de uma luta, o lutador morto (Ermac 68, Stone Johnny Cage 86, os chefes das estátuas) fica num objeto escondido
                // (+0x70 = 1) e a definição não acha onde pôr o novo (medido no save de depois da luta do Ermac): remove esses tipos antes,
                // como o despchartype do roteiro (func_287F48(0x682690, lutador)).
                bool sobra = false;
                for (uint32_t k = 3; k < 16 && !sobra; ++k)
                {
                    const uint32_t o = 0x5E3780u + k * 0x33C0u;
                    const int32_t tipo = static_cast<int16_t>(rd32(rdram, o + 0x1E0Cu) >> 16);
                    bool chefe = tipo == 68 || tipo == 86;
                    for (const Estatua &e : kEstatuas)
                        chefe = chefe || chefeDe(e, tipo);
                    sobra = chefe && rd32(rdram, o + 0x70u) == 1u;
                }
                if (sobra) // despawnall do roteiro (func_2880B0(0x682690)): o despchartype não solta os mortos
                {
                    ctx->r[4] = _mm_set_epi64x(0, 0x682690);
                    g_origDespAll(rdram, ctx, runtime);
                    *ctx = keep;
                }
                // activatetrigger (func_364378): a1+8 = valores {liga, hash, índice...}. Depois da luta do Ermac o gatilho 3 já fica ligado
                // (bit 0x400 do +0x70 do objeto dele = desligado) e ligar de novo não solta nada: desliga (cópia dos valores com 0) e liga.
                if (const uint32_t v = rd32(rdram, kEst + 0x24u))
                    for (const uint32_t liga : {0u, 1u})
                    {
                        std::memcpy(rdram + kEst + 0x80u, rdram + v, 0x18);
                        wr32(rdram, kEst + 0x80u, liga), wr32(rdram, kEst + 0x30u + 8u, kEst + 0x80u);
                        ctx->r[4] = _mm_set_epi64x(0, 0), ctx->r[5] = _mm_set_epi64x(0, kEst + 0x30u);
                        g_origTrigger(rdram, ctx, runtime);
                        *ctx = keep;
                    }
                ctx->r[4] = _mm_set_epi64x(0, 0x6FB570), ctx->r[5] = _mm_set_epi64x(0, 15), ctx->r[6] = _mm_set_epi64x(0, -1), ctx->r[7] = _mm_set_epi64x(0, 0);
                g_origSpawnDef(rdram, ctx, runtime);
                *ctx = keep;
            }
            g_origFrame(rdram, ctx, runtime);
        }

        // Dificuldade: um jogo novo vira RPG se armado e no Hard; carregar um save lê o perfil do cartão.
        void hookDifficulty(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            const uint32_t difficulty = getRegU32(ctx, 4), ra = getRegU32(ctx, 31);
            {
                std::lock_guard<std::mutex> lock(g_mutex);
                if (ra == 0x130910u) // jogo novo (Single Player ou Ko-op -> personagem -> dificuldade)
                {
                    // Lutador escolhido com L1/R1 na tela de dificuldade: gravado no save quando a primeira sala é
                    // montada (antes disso o jogo ainda reescreve save+0xCC/0xD0 com a seleção).
                    g_fighterPending = g_fighter[0] >= 0 || g_fighter[1] >= 0;
                    const bool rpg = g_state.armed && difficulty == 2u;
                    g_state = State{};
                    g_state.active = rpg;
                    if (const char *xp = std::getenv("MKSM_RPG_TEST_XP"); rpg && xp) // roteiro de teste: começa com XP
                        for (Player &p : g_state.players)
                            p.xpGained = std::max(0LL, std::atoll(xp)), p.shownLevel = levelLocked(p);
                    if (rpg)
                        std::fprintf(stderr, "[rpg] jogo novo no modo RPG\n");
                }
                else if (ra == 0x1304F0u || ra == 0x141A08u) // carregar o save do cartão
                {
                    // Qual slot foi carregado: o que mais se parece com o bloco do save na RAM.
                    // Conta só onde algum dos dois tem dado: slots vazios (zeros) não ganham.
                    int slot = -1;
                    size_t best = 0;
                    const uint32_t save = saveBlock(rdram);
                    for (int k = 0; save && k < kSlots && kHeader + k * kSlotStride + kSlotSize <= g_card[0].size(); ++k)
                    {
                        const uint8_t *a = rdram + (save & 0x1FFFFFFu), *b = g_card[0].data() + kHeader + k * kSlotStride;
                        size_t same = 0, used = 0;
                        for (size_t i = 0; i < kSlotSize; ++i)
                            if (a[i] | b[i])
                                ++used, same += a[i] == b[i];
                        if (used > 0 && same * 2 > used && same > best)
                            best = same, slot = k;
                    }
                    State loaded;
                    const bool rpg = difficulty == 2u && slot >= 0 && readCard(0, slot, loaded);
                    g_state = rpg ? loaded : State{};
                    if (rpg)
                        std::fprintf(stderr, "[rpg] save RPG carregado (slot %d): nível %d\n", slot + 1, levelLocked(g_state.players[0]));
                }
            }
            g_origDifficulty(rdram, ctx, runtime);
        }

        // Portão da fatality na história: os comandos de roteiro isfatalityfull (0x128678), fatality (0x128630) e
        // fatalityover (0x1285C8) esperam a barra cheia e uma fatality que quem não é monge nem do Versus não tem.
        // Para eles, respondem "sim" sem mexer na barra (encher a barra trava a sala: PLANO_PERSONAGENS.md).
        // Só quando nenhum jogador ativo tem fatality: com um monge ou lutador do Versus no co-op, ele a faz.
        bool semFatality(const uint8_t *rdram)
        {
            const uint32_t save = saveBlock(rdram);
            if (!save || rd32(rdram, save + 0x88u) > 1u)
                return false;
            for (int j = 0; j < 2; ++j)
            {
                const int f = fighterId(rdram, save, j);
                if (f < 0)
                    continue;
                if (f == 0 || f == 1 || f == 82 || f == 83 || f == 84 || f == 88 || f == 89 || f == 90)
                    return false;
            }
            // Sala da fatality (categoria em 0x4AD58C até 1): desde 02/12 quem é de fora do Versus faz a fatality emprestada do Kung
            // Lao, e o usuário pediu (03/12) que o portão espere a fatality de verdade. Continuam abrindo sozinhos: antes da moeda da
            // fatality (save+0x4BE0 = 0), os corpos em que o L1 não chega ao FINISH HIM (Goros 47 e 57, Shao Kahn 64; PLANO_AJUSTES.md
            // A6) e as salas da Multality e da Brutality (categorias 2 e 3: o Kintaro 81 não mata com a Multality).
            if (rd32(rdram, 0x4AD58Cu) <= 1u && rd32(rdram, save + 0x4BE0u) >= 1u)
                for (int j = 0; j < 2; ++j)
                {
                    const int f = fighterId(rdram, save, j);
                    if (f >= 0 && foraVersus(f) && f != 47 && f != 57 && f != 64)
                        return false;
                }
            return true;
        }
        void hookFatFull(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            g_origFatFull(rdram, ctx, runtime);
            if (semFatality(rdram)) SET_GPR_U32(ctx, 2, 1u);
        }
        void hookFat(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            g_origFat(rdram, ctx, runtime);
            if (semFatality(rdram)) SET_GPR_U32(ctx, 2, 1u);
        }
        // Multality e Brutality de quem não tem (Johnny Cage e outros do Versus): a tabela de golpes finais da fase (entradas em
        // 0x5BDD58 + i*0x3C, quantidade em 0x5BE334, categoria em +0x14) não tem entrada de categoria 2 (Multality)
        // nem 3 (Brutality). Na sala que pede uma delas (0x4AD58C), a primeira fatality (categoria 4) vira essa: aparecem as setas dela. O jogo
        // cancela a execução, mas, acertadas as 4 setas (contador 0x5BDD50), fatalityover(categoria) responde sim.
        // shortcut: o inimigo não morre; é só o portão.
        // Um gerente de golpes finais por personagem (8, em 0x5BB2B8 + k*0x610): entradas em gerente+0x30 + i*0x3C,
        // quantidade em gerente+0x30+0x5DC, contador de setas em gerente+0x28. No co-op, cada jogador usa o seu.
        constexpr uint32_t kFinisherBase = 0x5BB2B8u, kFinisherStride = 0x610u, kFinishers = 8u;
        int32_t g_multEntry[kFinishers] = {-1, -1, -1, -1, -1, -1, -1, -1};
        uint32_t g_multCat = 0;
        bool g_multDone = false;
        // Multality e Brutality de verdade para quem é do Versus e não tem (Baraka 83, Reptile 84, Kitana 89 e Johnny Cage 90; usuário,
        // 03/12: com o Johnny as setas davam "golpe errado"): as entradas do Kung Lao de tipo 2 (as duas Multalities) e 3 (a Brutality),
        // do gerente 1, vão para o fim do gerente deles. Nelas o golpe de quem bate (+8: 0x1F4, 0x1F6, 0x20D) é uma animação normal do
        // Kung Lao, sem a carga sob demanda das fatalities (+0x18 = 0), então só valem com ele carregado (jogador 2 escondido no single,
        // a reserva no Ko-op). Sem essas animações registradas, as cópias saem e o gerente volta ao que era. Só escreve quando muda.
        void lendKungLaoFinishers(uint8_t *rdram)
        {
            constexpr uint32_t kMax = 25u; // (0x60C - 0x30) / 0x3C entradas por gerente
            const uint32_t kl = kFinisherBase + kFinisherStride, cnt = rd32(rdram, 0x6B3000u), tab = rd32(rdram, 0x6B3008u);
            const bool carregado = tab && cnt > 0x20Du && rd32(rdram, tab + 0x1F4u * 4u) && rd32(rdram, tab + 0x1F6u * 4u) &&
                                   rd32(rdram, tab + 0x20Du * 4u);
            uint32_t src[4] = {}, ns = 0;
            for (uint32_t i = 0, nk = std::min(rd32(rdram, kl + 0x60Cu), kMax); i < nk && ns < 4u; ++i)
            {
                const uint32_t e = kl + 0x30u + i * 0x3Cu, t = rd32(rdram, e + 0xCu);
                if ((t == 2u || t == 3u) && rd32(rdram, e + 0x8u))
                    src[ns++] = e;
            }
            const auto copia = [&](uint32_t e) { const uint32_t g = rd32(rdram, e + 0x4u); return g >= 0x43Bu && g <= 0x43Du; };
            for (uint32_t k = 2; k < kFinishers; ++k)
            {
                const uint32_t m = kFinisherBase + k * kFinisherStride, b = rd32(rdram, m), n0 = std::min(rd32(rdram, m + 0x60Cu), kMax);
                if (b != 83u && b != 84u && b != 89u && b != 90u)
                    continue;
                uint32_t n = n0;
                while (n && copia(m + 0x30u + (n - 1u) * 0x3Cu)) // as cópias de antes, no fim
                    --n;
                const uint32_t quer = carregado ? std::min(n + ns, kMax) : n;
                bool igual = quer == n0;
                for (uint32_t i = n; i < quer && igual; ++i)
                    igual = std::memcmp(rdram + m + 0x30u + i * 0x3Cu, rdram + src[i - n], 0x3C) == 0;
                if (igual)
                    continue;
                for (uint32_t i = n; i < quer; ++i)
                    std::memcpy(rdram + m + 0x30u + i * 0x3Cu, rdram + src[i - n], 0x3C);
                wr32(rdram, m + 0x60Cu, quer);
            }
        }
        void multalityLocked(uint8_t *rdram)
        {
            const uint32_t cat = rd32(rdram, 0x4AD58Cu);
            const bool want = cat == 2u || cat == 3u;
            for (uint32_t k = 0; k < kFinishers; ++k)
            {
                const uint32_t m = kFinisherBase + k * kFinisherStride, table = m + 0x30u;
                const uint32_t n = std::min<uint32_t>(rd32(rdram, table + 0x5DCu), 32u);
                int32_t &entry = g_multEntry[k];
                if (!want || (entry >= 0 && cat != g_multCat))
                {
                    if (entry >= 0 && static_cast<uint32_t>(entry) < n && rd32(rdram, table + entry * 0x3Cu + 0x14u) == g_multCat)
                        wr32(rdram, table + entry * 0x3Cu + 0x14u, 4u);
                    entry = -1;
                    continue;
                }
                if (entry < 0)
                {
                    int32_t first = -1;
                    bool converted = false, real = false;
                    for (uint32_t i = 0; i < n && !real; ++i)
                    {
                        const uint32_t e = table + i * 0x3Cu, c = rd32(rdram, e + 0x14u);
                        // As fatalities têm +0xC = 0x29A (func_126900): uma entrada da categoria pedida com essa marca é
                        // uma fatality já convertida (por exemplo, antes de um save state), não uma Multality de verdade.
                        if (c == cat && rd32(rdram, e + 0xCu) != 0x29Au)
                            real = true;
                        else if (c == cat && first < 0)
                            first = static_cast<int32_t>(i), converted = true;
                        else if (c == 4u && first < 0)
                            first = static_cast<int32_t>(i);
                    }
                    if (real || first < 0)
                        continue;
                    entry = first;
                    if (!converted)
                        wr32(rdram, table + first * 0x3Cu + 0x14u, cat);
                }
                if (rd32(rdram, m + 0x28u) >= 4u) // as 4 setas; o botão final não passa por esse contador
                    g_multDone = true;
            }
            if (!want)
                g_multDone = false;
            else
                g_multCat = cat;
        }

        void hookFatOver(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            const uint32_t arg = getRegU32(ctx, 4);
            g_origFatOver(rdram, ctx, runtime);
            if (semFatality(rdram))
                SET_GPR_U32(ctx, 2, 1u);
            std::lock_guard<std::mutex> lock(g_mutex);
            if (g_multDone && arg && rd32(rdram, arg) == g_multCat)
                SET_GPR_U32(ctx, 2, 1u);


            //iniciio codigo gerado

            //fim codigo gerado



        }

        // Chefe jogável: antes de abrir a fatality, func_127C08 varre os personagens da sala e, se o bloco de golpes
        // de algum for de chefe (func_127E30), a fatality fica travada para todos. O jogador escolhido como Shao
        // Kahn, Kintaro, Goro... caía nessa varredura. Nessa chamada, o bloco de um jogador não conta como chefe.
        // shortcut: um chefe inimigo com o mesmo bloco de um jogador também deixa de travar; raro (Shao contra Shao).
        void hookBossBlock(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            const int32_t block = static_cast<int16_t>(getRegU32(ctx, 5));
            g_origBossBlock(rdram, ctx, runtime);
            if (getRegU32(ctx, 31) != 0x127C8Cu || getRegU32(ctx, 2) == 0u)
                return;
            for (uint32_t j = 0; j < 2; ++j)
            {
                const uint32_t obj = 0x5E6B40u + j * 0x33C0u; // objeto de luta do jogador j (func_3025D0)
                if (rd32(rdram, 0x6826A8u + j * 4u) && static_cast<int16_t>(rd32(rdram, obj + 0x1E0Cu) >> 16) == block)
                    SET_GPR_U32(ctx, 2, 0u);
            }
        }

        void replace(PS2Runtime &runtime, uint32_t address, PS2Runtime::RecompiledFunction hook, PS2Runtime::RecompiledFunction &original)
        {
            original = runtime.lookupFunction(address);
            if (original)
                runtime.replaceFunction(address, hook);
            else
                std::fprintf(stderr, "[rpg] função 0x%X não encontrada: modo RPG incompleto\n", address);
        }
    }

    void install(PS2Runtime &runtime)
    {
        if (!selfTest())
            std::fprintf(stderr, "[rpg] autoteste da curva falhou (chaves RPG_* no mksm.ini?)\n");
        replace(runtime, 0x127E30u, hookBossBlock, g_origBossBlock);
        replace(runtime, 0x125AF0u, hookCanFinish, g_origCanFinish);
        replace(runtime, 0x1BB8A8u, hookStartRoom, g_origStartRoom);
        replace(runtime, 0x180810u, hookMsg, g_origMsg);
        replace(runtime, 0x3272F8u, hookSpawnDef, g_origSpawnDef);
        replace(runtime, 0x364378u, hookTrigger, g_origTrigger);
        replace(runtime, 0x287F48u, hookDesp, g_origDesp);
        replace(runtime, 0x2880B0u, hookDespAll, g_origDespAll);
        replace(runtime, 0x128678u, hookFatFull, g_origFatFull);
        replace(runtime, 0x128630u, hookFat, g_origFat);
        replace(runtime, 0x1285C8u, hookFatOver, g_origFatOver);
        replace(runtime, 0x284FE0u, hookDamage, g_origDamage);
        replace(runtime, 0x183978u, hookFrame, g_origFrame);
        replace(runtime, 0x16C968u, hookMatch, g_origMatch);
        replace(runtime, 0x1CE6E8u, hookLoadChar, g_origLoadChar);
        replace(runtime, 0x3195F8u, hookRequest, g_origRequest);
        replace(runtime, 0x3205E0u, hookRegAnims, g_origRegAnims);
        replace(runtime, 0x1DAF90u, hookDifficulty, g_origDifficulty);
        replace(runtime, 0x1CEE00u, hookRoom, g_origRoom);
    }

    Snapshot snapshot(int player)
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        Snapshot s;
        const Player &p = g_state.players[std::clamp(player, 0, 1)];
        s.active = g_state.active && g_inStory.load(std::memory_order_relaxed);
        s.coop = g_state.coop;
        s.maxLevel = cfg().maxLevel;
        s.cap = cfg().cap;
        for (int a = 0; a < AttrCount; ++a)
            s.caps[a] = capFor(cfg(), a);
        s.pointsPerLevel = cfg().pointsPerLevel;
        s.xpGained = p.xpGained;
        s.level = levelFor(cfg(), p.xpGained, &s.xpInLevel, &s.xpStep);
        s.freePoints = freeLocked(p);
        std::copy(std::begin(p.points), std::end(p.points), s.points);
        return s;
    }

    bool addPoint(int player, int attr)
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        Player *p = playerLocked(player);
        if (!g_state.active || !p || attr < 0 || attr >= AttrCount || freeLocked(*p) <= 0 || (capFor(cfg(), attr) && p->points[attr] >= capFor(cfg(), attr)))
            return false;
        ++p->points[attr];
        return true;
    }

    void resetPoints(int player)
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        if (Player *p = playerLocked(player))
            std::fill(std::begin(p->points), std::end(p->points), 0);
    }

    const char *attrName(int attr)
    {
        static const char *names[AttrCount] = {"Força", "Defesa", "Vida", "Roubo de vida", "Regeneração", "Sabedoria"};
        return attr >= 0 && attr < AttrCount ? names[attr] : "?";
    }

    std::string attrEffect(int attr, int points)
    {
        const double pct = effect(cfg(), attr, points) * 100.0;
        char text[64];
        switch (attr)
        {
            case Forca: std::snprintf(text, sizeof(text), "+%.0f%% de dano causado", pct); break;
            case Defesa: std::snprintf(text, sizeof(text), "-%.0f%% de dano recebido", pct); break;
            case Vida: std::snprintf(text, sizeof(text), "+%.0f%% de vida máxima", pct); break;
            case Roubo: std::snprintf(text, sizeof(text), "cura %.0f%% do dano causado", pct); break;
            case Regen: std::snprintf(text, sizeof(text), "%.1f%% da vida por segundo", pct); break;
            case Sabedoria: std::snprintf(text, sizeof(text), "+%.0f%% de XP para o nível", pct); break;
            default: text[0] = '\0';
        }
        return text;
    }

    int takeLevelUps(int player, int &newLevel)
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        Player *p = playerLocked(player);
        if (!p)
            return 0;
        const int n = p->levelUps;
        p->levelUps = 0;
        newLevel = p->shownLevel;
        return n;
    }

    // Diálogo "Select Difficulty" aberto (RAM do menu, A7) e o cursor: 0x6FA678 é 0 no Hard, 1 no Normal.
    bool difficultyScreen(const uint8_t *rdram, bool &cursorHard)
    {
        // Diálogo "Sim/Não" do menu (0x5CC634 = 1, 0x5CC608 = 2) fora de uma partida (0x50BC14 = 0) e fora do Load Game
        // (0x4AFC1C = 0). 0x5BE708, usado antes, pisca e fazia o L3 falhar.
        const bool open = rd32(rdram, 0x5CC634u) == 1u && rd32(rdram, 0x5CC608u) == 2u && rd32(rdram, 0x4F4B68u) == 0u &&
        rd32(rdram, 0x50BC14u) == 0u && rd32(rdram, 0x4AFC1Cu) == 0u;
        cursorHard = open && rd32(rdram, 0x6FA678u) == 0u;
        return open;
    }

    void setInStory(bool on) { g_inStory.store(on, std::memory_order_relaxed); }
    bool inStory() { return g_inStory.load(std::memory_order_relaxed); }

    int fighterPick(int player)
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        return player >= 0 && player < 2 ? g_fighter[player] : -1;
    }

    void setFighterPick(int player, int id)
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        if (player >= 0 && player < 2)
            g_fighter[player] = id;
    }

    bool armed()
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        return g_state.armed;
    }

    void setArmed(bool on)
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_state.armed = on;
    }

    bool slotIsRpg(int port, int slot, int &level)
    {
        // A tela de load pergunta a cada quadro: os arquivos são relidos no máximo uma vez por segundo.
        static std::mutex cacheMutex;
        static double readAt[2] = {-10.0, -10.0};
        static int cached[2][kSlots] = {};
        if (port < 0 || port > 1 || slot < 0 || slot >= kSlots)
            return false;
        std::lock_guard<std::mutex> lock(cacheMutex);
        const double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        if (now - readAt[port] >= 1.0)
        {
            for (int k = 0; k < kSlots; ++k)
            {
                State s;
                cached[port][k] = readCard(port, k, s) ? levelFor(cfg(), s.players[0].xpGained) : 0;
            }
            readAt[port] = now;
        }
        level = cached[port][slot];
        return level > 0;
    }

    // A lista da tela "Load Game" tem 9 itens; 0x5B9990 e 0x5D5448 valem 9 só nela (A6, comparando a RAM).
    bool loadScreen(const uint8_t *rdram)
    {
        const bool dialog = rd32(rdram, 0x5CC634u) == 1u && rd32(rdram, 0x5CC608u) == 2u; // "No/Yes" por cima da lista
        // A seleção do Versus também é uma lista de 9: 0x4AFC1C e 0x64D8B0 valem 1 só no Load Game.
        return rd32(rdram, 0x5B9990u) == 9u && rd32(rdram, 0x5D5448u) == 9u && rd32(rdram, 0x4AFC1Cu) == 1u &&
        rd32(rdram, 0x64D8B0u) == 1u && rd32(rdram, 0x4F4B68u) == 0u && !dialog;
    }

    void noteCardFile(int port, const std::string &path)
    {
        if (port < 0 || port > 1)
            return;
        std::lock_guard<std::mutex> lock(g_mutex);
        g_cardPath[port] = path;
        g_card[port] = readFile(path);
    }

    // O jogo gravou (um pedaço de) o save: os slots que mudaram recebem o perfil, ou perdem o RPG num jogo normal.
    void onCardWrite(int port, const std::string &path)
    {
        if (port < 0 || port > 1)
            return;
        std::lock_guard<std::mutex> lock(g_mutex);
        std::vector<uint8_t> now = readFile(path);
        const std::vector<uint8_t> &before = g_card[port];
        for (int k = 0; k < kSlots; ++k)
        {
            const size_t at = kHeader + k * kSlotStride;
            if (at + kSlotSize > now.size())
                break;
            const bool changed = before.size() < at + kSlotSize || !std::equal(now.begin() + at, now.begin() + at + kSlotSize, before.begin() + at);
            if (changed)
                writeCardLocked(port, k);
        }
        g_card[port] = std::move(now);
        g_cardPath[port] = path;
    }

    bool selfTest()
    {
        Config c; // os padrões do plano, independentes do mksm.ini
        c.xpFirst = 300, c.xpStep = 100, c.xpAccel = 50, c.maxLevel = 100, c.cap = 20, c.enemyDamage = c.enemyHealth = 30, c.enemyPerLevel = 0;
        c.capWisdom = 5;
        c.xpExtra[0] = c.xpExtra[1] = c.xpExtra[2] = 0; // a tabela abaixo é a curva base; os acréscimos são conferidos depois
        const double per[AttrCount] = {5, 3, 5, 1, 0.1, 3};
        std::copy(std::begin(per), std::end(per), c.perPoint);
        const int64_t xps[] = {0, 299, 300, 699, 700, 1250, 2000, 10500, 71250, 8357249, 8357250, 999999999};
        const int levels[] = {1, 1, 2, 2, 3, 4, 5, 10, 20, 99, 100, 100};
        for (size_t i = 0; i < std::size(xps); ++i)
            if (levelFor(c, xps[i]) != levels[i])
                return false;
        int64_t in = 0, step = 0;
        if (levelFor(c, 0, &in, &step) != 1 || in != 0 || step != 300 || (levelFor(c, 1000, &in, &step), in != 300 || step != 550))
            return false;
        Config e = c; // com os acréscimos por faixa: +100 até o 10, +200 do 10 ao 29, +300 do 30 em diante
        e.xpExtra[0] = 100, e.xpExtra[1] = 200, e.xpExtra[2] = 300;
        if (stepCost(e, 1) != 400 || stepCost(e, 4) != 850 || stepCost(e, 9) != 2600 || stepCost(e, 10) != 3200 ||
            stepCost(e, 29) != 22200 || stepCost(e, 30) != 23800 || levelFor(e, 399) != 1 || levelFor(e, 400) != 2)
            return false;
        if (capFor(c, Sabedoria) != 5 || capFor(c, Forca) != 20)
            return false;
        { // guarda de laço das listas de golpes: lista que termina → 0; ciclo → o nó que o fecha
            std::vector<uint8_t> ram(0x400, 0);
            wr32(ram.data(), 0x124u, 0x140u), wr32(ram.data(), 0x164u, 0x180u), wr32(ram.data(), 0x1A4u, 0u);
            if (listCycleEdge(ram.data(), 0x100u) != 0u || !inChain(ram.data(), 0x100u, 0x180u) || inChain(ram.data(), 0x100u, 0x1C0u))
                return false;
            wr32(ram.data(), 0x1A4u, 0x140u);
            if (listCycleEdge(ram.data(), 0x100u) != 0x180u)
                return false;
            wr32(ram.data(), 0x164u, 0x140u); // nó que aponta para si (o caso de 26/11)
            if (listCycleEdge(ram.data(), 0x100u) != 0x140u)
                return false;
        }
        { // vagas de R1 + botão: raiz quadrado sozinho, R1+triângulo (ocupa), R2+triângulo (sem vaga: sobra), R1 sozinho, R2
          // sozinho. O R2 sozinho escolhe antes: bola (a raiz é quadrado, fica por último); o R1 sozinho fica com o quadrado.
            std::vector<uint8_t> ram(0x400, 0);
            const uint32_t nodes[5][2] = {{0u, 0x80u}, {0x10000u, 0x10u}, {0x20000u, 0x10u}, {0u, 0x8u}, {0u, 0x2u}};
            for (uint32_t i = 0; i < 5; ++i)
            {
                const uint32_t at = 0x100u + i * 0x38u;
                wr32(ram.data(), at + 0x8u, nodes[i][0]), wr32(ram.data(), at + 0x14u, nodes[i][1]), wr32(ram.data(), at + 0x24u, i < 4 ? at + 0x38u : 0u);
            }
            uint32_t src[kMaxCopies] = {}, dst[kMaxCopies] = {}, mod[kMaxCopies] = {};
            bool sobra = false;
            if (planR1Copies(ram.data(), 0x100u, src, dst, mod, sobra) != 2u || src[0] != 0x1E0u || dst[0] != 0x20u || mod[0] != 0x10000u ||
                src[1] != 0x1A8u || dst[1] != 0x80u || mod[1] != 0x10000u || !sobra)
                return false;
            // como o Sub-Zero Boss: R1 + quadrado, triângulo e bola ocupados, R2 + quadrado e triângulo próprios; o L1 sozinho vai
            // para R2 + bola
            const uint32_t sz[6][2] = {{0x10000u, 0x80u}, {0x10000u, 0x10u}, {0x10000u, 0x20u}, {0x20000u, 0x80u}, {0x20000u, 0x10u}, {0u, 0x4u}};
            for (uint32_t i = 0; i < 6; ++i)
            {
                const uint32_t at = 0x100u + i * 0x38u;
                wr32(ram.data(), at + 0x8u, sz[i][0]), wr32(ram.data(), at + 0x14u, sz[i][1]), wr32(ram.data(), at + 0x24u, i < 5 ? at + 0x38u : 0u);
            }
            if (planR1Copies(ram.data(), 0x100u, src, dst, mod, sobra) != 1u || src[0] != 0x218u || dst[0] != 0x20u || mod[0] != 0x20000u || !sobra)
                return false;
        }
        { // golpes emprestados: viram cópia os básicos (face sem o X, sem condição) e os especiais de R1 + face (com o nível em
          // +0x0C); o L1 de finalizar, o X e o R1 + R2 não; encadeados até next; e "sem golpes" = só o nó vazio fora dos enxertos
            std::vector<uint8_t> ram(0xDC000, 0);
            const uint32_t nodes[6][4] = {{0x1A7u, 0u, 0u, 0x80u}, {0x1D0u, 0x10010000u, 0x201u, 0x80u}, {0x193u, 0x100u, 0u, 0x10u},
                                          {0x29u, 0u, 0x2000u, 0x4u}, {0x40u, 0u, 0u, 0x40u}, {0x1ECu, 0x80010000u, 0x201u, 0x2u}};
            for (uint32_t i = 0; i < 6; ++i)
            {
                const uint32_t at = 0x100u + i * 0x38u;
                wr32(ram.data(), at, nodes[i][0]), wr32(ram.data(), at + 0x8u, nodes[i][1]), wr32(ram.data(), at + 0xCu, nodes[i][2]);
                wr32(ram.data(), at + 0x14u, nodes[i][3]), wr32(ram.data(), at + 0x20u, 0x700u + i), wr32(ram.data(), at + 0x24u, i < 5 ? at + 0x38u : 0u);
            }
            const Botao semR1Q[1] = {{0x80u, 0x10000u}}; // troca no R1 + quadrado: o especial do doador nesse botão sai
            if (copyBorrowedNodes(ram.data(), 0x100u, 0xD9000u, 0x7F0u, 146, semR1Q, 1) != 2u || rd32(ram.data(), 0xD9038u) != 0x193u)
                return false;
            if (copyBorrowedNodes(ram.data(), 0x100u, 0xD8000u, 0x7F0u, 146) != 3u || rd32(ram.data(), 0xD8000u) != 0x1A7u ||
                rd32(ram.data(), 0xD8024u) != 0xD8038u || rd32(ram.data(), 0xD8038u) != 0x1D0u || rd32(ram.data(), 0xD8044u) != 0x201u ||
                rd32(ram.data(), 0xD8070u) != 0x193u || rd32(ram.data(), 0xD8090u) != 0x702u || rd32(ram.data(), 0xD8094u) != 0x7F0u)
                return false;
            wr32(ram.data(), 0x400u, 0xFFFFu), wr32(ram.data(), 0x424u, 0xB9000u), wr32(ram.data(), 0xB9024u, 0xD8000u), wr32(ram.data(), 0xD8094u, 0u);
            if (!onlyEmptyNodes(ram.data(), 0x400u))
                return false;
            wr32(ram.data(), 0xD8094u, 0x100u); // depois dos enxertos, um nó próprio com golpe
            if (onlyEmptyNodes(ram.data(), 0x400u))
                return false;
        }
        { // agarrão que espera: toque curto sai ao soltar; segurado sai no quadro kGrabHold; golpe no meio (used) cancela
            GrabWait w{};
            uint32_t gf = 0u;
            for (int i = 0; i < 3; ++i)
                if (grabWaitStep(w, true, gf) != 0xFFFFu) return false;
            if (grabWaitStep(w, false, gf) != 0u || gf != 0u || grabWaitStep(w, false, gf) != 0xFFFFu)
                return false;
            for (int i = 1; i < kGrabHold; ++i)
                if (grabWaitStep(w, true, gf) != 0xFFFFu) return false;
            if (grabWaitStep(w, true, gf) != 0u || gf != 0x20000u)
                return false;
            w.used = true;
            if (grabWaitStep(w, true, gf) != 0xFFFFu || grabWaitStep(w, false, gf) != 0xFFFFu)
                return false;
            grabWaitStep(w, true, gf), w.used = true; // R2 + botão no começo do toque
            if (grabWaitStep(w, false, gf) != 0xFFFFu)
                return false;
        }
        { // trocas de golpe: lê o botão, o padrão da Sonya (sem chave no ambiente) e escolhe o nó do doador
            Botao b{};
            if (!lerBotao("R1T", b) || b.bt != 0x10u || b.f8 != 0x10000u || !lerBotao("O", b) || b.bt != 0x20u || b.f8 != 0u ||
                lerBotao("R3Q", b) || lerBotao("TT", b) || lerBotao("", b))
                return false;
            Troca tr[9];
            bool chave75 = false; // com alguma GOLPE_75_* no ambiente, o padrão da Sonya não vale e o teste dele pula
            for (const char *bn : kBotoes)
                chave75 = chave75 || std::getenv((std::string("GOLPE_75_") + bn).c_str());
            if (!chave75 &&
                (trocasDe(75, tr) != 1u || tr[0].doador != 0 || tr[0].recebe.bt != 0x20u || tr[0].recebe.f8 != 0x10000u ||
                 tr[0].doa.bt != 0x80u || tr[0].doa.f8 != 0x10000u))
                return false;
            std::vector<uint8_t> ram(0x1000, 0);
            // lista do doador: R1+triângulo do nível 5, R1+triângulo do nível 1, triângulo com condição, triângulo sem condição
            const uint32_t nos[4][3] = {{0x10010000u, 0x210u, 0x10u}, {0x10010000u, 0x201u, 0x10u}, {0u, 0x2000u, 0x10u}, {0x100u, 0u, 0x10u}};
            for (uint32_t i = 0; i < 4; ++i)
            {
                const uint32_t at = 0x100u + i * 0x38u;
                wr32(ram.data(), at + 0x8u, nos[i][0]), wr32(ram.data(), at + 0xCu, nos[i][1]), wr32(ram.data(), at + 0x14u, nos[i][2]);
                wr32(ram.data(), at + 0x24u, i < 3 ? at + 0x38u : 0u);
            }
            if (donorNode(ram.data(), 0x100u, {0x10u, 0x10000u}) != 0x138u || donorNode(ram.data(), 0x100u, {0x10u, 0u}) != 0x1A8u ||
                donorNode(ram.data(), 0x100u, {0x20u, 0u}) != 0u)
                return false;
        }
        { // lista do ar do Kung Lao: a da tabela, conferida pelo primeiro nó (o especial do ar, R1 + quadrado 0x1C1)
            std::vector<uint8_t> ram(0x5D0000, 0);
            const uint32_t tab = 0x5CCF88u + 0x6Cu, ar = 0x1000u;
            wr32(ram.data(), tab, 0x2000u), wr32(ram.data(), tab + 0xCu, ar);
            wr32(ram.data(), ar, 0x1C1u), wr32(ram.data(), ar + 0x8u, 0x10010000u), wr32(ram.data(), ar + 0x14u, 0x80u);
            if (klAirList(ram.data()) != ar)
                return false;
            wr32(ram.data(), ar, 0x1A7u); // outro golpe no lugar: não usa
            if (klAirList(ram.data()) != 0u)
                return false;
        }
        { // frase das estátuas: "\n" escrito vira quebra, acento sai, outro caractere fora do ASCII some, até 0xFF bytes
            if (fraseJogo("Ol\xC3\xA1\\nmundo \xC3\x87\xE2\x80\x99!") != "Ola\nmundo C!" || fraseJogo(std::string(300, 'a').c_str()).size() != 0xFFu)
                return false;
        }
        { // ganho de barra: golpe próprio e o da sublista (combo) ganham, o enxerto e quem já tinha ganho não mudam
            std::vector<uint8_t> ram(0xBA000, 0);
            const uint32_t tab = 0x1000u, recA = 0x2000u, recB = 0x2100u, recC = 0x2200u, recD = 0x2300u;
            wr32(ram.data(), tab + 1u * 4u, recA), wr32(ram.data(), tab + 2u * 4u, recB), wr32(ram.data(), tab + 3u * 4u, recC), wr32(ram.data(), tab + 4u * 4u, recD);
            ram[recD + 0x66u] = 40u;
            wr32(ram.data(), 0x100u, 1u), wr32(ram.data(), 0x124u, 0xB9118u), wr32(ram.data(), 0x120u, 0x200u); // próprio (anim 1) → enxerto
            wr32(ram.data(), 0xB9118u, 2u), wr32(ram.data(), 0xB9118u + 0x24u, 0x300u);                         // enxerto (anim 2) → próprio
            wr32(ram.data(), 0x300u, 4u);                                                                       // anim 4: já tinha 40
            wr32(ram.data(), 0x200u, 0x01000003u);                                                              // sublista: anim 3
            if (giveBarGain(ram.data(), 0x100u, 10u, 5u, tab) != 2u || ram[recA + 0x66u] != 10u || ram[recB + 0x66u] != 0u ||
                ram[recC + 0x66u] != 10u || ram[recD + 0x66u] != 40u || giveBarGain(ram.data(), 0x100u, 10u, 5u, tab) != 0u)
                return false;
        }
        { // inimigo com o bloco de um jogador: depois do enxerto, o primeiro nó próprio do mesmo botão, só se não tem condição
            std::vector<uint8_t> ram(0xBA000, 0);
            wr32(ram.data(), 0xB9118u + 0x14u, 0x2u), wr32(ram.data(), 0xB9118u + 0x24u, 0x100u);  // enxerto R2 → próprio quadrado
            wr32(ram.data(), 0x100u + 0x14u, 0x80u), wr32(ram.data(), 0x100u + 0x24u, 0xB9150u);   // → enxerto R2 → próprio R2
            wr32(ram.data(), 0xB9150u + 0x14u, 0x2u), wr32(ram.data(), 0xB9150u + 0x24u, 0x138u);
            wr32(ram.data(), 0x138u + 0x14u, 0x2u);
            if (ownTwin(ram.data(), 0xB9118u, 0u) != 0x138u)
                return false;
            wr32(ram.data(), 0x138u + 0x8u, 0x800000u); // com condição que não sabe conferir: não arrisca
            if (ownTwin(ram.data(), 0xB9118u, 0u) != 0u)
                return false;
            wr32(ram.data(), 0x138u + 0x8u, 0u), wr32(ram.data(), 0x138u + 0x14u, 0x10u); // nenhum próprio com esse botão
            if (ownTwin(ram.data(), 0xB9118u, 0u) != 0u)
                return false;
            // R1 + R2 (próprio, pede o R1 segurado) antes do R2 sozinho: sem o R1 pula para o sozinho; com o R1 fica o R1 + R2
            wr32(ram.data(), 0x138u + 0x14u, 0x2u), wr32(ram.data(), 0x100u + 0x14u, 0x2u), wr32(ram.data(), 0x100u + 0x8u, 0x10000u);
            wr32(ram.data(), 0xB9118u + 0x24u, 0x100u), wr32(ram.data(), 0x100u + 0x24u, 0x138u);
            if (ownTwin(ram.data(), 0xB9118u, 0u) != 0x138u || ownTwin(ram.data(), 0xB9118u, 0x8u) != 0x100u)
                return false;
        }
        if (levelStartXp(c, 1) != 0 || levelStartXp(c, 3) != 700 || levelStartXp(e, 3) != 900)
            return false;
        const auto near = [](double a, double b) { return std::fabs(a - b) < 1e-9; };
        return near(effect(c, Forca, 20), 1.0) && near(effect(c, Defesa, 20), 0.6) && near(effect(c, Defesa, 40), 0.9) &&
        near(effect(c, Regen, 200), 0.1) && near(effect(c, Sabedoria, 1), 0.03) && dealtDamage(c, 100, 4, 1) == 92 &&
        dealtDamage(c, 100, 0, 1) == 77 && takenDamage(c, 100, 0, 1) == 130 && takenDamage(c, 1, 20, 1) == 1;
    }
}

namespace mksm_rpg
{
    // Debug save state: the RPG balance goes back with the game (XP must not count twice).
    void saveState(ps2x::savestate::Writer &w)
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        w.pod(g_state), w.pod(g_fighter), w.pod(g_fighterPending);
    }
    void loadState(ps2x::savestate::Reader &r)
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        r.pod(g_state), r.pod(g_fighter), r.pod(g_fighterPending);
    }
}
