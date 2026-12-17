// Modo RPG do Shaolin Monks (PLANO_RPG.md). Endereços achados nas tarefas A1-A7 (anotados no plano):
//   XP:          saldo de cada jogador em [0x4D8B80]+0x4BA4+(j-1)*0x60; func_174C30 e o combate (func_1744A0) gravam nele.
//   Dano:        func_284FE0(objeto, dano) desconta a vida em obj+0x398 (máxima em obj+0x3A0); dano <= 0 cura.
//   Jogadores:   objeto do jogador 1 em [0x6826A8], do 2 em [0x6826AC].
//   Vida máxima: save+0x90 (blocos) × save+0x94 (vida por bloco, da tabela 0x4EBC58 por upgrade e modo).
//   Quadro:      func_183978 copia a vida do jogador para o save a cada quadro de jogo.
//   Dificuldade: func_1DAF90(1 Normal, 2 Hard) grava save+0xD4; jogo novo chama de 0x130908 (ra 0x130910), carregar de 0x1304E8.
// Com o modo desligado, cada troca chama a original sem tocar em nada (regra 1 do plano).
#include "mksm_rpg.h"
#include "mksm_idioma.h"
#include "mksm_mods.h"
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
#include <bit>
#include <map>
#include <sstream>
#include "mksm_itens.inc"
#include <cstdlib>
#include <utility>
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
            // Curva mais barata (usuário, 12/12: árvore grande, XP mais fácil): 400, 480, 560... a campanha inteira chega ao ~nível 40.
            double xpFirst = envNumber("RPG_XP_PRIMEIRO", 400), xpStep = envNumber("RPG_XP_AUMENTO", 80), xpAccel = envNumber("RPG_XP_ACELERA", 0);
            int maxLevel = std::clamp(static_cast<int>(envNumber("RPG_NIVEL_MAX", 100)), 2, 1000);
            int pointsPerLevel = std::clamp(static_cast<int>(envNumber("RPG_PONTOS_POR_NIVEL", 1)), 1, 100);
            int pontosPorChefe = std::clamp(static_cast<int>(envNumber("RPG_PONTOS_POR_CHEFE", 1)), 0, 10); // chefe da história derrotado
            bool refazerLivre = envNumber("RPG_REFAZER_LIVRE", 0) != 0; // refazer a árvore sem gastar (testes)
            bool loseXpOnDeath = envNumber("RPG_PERDE_XP_AO_MORRER", 1) != 0; // morreu e continuou: perde o XP desde o checkpoint
            // Acréscimo por degrau (usuário, 17/11): +100 até o nível 10, +200 do 10 ao 29, +300 do 30 em diante.
            double xpExtra[3] = {envNumber("RPG_XP_EXTRA_1", 0), envNumber("RPG_XP_EXTRA_2", 0), envNumber("RPG_XP_EXTRA_3", 0)};
                double enemyDamage = envNumber("RPG_INIMIGO_DANO", 30), enemyHealth = envNumber("RPG_INIMIGO_VIDA", 30);
                double enemyPerLevel = envNumber("RPG_INIMIGO_POR_NIVEL", 0);
            // Dificuldade que cresce (PLANO_ARVORE.md §6): % a mais no dano e na vida dos inimigos por chefe derrotado (a partir
            // do seguinte a RPG_INIMIGO_DESDE_CHEFE) e por moeda (bits em save+0x4BE4), até RPG_INIMIGO_EXTRA_MAX; chefes à parte.
            double enemyPerBoss = envNumber("RPG_INIMIGO_POR_CHEFE", 6), enemyPerCoin = envNumber("RPG_INIMIGO_POR_MOEDA", 4);
            int enemyFromBoss = static_cast<int>(envNumber("RPG_INIMIGO_DESDE_CHEFE", 1));
            double enemyExtraMax = envNumber("RPG_INIMIGO_EXTRA_MAX", 100), bossHealth = envNumber("RPG_CHEFE_VIDA", 50);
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

        double enemyScale(const Config &c, double base, int level, double extra = 0.0) { return 1.0 + (base + c.enemyPerLevel * (level - 1) + extra) / 100.0; }

        // Efeitos de um jogador (PLANO_ARVORE.md §4): os "aumentado" somam (fração, 0,15 = 15%); os "mais/menos" multiplicam
        // (1,4 = 40% mais). Os tetos de 3.3 valem no fim: dano recebido nunca abaixo de 10%, regeneração até 10%/s.
        enum Ef
        {
            EfDano, EfDefesa, EfVida, EfRoubo, EfRegen, EfXp,                                   // aumentado
            EfDanoMais, EfRecebidoMais, EfVidaMais, EfRegenMais, EfXpMais, EfRouboMais,         // mais/menos
            EfDanoCombo, EfDanoEspecial, EfGolpeFinal, EfSede, EfPeleFechada, EfMuralha, EfAdrenalina, EfCacador, // especiais
            EfUltimoSuspiro, EfImortal, EfSabio, EfEloIrmaos, EfFuriaSemFim, EfCarniceiro,     // chaves (1 = pega)
            EfCount
        };
        struct Efeitos
        {
            double v[EfCount];
            Efeitos() { for (int i = 0; i < EfCount; ++i) v[i] = i >= EfDanoMais && i <= EfRouboMais ? 1.0 : 0.0; }
        };
        double rouboFrac(const Efeitos &e) { return e.v[EfRoubo] * e.v[EfRouboMais]; }
        // Dano a mais no combate: Fúria Sem Fim (+2% por acerto do combo, até +40%), dano de combo (do 5º acerto), Adrenalina
        // (3 s depois de apanhar), Caçador de Demônios (Onis, Tarkatas, demônios) e dano de especial (R1 + botão).
        double bonusCombate(const Efeitos &e, int combo, uint32_t desdeGolpe, bool demonio, bool especial)
        {
            double x = 1.0;
            if (e.v[EfFuriaSemFim] > 0)
                x *= 1.0 + std::min(0.4, 0.02 * std::max(0, combo - 1));
            if (combo >= 5)
                x *= 1.0 + e.v[EfDanoCombo];
            if (desdeGolpe < 180u)
                x *= 1.0 + e.v[EfAdrenalina];
            if (demonio)
                x *= 1.0 + e.v[EfCacador];
            if (especial)
                x *= 1.0 + e.v[EfDanoEspecial];
            return x;
        }
        // Dano a mais pela situação: Último Suspiro (vida de quem bate) e Golpe Final (inimigo com menos de 20% de vida).
        double bonusSituacao(const Efeitos &e, int32_t hp, int32_t max, int32_t alvoHp, int32_t alvoMax)
        {
            double x = 1.0;
            if (e.v[EfUltimoSuspiro] > 0 && max > 0)
                x *= hp * 4 < max ? 1.6 : hp * 4 > max * 3 ? 0.8 : 1.0;
            if (alvoMax > 0 && alvoHp * 5 < alvoMax)
                x *= 1.0 + e.v[EfGolpeFinal];
            return x;
        }
        double danoMult(const Efeitos &e) { return (1.0 + e.v[EfDano]) * e.v[EfDanoMais]; }
        double recebidoMult(const Efeitos &e) { return std::max(0.1, (1.0 - std::min(e.v[EfDefesa], 0.9)) * e.v[EfRecebidoMais]); }
        double vidaMult(const Efeitos &e) { return (1.0 + e.v[EfVida]) * e.v[EfVidaMais]; }
        double regenPorSegundo(const Efeitos &e) { return std::min(e.v[EfRegen], 0.1) * e.v[EfRegenMais]; }
        double xpMult(const Efeitos &e) { return (1.0 + e.v[EfXp]) * e.v[EfXpMais]; }
        // Dano que o jogador causa e recebe, já com o Desafio RPG (3.11).
        int32_t dealtDamage(const Config &c, int32_t base, const Efeitos &e, int level, double extra = 0.0, bool chefe = false)
        {
            const double d = base * danoMult(e) / enemyScale(c, c.enemyHealth, level, extra) / (chefe ? 1.0 + c.bossHealth / 100.0 : 1.0);
            return std::max<int32_t>(1, static_cast<int32_t>(std::lround(d)));
        }
        int32_t takenDamage(const Config &c, int32_t base, const Efeitos &e, int level, double extra = 0.0)
        {
            const double d = base * enemyScale(c, c.enemyDamage, level, extra) * recebidoMult(e);
            return std::max<int32_t>(1, static_cast<int32_t>(std::lround(d)));
        }

        // Habilidades ativas (pedido do usuário, 12/12): nós da árvore que liberam um efeito com duração e recarga, usado com L3
        // ou R3 na luta (o jogo não usa esses botões). duracao 0 = na hora.
        struct Habilidade { const char *nome; int duracao, recarga; }; // segundos
        constexpr Habilidade kHabilidades[] = {
            {"Frenesi de Sangue", 8, 40}, {"Lâmina Faminta", 10, 45}, {"Pele de Ferro", 6, 45}, {"Segundo Fôlego", 0, 60},
            {"Meditação", 8, 50}, {"Exibir-se", 15, 60}, {"Fúria Desperta", 8, 45}, {"Grito de Guerra", 10, 60},
        };
        constexpr int kHabCount = static_cast<int>(std::size(kHabilidades));
        enum { HabFrenesi, HabLamina, HabPeleFerro, HabFolego, HabMeditacao, HabExibir, HabFuria, HabGrito };
        std::atomic<uint32_t> g_vsync{0}; // contador de vsync do jogo (0x67B79C), copiado a cada quadro: duração das habilidades

        // Um perfil por jogador: no co-op cada um tem XP, nível e árvore próprios. POD: vai inteiro no save state.
        constexpr int kMaxNos = 1024;
        struct Player
        {
            int64_t xpGained = 0;
            uint8_t nos[kMaxNos / 8] = {}; // nós pegos da árvore, um bit por nó na ordem do arquivo (a entrada é de graça)
            double xpCarry = 0.0, regenCarry = 0.0;
            int shownLevel = 1, levelUps = 0;
            int64_t lastXp = -1; // saldo de XP do jogo visto no último quadro (-1: ainda não visto)
            int refazer = 1; // refazer a árvore inteira: 1 por save e mais 1 ao abrir a sala final (usuário, 11/12)
            bool refazerFinal = false; // o refazer da sala final já foi dado
            uint32_t chefes = 0; // chefes da história derrotados, um bit cada (+1 ponto cada)
            bool aviso = false; // os pontos voltaram livres (save antigo com atributos, ou nós soltos)
            uint32_t ultimoGolpe = 0; // vsync (0x67B79C) do último golpe recebido: Pele Fechada, Adrenalina
            bool imortalUsado = false; // a chave Imortal já salvou nesta sala
            uint32_t ultimoAcerto = 0; // vsync do último acerto dado
            int combo = 0;             // acertos seguidos (zera ao apanhar ou 2 s sem acertar): Fúria Sem Fim, dano de combo
            int8_t atalho[2] = {-1, -1}; // habilidade no L3 e no R3 (índice em kHabilidades), -1 nenhuma
            int8_t pedido = -1;          // habilidade pedida pelo botão, aplicada no quadro seguinte (hookFrame)
            uint32_t ativaAte[kHabCount] = {}, recargaAte[kHabCount] = {}; // vsync em que acaba o efeito e a recarga
            uint32_t ativacoes = 0;      // conta os usos (a janela mostra o nome quando muda)
            int8_t ultimaAtiva = -1;
        };
        struct State
        {
            bool active = false, armed = false, coop = false;
            Player players[2];
            double healCarry = 0.0;
            int regiao[2] = {-1, -1}; // região da árvore de cada jogador (pelo lutador)
            double extraInimigo[2] = {0.0, 0.0}; // % a mais nos inimigos pelo avanço de cada jogador (atualizado a cada quadro)
        };
        std::mutex g_mutex;
        State g_state;
        std::atomic<bool> g_inStory{false}; // a janela mostra o RPG só numa partida de história ou co-op
        int g_fighter[2] = {-1, -1}; // escolhido na tela de dificuldade (fica para o próximo jogo novo)
        // Lutador novo de cada jogador na partida (92 em diante, mods/lutadores; -1 = um do jogo). O save do jogo só guarda a
        // vaga (0 no Kleber, o número do Liu Kang); este número vai num arquivo ao lado do perfil do slot
        // (lutadores_mc<n>_slot<k>.ini) e, ao carregar o save, volta na próxima sala montada (g_logicoPendente).
        int g_logico[2] = {-1, -1};
        bool g_logicoPendente = false;
        std::atomic<bool> g_golpePedido[2] = {}; // L3 (ou o atalho do golpe) apertado: o hookFrame põe o golpe do lutador na fila
        // Sublista do golpe de doador posto na fila no lugar do comum (L2 + botão): o casador, que recebe 0, volta a lista ativa de antes;
        // o hookFrame seguinte põe esta. É nela que fica a continuação do golpe (o pisão do R1 + bola do Kintaro, 0x7C7, nó sem botão).
        uint32_t g_sublistaPendente[2] = {};
        bool temGolpe(int j) // o lutador novo do jogador j tem golpe no L3 (golpe_l3 no registro)
        {
            const mksm_mods::Lutador *l = j >= 0 && j < 2 && g_logico[j] >= 0 ? mksm_mods::lutador(g_logico[j]) : nullptr;
            return l && !l->golpeL3.empty();
        }
        // Doadores dos golpes do lutador novo do jogador j (L3 e L2 + botão; cada botão pode ter o seu), sem repetir; devolve quantos.
        // O Kung Lao (1) vem da partida (jogador 2 escondido no single) ou da reserva (jogador 3); os outros, da vaga de doador
        // escondido, que é uma só por sala (hookLoadChar).
        int doadoresGolpes(int j, int out[4])
        {
            const mksm_mods::Lutador *l = j >= 0 && j < 2 && g_logico[j] >= 0 ? mksm_mods::lutador(g_logico[j]) : nullptr;
            int n = 0;
            if (l)
                for (const std::string *g : {&l->golpeL3, &l->golpeL2[0], &l->golpeL2[1], &l->golpeL2[2]})
                    if (!g->empty())
                        if (const int d = std::atoi(g->c_str()); std::find(out, out + n, d) == out + n)
                            out[n++] = d;
            return n;
        }
        // Nome do lutador novo no HUD (texto 0x67C + vaga): vale só durante a partida da história/co-op (setInStory); fora
        // dela (menu, Versus, seleção) volta o do jogo, senão o Liu Kang ficava com o nome do Kleber depois de jogar com ele.
        int g_nomeVaga[2] = {-1, -1};
        std::string g_nomeTexto[2];
        bool g_nomeAplicado = false;
        void aplicaNomes(bool ligar)
        {
            for (int j = 0; j < 2; ++j)
                if (g_nomeVaga[j] >= 0)
                    mksm_idioma::sobrepoe(0x67Cu + static_cast<uint32_t>(g_nomeVaga[j]), ligar ? g_nomeTexto[j].c_str() : nullptr);
            g_nomeAplicado = ligar;
        }
        bool g_fighterPending = false; // jogo novo começou: gravar na primeira sala montada

        int levelLocked(const Player &p) { return levelFor(cfg(), p.xpGained); }
        Player *playerLocked(int i) { return i >= 0 && i < 2 ? &g_state.players[i] : nullptr; }

        // Efeitos das habilidades em andamento (somam como os nós).
        void aplicaHabilidades(Efeitos &e, const Player &p)
        {
            const uint32_t agora = g_vsync.load(std::memory_order_relaxed);
            const auto ativa = [&](int h) { return p.ativaAte[h] > agora; };
            if (ativa(HabFrenesi)) e.v[EfDano] += 0.25, e.v[EfRoubo] += 0.10;
            if (ativa(HabLamina)) e.v[EfGolpeFinal] += 1.0, e.v[EfSede] += 0.05;
            if (ativa(HabPeleFerro)) e.v[EfRecebidoMais] *= 0.3;
            if (ativa(HabMeditacao)) e.v[EfRegen] += 0.03;
            if (ativa(HabExibir)) e.v[EfXpMais] *= 2.0;
            if (ativa(HabFuria)) e.v[EfDanoMais] *= 1.5;
            if (ativa(HabGrito)) e.v[EfDano] += 0.25, e.v[EfRecebidoMais] *= 0.8;
        }

#include "mksm_arvore.inc"

        // Nó de habilidade recém-pego: ela vai para o primeiro botão livre (a aba RPG troca depois).
        // golpe: o lutador tem golpe no L3 (o L3 vazio é o golpe, useAbility), então a nova vai para o R3.
        void atalhoNovo(Player &p, int node, bool golpe = false)
        {
            const int h = arvore().nos[node].ativa;
            if (h >= 0 && p.atalho[0] != h && p.atalho[1] != h)
                for (int8_t &s : p.atalho)
                    if (s == -1 && !(golpe && &s == &p.atalho[0]))
                    {
                        s = static_cast<int8_t>(h);
                        break;
                    }
        }

        // Chefes da história (blocos do inimigo): derrotar cada um dá +1 ponto da árvore, uma vez por save (bit em Player::chefes).
        // Goro e Kintaro têm duas versões; as versões "Boss" do Versus são as lutas da história.
        constexpr int kChefes[] = {47, 57, 81, 58, 64, 56, 52, 59, 65, 69, 71, 62, 66, 67, 68, 54, 55, 30};
        int chefeBit(int bloco)
        {
            for (int k = 0; k < static_cast<int>(std::size(kChefes)); ++k)
                if (kChefes[k] == bloco)
                    return k;
            return -1;
        }
        constexpr uint32_t kSalaFinal = 0x49; // MODDING.md: tabela {nome, sala} em 0x4B0DD0, "Final"

        // Pontos: 1 por nível, 1 por chefe derrotado e, com o Sábio, mais 1 a cada 10 níveis.
        int pontosTotais(const Config &c, const Player &p)
        {
            const int lv = levelFor(c, p.xpGained);
            int t = (lv - 1) * c.pointsPerLevel + std::popcount(p.chefes) * c.pontosPorChefe;
            if (efeitosDe(c, p).v[EfSabio] > 0)
                t += lv / 10;
            return t;
        }
        int freeLocked(const Player &p) { return pontosTotais(cfg(), p) - gastos(p); }
        // % a mais no dano e na vida dos inimigos pelo avanço do jogador: chefes derrotados e moedas.
        double extraInimigo(const Config &c, const Player &p, uint32_t moedas)
        {
            const double pct = std::max(0, std::popcount(p.chefes) - c.enemyFromBoss) * c.enemyPerBoss + std::popcount(moedas) * c.enemyPerCoin;
            return std::min(pct, c.enemyExtraMax);
        }

        std::filesystem::path cardFile(int port, int slot)
        {
            std::filesystem::path dir = ".";
            if (const char *ini = std::getenv("MKSM_INI"); ini && *ini)
                dir = std::filesystem::path(ini).parent_path();
            return dir / ("rpg_mc" + std::to_string(port) + "_slot" + std::to_string(slot + 1) + ".ini");
        }

        std::filesystem::path lutadoresFile(int port, int slot)
        {
            return cardFile(port, slot).parent_path() / ("lutadores_mc" + std::to_string(port) + "_slot" + std::to_string(slot + 1) + ".ini");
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
        const char *kAtributosAntigos[] = {"FORCA", "DEFESA", "VIDA", "ROUBO", "REGENERACAO", "SABEDORIA"}; // antes da árvore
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
                    Player &p = s.players[j];
                    const std::string suf = kSuffix[j];
                    if (key == "XP_GANHO" + suf)
                        p.xpGained = std::clamp<long long>(value, 0, 1000000000000LL);
                    else if (key == "ARVORE" + suf) // ids separados por vírgula; id que não existe mais é ignorado
                    {
                        std::istringstream ids(line.substr(eq + 1));
                        const Arvore &a = arvore();
                        for (std::string id; std::getline(ids, id, ',');)
                            for (size_t n = 0; n < a.nos.size(); ++n)
                                if (a.nos[n].id == id && a.nos[n].tipo != NoEntrada)
                                    marca(p, static_cast<int>(n), true);
                    }
                    else if (key == "REFAZER" + suf)
                        p.refazer = static_cast<int>(std::clamp<long long>(value, 0, 9));
                    else if (key == "REFAZER_FINAL" + suf)
                        p.refazerFinal = value != 0;
                    else if (key == "CHEFES" + suf)
                        p.chefes = static_cast<uint32_t>(value);
                    else if (key == "ATALHOS" + suf) // habilidade no L3 e no R3 (-1 nenhuma); conferidas no quadro seguinte
                    {
                        const int l3 = std::atoi(line.c_str() + eq + 1);
                        const size_t comma = line.find(',', eq);
                        const int r3 = comma == std::string::npos ? -1 : std::atoi(line.c_str() + comma + 1);
                        p.atalho[0] = static_cast<int8_t>((l3 >= 0 && l3 < kHabCount) || l3 == kAbilityMove ? l3 : -1);
                        p.atalho[1] = static_cast<int8_t>(r3 >= 0 && r3 < kHabCount ? r3 : -1); // o golpe só no L3 (o R3 é a câmera)
                    }
                    else
                        for (const char *k : kAtributosAntigos)
                            if (key == k + suf && value > 0)
                                p.aviso = true; // save de antes da árvore: os pontos voltam livres
                }
            }
            for (Player &p : s.players)
            {
                if (gastos(p) > pontosTotais(c, p)) // mais nós que pontos (arquivo editado): tudo volta
                    std::fill(std::begin(p.nos), std::end(p.nos), uint8_t(0)), p.aviso = true;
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
                out << "ARVORE" << kSuffix[j] << '=';
                const Arvore &a = arvore();
                for (size_t n = 0, k = 0; n < a.nos.size(); ++n)
                    if (pego(p, static_cast<int>(n)))
                        out << (k++ ? "," : "") << a.nos[n].id;
                out << '\n' << "REFAZER" << kSuffix[j] << '=' << p.refazer << '\n' << "REFAZER_FINAL" << kSuffix[j] << '=' << p.refazerFinal << '\n';
                out << "CHEFES" << kSuffix[j] << '=' << p.chefes << '\n';
                out << "ATALHOS" << kSuffix[j] << '=' << int(p.atalho[0]) << ',' << int(p.atalho[1]) << '\n';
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
            if (b.f8 == 0x10000u && s[0] == 'R' && s[1] == '2') // R1R2: o especial de R1 + R2 (nó com R1 no +0x08 e o R2 no +0x14)
                b.bt = 0x2u, ++s;
            return b.bt && s[1] == '\0';
        }
        constexpr const char *kBotoes[9] = {"Q", "T", "O", "R1Q", "R1T", "R1O", "R2Q", "R2T", "R2O"};
        // Trocas de fábrica, valem sem a chave no mksm.ini: nos 11 sem golpes (que usam os do Kung Lao; a Shiva tem os dela, golpesShiva), R1 + bola é a bola de fogo do
        // Liu Kang (golpe à distância) no lugar do giro do Kung Lao, que fica ruim em alguns corpos (pedido do usuário, 03/12; antes,
        // 02/12, a Sonya tinha golpes do Jax, mas golpe de inimigo emprestado de quem foi carregado escondido não acerta: o do Versus
        // acerta. PLANO_AJUSTES.md A4 e A5). R1 + quadrado e R1 + triângulo ficam os do Kung Lao.
        struct TrocaPadrao { int32_t recebe; const char *botao, *valor; };
        constexpr TrocaPadrao kTrocasPadrao[] = {{53, "R1O", "0_R1Q"}, {70, "R1O", "0_R1Q"}, {72, "R1O", "0_R1Q"}, {73, "R1O", "0_R1Q"},
                                                 {75, "R1O", "0_R1Q"}, {63, "R1O", "0_R1Q"}, {85, "R1O", "0_R1Q"}, {76, "R1O", "0_R1Q"},
                                                 {77, "R1O", "0_R1Q"}, {5, "R1O", "0_R1Q"},  {6, "R1O", "0_R1Q"}};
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
                const bool doSave = !(g_fighterPending || testEveryRoom) && g_logicoPendente; // save com lutador novo carregado
                if (g_fighterPending || testEveryRoom || doSave)
                    if (const uint32_t save = saveBlock(rdram))
                    {
                        // lutador novo (92 em diante, mods/lutadores): o jogo recebe a vaga física, com o modelo e as
                        // texturas dele no índice do WAD (PLANO_LUTADORES_NOVOS.md L2)
                        int escolhidos[2] = {g_fighter[0], g_fighter[1]};
                        if (doSave)
                            escolhidos[0] = g_logico[0], escolhidos[1] = g_logico[1];
                        // fora do Ko-op, a escolha do jogador 2 no painel não vale: ela trocava o nome da vaga do jogador 1
                        // (o Liu Kang aparecia como "LAGANDO" com o controle do usuário lido como jogador 2, 15/12)
                        if (rd32(rdram, save + 0x88u) != 1u)
                            escolhidos[1] = -1;
                        int vagas[2] = {escolhidos[0], escolhidos[1]};
                        mksm_mods::aplica(rdram, escolhidos, vagas);
                        for (int j = 0; j < 2; ++j)
                            g_logico[j] = mksm_mods::lutador(escolhidos[j]) ? escolhidos[j] : -1;
                        g_logicoPendente = false;
                        // nome no HUD: texto 0x67C + número; o da vaga emprestada vira o do lutador novo (só na partida)
                        aplicaNomes(false);
                        // o outro jogador: o escolhido no painel ou, sem escolha, o da seleção do jogo (no save, antes de gravarmos);
                        // se ele é o lutador do jogo da mesma vaga (Liu Kang com o Kleber), o nome fica o do jogo nos dois
                        const bool coop = rd32(rdram, save + 0x88u) == 1u;
                        int real[2];
                        for (int j = 0; j < 2; ++j)
                            real[j] = vagas[j] >= 0 ? vagas[j] : (coop || j == 0) ? static_cast<int>(rd32(rdram, save + (j ? 0xD0u : 0xCCu))) : -1;
                        for (int j = 0; j < 2; ++j)
                        {
                            g_nomeVaga[j] = -1;
                            const bool doJogoNaMesmaVaga = (j == 0 || coop) && real[1 - j] == vagas[j] && !mksm_mods::lutador(escolhidos[1 - j]);
                            if (const mksm_mods::Lutador *l = mksm_mods::lutador(escolhidos[j]); l && vagas[j] >= 0 && !doJogoNaMesmaVaga)
                                g_nomeVaga[j] = vagas[j], g_nomeTexto[j] = l->nome;
                        }
                        aplicaNomes(true);
                        for (int j = 0; j < 2; ++j)
                            if (vagas[j] >= 0)
                                wr32(rdram, save + (j ? 0xD0u : 0xCCu), static_cast<uint32_t>(vagas[j]));
                        g_fighterPending = false;
                    }
            }
            {
                std::lock_guard<std::mutex> lock(g_mutex);
                for (Player &p : g_state.players)
                    p.imortalUsado = false; // a chave Imortal volta a cada sala
            }
            g_origRoom(rdram, ctx, runtime);
        }

#include "mksm_estatuas.inc" // estátuas da Warrior Shrine (hookMsg, estatuaQuadro, preparaChefes...)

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
        // Inimigo (objeto de luta 0x5E3780 + k×0x33C0, k ≥ 3) dono de uma estrutura de vida (obj+0x210); 0 se não achar.
        uint32_t inimigoDaVida(const uint8_t *rdram, uint32_t vida)
        {
            for (uint32_t k = 3; k < 16; ++k)
                if (const uint32_t o = 0x5E3780u + k * 0x33C0u; vida && rd32(rdram, o + 0x210u) == vida)
                    return o;
            return 0;
        }
        int blocoDe(const uint8_t *rdram, uint32_t o) { return o ? static_cast<int16_t>(rd32(rdram, o + 0x1E0Cu) >> 16) : -1; }
        bool demonio(int b) { for (int d : {15, 33, 36, 37, 14, 28, 10, 11, 12, 13}) if (d == b) return true; return false; } // Onis, Tarkatas, demônios
        // A animação está num nó com R1 (botão 0x8 ou condição 0x10000) da lista em pé do lutador: é um especial.
        bool animEspecial(const uint8_t *rdram, int bloco, uint32_t anim)
        {
            if (bloco < 0 || bloco >= 256)
                return false;
            uint32_t stack[16], sp = 0, visits = 0;
            stack[sp++] = rd32(rdram, 0x5CCF88u + static_cast<uint32_t>(bloco) * 0x6Cu);
            while (sp && visits < 2000)
                for (uint32_t n = stack[--sp]; n && n < PS2_RAM_SIZE && visits < 2000; n = rd32(rdram, n + 0x24u), ++visits)
                {
                    if ((rd32(rdram, n) & 0xFFFFu) == anim && ((rd32(rdram, n + 0x14u) & 0x8u) || (rd32(rdram, n + 0x8u) & 0x10000u)))
                        return true;
                    if (const uint32_t sub = rd32(rdram, n + 0x20u); sub && sp < 16)
                        stack[sp++] = sub;
                }
            return false;
        }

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
                        const double scale = xpMult(efeitosDe(cfg(), p));
                        const int64_t lost = std::llround(static_cast<double>(before - now) * scale);
                        p.xpGained = std::max(levelStartXp(cfg(), levelLocked(p)), p.xpGained - lost);
                        p.xpCarry = 0.0;
                    }
                    continue;
                }
                const double gain = (now - before) * xpMult(efeitosDe(cfg(), p)) + p.xpCarry;
                const int64_t whole = static_cast<int64_t>(gain);
                p.xpCarry = gain - whole;
                p.xpGained += whole;
                const int level = levelLocked(p);
                if (level > p.shownLevel)
                    p.levelUps += level - p.shownLevel, p.shownLevel = level;
            }
        }

        // Barra de vida do HUD (func_183978): o rastro amarelo (float em 0x4BBB5C) só desce depois de 60 quadros seguidos com a
        // vida igual à do quadro anterior (float em 0x4C0F30; no Ko-op, a soma dos dois jogadores). Cura por fora do jogo
        // (regeneração, roubo de vida) mudava a vida e zerava essa contagem: o rastro ficava preso e, golpe após golpe, cobria
        // toda a vida que falta (PLANO_ARVORE.md T0). Somar a cura também à vida do quadro anterior esconde a cura do contador.
        void hudHealed(uint8_t *rdram, int32_t delta)
        {
            if (delta <= 0)
                return;
            uint32_t u = rd32(rdram, 0x4C0F30u);
            float prev;
            std::memcpy(&prev, &u, 4);
            prev += static_cast<float>(delta);
            std::memcpy(&u, &prev, 4);
            wr32(rdram, 0x4C0F30u, u);
        }

        // Dano: Defesa e Desafio no que cada jogador recebe; Força, Desafio e Roubo de vida no que causam.
        // Chamada por func_1CBF48 (o golpe: dano base menos a armadura da vítima, vezes a força do atacante) com
        // o objeto do atacante em a2: no co-op, a Força e o Roubo de vida são de quem bateu.
        void hookDamage(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            const uint32_t target = getRegU32(ctx, 4), attacker = getRegU32(ctx, 6);
            const int32_t damage = static_cast<int32_t>(getRegU32(ctx, 5));
            int32_t heal = 0, healPartner = 0;
            uint32_t healed = 0, partner = 0;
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
                    const int32_t targetHp = static_cast<int32_t>(rd32(rdram, target + 0x398u));
                    if (target == objs[0] || (target == objs[1] && objs[1]))
                    {
                        Player &p = g_state.players[target == objs[0] ? 0 : 1];
                        const Efeitos e = efeitosDe(c, p);
                        scaled = takenDamage(c, damage, e, levelLocked(p), g_state.extraInimigo[target == objs[0] ? 0 : 1]);
                        if (e.v[EfMuralha] > 0 && chefeBit(blocoDe(rdram, inimigoDaVida(rdram, attacker))) >= 0) // Muralha: chefes batem menos
                            scaled = std::max<int32_t>(1, static_cast<int32_t>(std::lround(scaled * (1.0 - e.v[EfMuralha]))));
                        p.ultimoGolpe = rd32(rdram, 0x67B79Cu), p.combo = 0;
                        if (e.v[EfImortal] > 0 && !p.imortalUsado && targetHp > 1 && scaled >= targetHp) // um golpe por sala não mata
                            scaled = targetHp - 1, p.imortalUsado = true;
                    }
                    else if (attacker != 0 && (attacker == objs[0] || attacker == objs[1]))
                    {
                        const int who = attacker == objs[0] ? 0 : 1;
                        Player &p = g_state.players[who];
                        const Efeitos e = efeitosDe(c, p);
                        const int32_t hp = static_cast<int32_t>(rd32(rdram, objs[who] + 0x398u)), max = static_cast<int32_t>(rd32(rdram, objs[who] + 0x3A0u));
                        const uint32_t agora = rd32(rdram, 0x67B79Cu), eu = 0x5E6B40u + static_cast<uint32_t>(who) * 0x33C0u;
                        if (agora - p.ultimoAcerto > 120u) // 2 s sem acertar: o combo acabou
                            p.combo = 0;
                        ++p.combo, p.ultimoAcerto = agora;
                        const double extra = bonusSituacao(e, hp, max, targetHp, targetMax) *
                            bonusCombate(e, p.combo, p.ultimoGolpe ? agora - p.ultimoGolpe : ~0u, demonio(blocoDe(rdram, inimigoDaVida(rdram, target))),
                                         e.v[EfDanoEspecial] > 0 && animEspecial(rdram, blocoDe(rdram, eu), rd32(rdram, eu + 0x20u)));
                        const bool chefe = chefeBit(blocoDe(rdram, inimigoDaVida(rdram, target))) >= 0;
                        scaled = std::max<int32_t>(1, static_cast<int32_t>(std::lround(dealtDamage(c, damage, e, levelLocked(p), g_state.extraInimigo[who], chefe) * extra)));
                        double h = scaled * rouboFrac(e) + g_state.healCarry;
                        if (e.v[EfSede] > 0 && targetHp > 0 && scaled >= targetHp) // Sede: matar cura
                            h += max * e.v[EfSede];
                        heal = static_cast<int32_t>(h);
                        g_state.healCarry = h - heal;
                        healed = objs[who];
                        if (e.v[EfEloIrmaos] > 0 && g_state.coop && objs[1 - who]) // Elo de Irmãos: metade vai para o parceiro
                            healPartner = heal / 2, heal -= healPartner, partner = objs[1 - who];
                    }
                    else // atacante que não é o objeto de um jogador (projétil, armadilha): Força do jogador 1, média no co-op
                    {
                        const Player &p1 = g_state.players[0], &p2 = g_state.players[1];
                        const bool two = g_state.coop && objs[1];
                        Efeitos e = efeitosDe(c, p1);
                        if (two) // a média do dano dos dois
                        {
                            const Efeitos e2 = efeitosDe(c, p2);
                            e.v[EfDano] = (e.v[EfDano] + e2.v[EfDano]) / 2.0, e.v[EfDanoMais] = (e.v[EfDanoMais] + e2.v[EfDanoMais]) / 2.0;
                        }
                        const int level = two ? (levelLocked(p1) + levelLocked(p2) + 1) / 2 : levelLocked(p1);
                        const bool chefe = chefeBit(blocoDe(rdram, inimigoDaVida(rdram, target))) >= 0;
                        scaled = std::max<int32_t>(1, static_cast<int32_t>(std::lround(dealtDamage(c, damage, e, level, g_state.extraInimigo[0], chefe) *
                                                                                        bonusSituacao(efeitosDe(c, p1), 0, 0, targetHp, targetMax))));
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
                // Carniceiro: a fatality (golpe que tira a vida inteira) cura 30% da vida de quem a fez.
                if (g_state.active && story && damage > 0 && targetMax > 0 && damage >= targetMax && attacker &&
                    (attacker == objs[0] || (objs[1] && attacker == objs[1])))
                    if (const int who = attacker == objs[0] ? 0 : 1; efeitosDe(cfg(), g_state.players[who]).v[EfCarniceiro] > 0)
                        heal += static_cast<int32_t>(rd32(rdram, objs[who] + 0x3A0u)) * 3 / 10, healed = objs[who];
                // Chefe derrotado (o golpe zera a vida de um inimigo da lista): +1 ponto para cada jogador, uma vez por chefe.
                if (g_state.active && story && damage > 0 && target != objs[0] && target != objs[1])
                    if (const int32_t hp = static_cast<int32_t>(rd32(rdram, target + 0x398u)); hp > 0 && scaled >= hp)
                        if (const int bit = chefeBit(blocoDe(rdram, inimigoDaVida(rdram, target))); bit >= 0)
                            for (Player &p : g_state.players)
                                p.chefes |= 1u << bit;
                // O Shokan (31, inimigo da estátua do Goro) bate sempre 2× no jogador, com ou sem RPG (pedido do usuário, 06/12):
                // a luta fica mais difícil. O atacante é a estrutura de vida (obj+0x210) do objeto.
                if (normalHit && attacker && (target == objs[0] || (objs[1] && target == objs[1])))
                    for (uint32_t k = 3; k < 16; ++k)
                        if (const uint32_t o = 0x5E3780u + k * 0x33C0u; rd32(rdram, o + 0x210u) == attacker)
                        {
                            if (static_cast<int16_t>(rd32(rdram, o + 0x1E0Cu) >> 16) == 31)
                                scaled *= 2;
                            break;
                        }
                if (scaled != damage)
                    SET_GPR_S32(ctx, 5, scaled);
            }

            g_origDamage(rdram, ctx, runtime);
            for (const auto [obj, amount] : {std::pair{healed, heal}, std::pair{partner, healPartner}})
                if (amount > 0 && obj)
                {
                    const int32_t hp = static_cast<int32_t>(rd32(rdram, obj + 0x398u)), max = static_cast<int32_t>(rd32(rdram, obj + 0x3A0u));
                    if (hp > 0 && hp < max)
                    {
                        const int32_t now = std::min(max, hp + amount);
                        wr32(rdram, obj + 0x398u, static_cast<uint32_t>(now));
                        hudHealed(rdram, now - hp);
                    }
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
        // Força do arremesso do item (10/12): a cabeça voando é o ponto 17 da lista de pontos de golpe do objeto
        // (0x624290 + (obj+0x68 - 1)*0x420, 0x10 bytes por ponto), movido pela própria animação de jogar (0x96, a mesma
        // para todos). No esqueleto dos monges esse ponto anda em linha reta até o inimigo; no dos outros ele fica preso a
        // um osso que gira e faz um laço, e não acerta ninguém. Para quem é de fora do Versus, reescreve o ponto com o voo
        // medido no Liu Kang: distância a partir da soltura (quadro 12) e altura sobre o chão, quadro a quadro, para a frente
        // do jogador (que faceNearestEnemy já virou para o inimigo).
        constexpr int kThrowFrom = 12, kThrowTo = 57;
        constexpr int16_t kThrowDist[kThrowTo - kThrowFrom + 1] = {
            0, 68, 174, 580, 951, 1136, 1338, 1555, 1782, 2018, 2258, 2499, 2737, 2969, 3193, 3404, 3601, 3795, 3987, 4174, 4355, 4527, 4690,
            4841, 4978, 5101, 5207, 5255, 5343, 5440, 5542, 5647, 5751, 5851, 5950, 6052, 6151, 6242, 6322, 6395, 6461, 6520, 6575, 6627, 6687, 6739};
        constexpr int16_t kThrowHeight[kThrowTo - kThrowFrom + 1] = {
            -725, -777, -833, -865, -721, -683, -671, -667, -666, -667, -669, -673, -682, -681, -683, -673, -659, -630, -584, -527, -461, -391,
            -321, -253, -192, -142, -106, -93, -90, -106, -133, -163, -186, -193, -179, -147, -110, -76, -57, -55, -66, -82, -96, -102, -98, -88};
        struct ThrowState { uint32_t anim = 0; int frame = 0; float sx = 0, sz = 0, th = 0; } g_throw[2];
        void throwStep(uint8_t *rdram, int k)
        {
            const uint32_t o = 0x5E6B40u + k * 0x33C0u;
            ThrowState &t = g_throw[k];
            const uint32_t an = rd32(rdram, o + 0x20u);
            if (an != t.anim) { t.anim = an; t.frame = 0; }
            else ++t.frame;
            if (an != 0x96u || !rd32(rdram, 0x6826A8u + k * 4u) || !foraVersus(static_cast<int16_t>(rd32(rdram, o + 0x1E0Cu) >> 16)))
                return;
            const uint32_t idx = rd32(rdram, o + 0x68u) - 1u;
            if (idx > 1u) return;
            const uint32_t pt = 0x624290u + idx * 0x420u + 17u * 0x10u;
            if (t.frame == kThrowFrom)
            {
                t.sx = rdf(rdram, pt); t.sz = rdf(rdram, pt + 8u);
                t.th = rdf(rdram, o + 0x94u) * 6.2831853f / 4096.0f;
            }
            if (t.frame < kThrowFrom || t.frame > kThrowTo) return;
            const float d = kThrowDist[t.frame - kThrowFrom];
            wrf(rdram, pt, t.sx - std::sin(t.th) * d);
            wrf(rdram, pt + 4u, rdf(rdram, o + 0x84u) + kThrowHeight[t.frame - kThrowFrom]);
            wrf(rdram, pt + 8u, t.sz - std::cos(t.th) * d);
        }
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
                // L2 + quadrado, triângulo ou bola do lutador novo (golpe_l2q/t/o, pedido do usuário, 16/12): o jogo só tem L2 + X
                // (esquiva) e, com o L2 segurado, o botão casa o golpe comum; vai para a fila o nó do doador no lugar dele.
                if (const mksm_mods::Lutador *l = (held & 0x1u) && g_logico[own] >= 0 ? mksm_mods::lutador(g_logico[own]) : nullptr)
                {
                    const uint32_t face = bt & 0xFFFFu;
                    const int i = face == 0x80u ? 0 : face == 0x10u ? 1 : face == 0x20u ? 2 : -1;
                    const std::string *g = i >= 0 && !l->golpeL2[i].empty() ? &l->golpeL2[i] : nullptr;
                    Botao b{};
                    if (g && g->find('_') != std::string::npos &&
                        lerBotao(g->c_str() + g->find('_') + 1, b))
                        if (const uint32_t dn = donorNode(rdram, donorList(rdram, std::atoi(g->c_str())), b); dn && dn != node)
                        {
                            ctx->r[5] = _mm_set_epi64x(0, dn);
                            g_origMatch(rdram, ctx, runtime);
                            if (getRegU32(ctx, 2) == 1u)
                                g_sublistaPendente[own] = rd32(rdram, dn + 0x20u);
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
        // lutadores novos (92+) nos jogadores 1 e 2: área própria de 4 MB cada em 0x2800000 (a do Kung Lao reserva encolheu a 8 MB)
        constexpr uint32_t kAreaNovo = 0x2800000u, kTamAreaNovo = 0x400000u, kTamAreaJogador = 0x2A3C00u; // área de jogador do jogo: 2,64 MB
        PS2Runtime::RecompiledFunction g_origLoadChar, g_origRequest, g_origRegAnims;
        // Carrega `fighter` como o jogador escondido `player` (func_1CE6E8 com os argumentos da carga do jogador 2) na área `area`,
        // criada em [base, base + size) dos 32 MB extras (cópia da área do jogador 2 desta carga com outro lugar). Falso se a área não estiver livre.
        bool loadHidden(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime, const R5900Context &args, uint32_t player, int32_t fighter,
                        uint32_t area, uint32_t base, uint32_t size)
        {
            // modelo: a área do jogador desta carga (t1 da carga do jogador 2; a 0x21 fixa era outra coisa depois do vídeo de abertura)
            const uint32_t e = 0x64E998u + area * 0x68u, model = 0x64E998u + (getRegU32(&args, 9) & 0x7Fu) * 0x68u, e0 = rd32(rdram, e);
            if (e0 != 0u && e0 != 0xFFFFFFFFu && e0 != base)
                return false; // a área não está livre: não arrisca (0xFFFFFFFF = "UNDEFINED MEMORY BLOCK", livre)
            std::memcpy(rdram + e, rdram + model, 0x68u);
            wr32(rdram, e + 0x0u, base); wr32(rdram, e + 0x4u, size);
            wr32(rdram, e + 0x8u, base); wr32(rdram, e + 0xCu, base + size); wr32(rdram, e + 0x44u, size);
            *ctx = args;
            ctx->r[4] = _mm_set_epi64x(0, player); ctx->r[5] = _mm_set_epi64x(0, fighter); ctx->r[9] = _mm_set_epi64x(0, area);
            // O escondido usa o objeto de inimigo do índice (jogador − 1), que tem 0 (Liu Kang) no lutador (+0x1E0E). Funções do jogo
            // que rodam depois da carga, quando o pacote chega, gravam tabelas por lutador na posição lida nesse objeto: a lista de
            // golpes do Kung Lao escondido ia para a vaga do Liu Kang (0x5CCF88, as 27 listas), e o conjunto de animações também. Quem
            // é Liu Kang (o Lagando, na vaga dele) jogava com os golpes do Kung Lao no co-op com alguém de fora do Versus, ou com a
            // guarda do Kintaro de doador, pulando sem parar (16/12). O objeto fica com o lutador escondido; quando um inimigo (ou o
            // Raiden da cena) ocupa o objeto, o jogo grava o dele, e o registro do escondido já aconteceu.
            const uint32_t campo = 0x5E6B40u + (player - 1u) * 0x33C0u + 0x1E0Cu;
            wr32(rdram, campo, (rd32(rdram, campo) & 0xFFFFu) | (static_cast<uint32_t>(fighter) << 16));
            g_origLoadChar(rdram, ctx, runtime);
            return true;
        }
        void hookLoadChar(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            static int32_t loaded[2] = {-1, -1};
            const int32_t player = static_cast<int32_t>(getRegU32(ctx, 4)), fighter = static_cast<int32_t>(getRegU32(ctx, 5));
            const R5900Context args = *ctx;
            // Escondidos (o Kung Lao da reserva e os doadores) usam os argumentos da carga do jogador 2, com a3 = vaga de personagem 2,
            // e a última carga com essa vaga fica com o esqueleto dela. No co-op eles carregam ANTES do jogador 2: carregados depois,
            // o jogador 2 de verdade animava com o esqueleto do Kung Lao (Kintaro em pose de T, Shao Kahn com animações trocadas;
            // humanos disfarçavam). Sozinho, DEPOIS: o jogador 2 é o Kung Lao escondido do jogo, e o doador precisa da vaga (a queda
            // com o pisão do R1 + bola do Kintaro, no L3 do Lagando, só sai com ele nela) (16/12).
            const auto escondidos = [&]()
            {
                for (uint32_t k = 0; k < 3; ++k) // marcado antes da carga: o registro das animações (hookRegAnims) lê
                    setExtraFighter(rdram, k, -1);
                // jogador 3: o Kung Lao, se algum jogador é de fora do Versus ou um lutador novo tem golpe dele (Lagando no L2), e ele não
                // está na partida. Assim ele não ocupa a vaga de doador escondido, que fica para o golpe de outro lutador (o L3).
                bool querKungLao = false;
                for (int q = 0; q < 2; ++q)
                {
                    int ds[4];
                    for (int i = 0, nd = doadoresGolpes(q, ds); i < nd; ++i)
                        querKungLao |= ds[i] == 1;
                }
                if (loaded[0] != 1 && loaded[1] != 1 && (foraVersus(loaded[0]) || foraVersus(loaded[1]) || querKungLao))
                {
                    setExtraFighter(rdram, 0, 1);
                    if (!loadHidden(rdram, ctx, runtime, args, 3u, 1, kReserveArea, 0x2000000u, 0x800000u))
                        setExtraFighter(rdram, 0, -1);
                }
                // jogadores 4 e 5: doadores das trocas (GOLPE_*) dos jogadores de fora do Versus que ainda não estão carregados
                const uint32_t save = saveBlock(rdram);
                const int32_t ativos = save && rd32(rdram, save + 0x88u) == 1u ? 2 : 1;
                for (int32_t q = 0; q < ativos; ++q)
                {
                    Troca tr[13];
                    uint32_t ntr = foraVersus(loaded[q]) ? trocasDe(loaded[q], tr) : 0u;
                    const uint32_t ntrocas = ntr;
                    int ds[4]; // golpes no L3 e no L2 + botão do lutador novo: os doadores deles também
                    for (int i = 0, nd = doadoresGolpes(q, ds); i < nd; ++i)
                        tr[ntr++].doador = ds[i];
                    for (uint32_t t = 0; t < ntr; ++t)
                    {
                        const int32_t d = tr[t].doador;
                        if (d == loaded[0] || d == loaded[1] || d == extraFighter(rdram, 0) || d == extraFighter(rdram, 1) || d == extraFighter(rdram, 2))
                            continue;
                        // Doador de golpe do lutador novo com o Kung Lao já escondido (reserva): o Kintaro de doador junto com ele, no co-op
                        // do Lagando com o Johnny Cage, parava a carga da sala (16/12; a Sonya com o Liu Kang de doador carrega). Fica sem
                        // esse golpe nessa partida. shortcut: achar o que emperra (som da IOP?) liberaria o doador também aqui.
                        if (t >= ntrocas && extraFighter(rdram, 0) >= 0)
                        {
                            std::fprintf(stderr, "[rpg] golpe do lutador novo com o lutador %d ignorado: o Kung Lao já está escondido nesta sala\n", static_cast<int>(d));
                            continue;
                        }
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
                        if (!loadHidden(rdram, ctx, runtime, args, 4u + k, d, kDonorArea + k, 0x3000000u + k * 0x800000u, k ? 0x700000u : 0x800000u)) // 0x3F00000+: textos traduzidos (mksm_idioma.cpp)
                            setExtraFighter(rdram, 1 + k, -1);
                    }
                }
            };
            const uint32_t saveCarga = saveBlock(rdram);
            const bool coopCarga = saveCarga && rd32(rdram, saveCarga + 0x88u) == 1u;
            if (player == 2)
                loaded[1] = fighter;
            if (player == 2 && coopCarga)
            {
                escondidos();
                *ctx = args;
            }
            // lutador novo com arquivos noutra vaga (Kleber: vaga 0, arquivos na 6): só nesta carga a linha da vaga aponta
            // para as entradas com os arquivos dele; o Liu Kang no outro jogador carrega os dele (PLANO_LUTADORES_NOVOS.md L4)
            uint32_t idModelo = 0, idTexturas = 0;
            const int novo = player == 1 || player == 2 ? g_logico[player - 1] : -1;
            if (novo >= 0 && fighter >= 0 && fighter <= 90 && mksm_mods::lutador(novo) && mksm_mods::lutador(novo)->vaga == fighter &&
                mksm_mods::idsDosArquivos(rdram, novo, idModelo, idTexturas))
            {
                // o par normal e os das roupas alternativas (+0x14/+0x18, +0x20/+0x24, +0x28/+0x2C): com o mesmo lutador nos
                // dois jogadores, o jogo dá a roupa alternativa ao 2º (dois Klebers: o 2º carregava a roupa do Liu Kang)
                constexpr uint32_t kPares[4][2] = {{0xCu, 0x10u}, {0x14u, 0x18u}, {0x20u, 0x24u}, {0x28u, 0x2Cu}};
                const uint32_t linha = 0x4D6988u + static_cast<uint32_t>(fighter) * 0x30u;
                uint32_t antes[4][2];
                for (int k = 0; k < 4; ++k)
                {
                    antes[k][0] = rd32(rdram, linha + kPares[k][0]), antes[k][1] = rd32(rdram, linha + kPares[k][1]);
                    if (k == 0 || (antes[k][0] && antes[k][1]))
                        wr32(rdram, linha + kPares[k][0], idModelo), wr32(rdram, linha + kPares[k][1], idTexturas);
                }
                // Área maior nos 32 MB extras: a área do jogador (2,64 MB) guarda modelo, texturas, o que o jogo monta do modelo e
                // o pacote de animações (~1,5 MB). Com o Po sobram ~62 KB; o Lagando passava, o pacote ficava sem lugar (endereço
                // 0), o registro dos nomes lia lixo e estourava a pilha (16/12). 4 MB por jogador. O número da área vem na carga
                // (t1) e muda: 0x21/0x22 no caminho comum, 0x14 para o jogador 1 depois do vídeo de abertura (16/12, noite).
                const uint32_t area = getRegU32(ctx, 9);
                if ((player == 1 || player == 2) && area < 0x80u)
                {
                    const uint32_t e = 0x64E998u + area * 0x68u, base = kAreaNovo + static_cast<uint32_t>(player - 1) * kTamAreaNovo;
                    if (rd32(rdram, e) != base) // ainda na área original, vazia ou não (com L2 na dificuldade, o Liu Kang já estava lá; 16/12)
                    {
                        const uint32_t tam = rd32(rdram, e + 0x4u), b0 = rd32(rdram, e);
                        // só a área de jogador do jogo (2,64 MB) ou a de 4 MB do outro jogador; nunca uma área dividida com outras coisas
                        if (tam == kTamAreaJogador || (tam == kTamAreaNovo && (b0 == kAreaNovo || b0 == kAreaNovo + kTamAreaNovo)))
                        {
                            wr32(rdram, e + 0x0u, base); wr32(rdram, e + 0x4u, kTamAreaNovo);
                            wr32(rdram, e + 0x8u, base); wr32(rdram, e + 0xCu, base + kTamAreaNovo); wr32(rdram, e + 0x44u, kTamAreaNovo);
                        }
                        else
                            std::fprintf(stderr, "[mods] área %X do jogador %d com tamanho %X: o lutador novo fica nela (pode faltar memória)\n",
                                         area, static_cast<int>(player), tam);
                    }
                }
                g_origLoadChar(rdram, ctx, runtime);
                for (int k = 0; k < 4; ++k)
                    wr32(rdram, linha + kPares[k][0], antes[k][0]), wr32(rdram, linha + kPares[k][1], antes[k][1]);
            }
            else
                g_origLoadChar(rdram, ctx, runtime);
            if (player == 1 || player == 2) loaded[player - 1] = fighter;
            if (player == 2 && !coopCarga)
            {
                const R5900Context after = *ctx;
                escondidos();
                *ctx = after;
            }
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

        // Lista de golpes do Start (aba Moves, Start + R1): o arquivo do menu (M&PD, ponteiro em 0x5D2670) tem uma árvore por monge
        // (raízes em arquivo+0x20: Liu Kang, Kung Lao, Sub-Zero, Scorpion); nó: +0x0C filhos, +0x14 lista de filhos, +0x18 texto.
        // Quem não é monge abre a árvore de um monge, com combos, plataforma, habilidades e ataques em dupla que ele não tem.
        // Para eles (pedido do usuário, 09/12): só Basic Moves, os especiais de R1 + quadrado/triângulo/bola que a lista em pé
        // tem de verdade, o R2 (todos têm) e as fatalities de quem as faz. Só reordena os filhos e baixa a contagem; o jogo
        // conta os itens ao entrar no nó (0x5D26A8), então o filtro fica aplicado durante a sala. A árvore de um monge que joga
        // não é tocada (no co-op monge + outro, o outro continua vendo a lista inteira se abrir a árvore desse monge).
        struct MenuNode { uint32_t node = 0, n = 0, kids[12] = {}, fn = 0, fkids[12] = {}; };
        MenuNode g_menuNodes[4]; // raiz de cada uma das 4 árvores
        uint32_t g_menuFile = 0;
        bool menuChildren(const uint8_t *rdram, uint32_t node, uint32_t &n, uint32_t kids[12])
        {
            n = rd32(rdram, node + 0xCu);
            const uint32_t kp = rd32(rdram, node + 0x14u);
            if (n == 0u || n > 12u || kp != node + 0x30u) return false;
            for (uint32_t i = 0; i < n; ++i) kids[i] = rd32(rdram, kp + 4u * i);
            return true;
        }
        // Guarda o original do nó (ou o reconhece) e escreve a versão filtrada; pick(filho) devolve o filho que fica no lugar (ele
        // mesmo, outro nó ou 0 para tirar). Os que saem ficam depois da contagem. restore volta ao original.
        void menuApply(uint8_t *rdram, MenuNode &m, uint32_t node, bool restore, const std::function<uint32_t(uint32_t)> &pick)
        {
            uint32_t n, kids[12];
            if (!menuChildren(rdram, node, n, kids)) return;
            const auto same = [&](uint32_t an, const uint32_t *ak) { return an == n && std::equal(ak, ak + n, kids); };
            if (m.node != node || !(same(m.n, m.kids) || same(m.fn, m.fkids))) // nó novo ou arquivo recarregado
                m.node = node, m.n = n, std::copy(kids, kids + n, m.kids);
            if (!restore) // refaz a partir do original (o filtro muda com o lutador)
            {
                uint32_t fn = 0, f[12];
                for (uint32_t i = 0; i < m.n; ++i)
                    if (const uint32_t k = pick(m.kids[i])) f[fn++] = k;
                uint32_t k = fn;
                for (uint32_t i = 0; i < m.n && k < m.n; ++i)
                    if (std::find(f, f + fn, m.kids[i]) == f + fn) f[k++] = m.kids[i];
                m.fn = fn, std::copy(f, f + m.n, m.fkids);
            }
            const uint32_t wn = restore ? m.n : m.fn, *wk = restore ? m.kids : m.fkids;
            if (wn == 0u || same(wn, wk)) return;
            for (uint32_t i = 0; i < m.n; ++i) wr32(rdram, node + 0x30u + 4u * i, wk[i]);
            wr32(rdram, node + 0xCu, wn);
        }
        // Nós próprios do menu, um bloco de 0x400 por árvore em 0xE8000 (RAM livre, ARQUITETURA.md §1): +0x000 Specials
        // (só os especiais que o lutador tem, cada um uma folha sem os níveis da loja do monge), +0x080 as folhas, +0x200
        // Fatalities do lutador do Versus e +0x280 as folhas dela. O pai de cada um é a raiz da árvore, para o "voltar".
        // Gerentes de golpes finais, um por personagem (multalityLocked, lendKungLaoFinishers)
        constexpr uint32_t kFinisherBase = 0x5BB2B8u, kFinisherStride = 0x610u, kFinishers = 8u;
        constexpr uint32_t kMenuArea = 0xE8000u;
        // Fatalities que ficam à mostra para quem não é monge (as do Versus e as do Kung Lao): func_1A1B48 refaz o +0x2C das
        // folhas pelo item 13 + i da loja do jogador (comprado = aprendida), e as de fora apareciam como "???"
        uint32_t g_fatShow[4] = {};
        uint32_t menuCopy(uint8_t *rdram, uint32_t dst, uint32_t tpl, uint32_t parent, uint32_t txt, uint32_t desc)
        {
            std::memmove(rdram + dst, rdram + (tpl & PS2_RAM_MASK), 0x30);
            wr32(rdram, dst + 0x10u, parent), wr32(rdram, dst + 0x18u, txt), wr32(rdram, dst + 0x1Cu, desc);
            return dst;
        }
        uint32_t menuList(uint8_t *rdram, uint32_t dst, uint32_t tpl, uint32_t parent, const uint32_t *kids, uint32_t n)
        {
            std::memmove(rdram + dst, rdram + (tpl & PS2_RAM_MASK), 0x30);
            wr32(rdram, dst + 0xCu, n), wr32(rdram, dst + 0x10u, parent), wr32(rdram, dst + 0x14u, dst + 0x30u);
            for (uint32_t i = 0; i < n; ++i) wr32(rdram, dst + 0x30u + 4u * i, kids[i]), wr32(rdram, kids[i] + 0x10u, dst);
            return dst;
        }
        void filterMovesMenu(uint8_t *rdram, uint32_t save, bool kungLaoJoga)
        {
            const uint32_t file = rd32(rdram, 0x5D2670u);
            if (!file || (file & 3u) || rd32(rdram, file) != 0x4450264Du || rd32(rdram, file + 0xCu) != 4u) return;
            static const int monkRoot[4] = {0, 1, 88, 82}; // ordem das árvores no arquivo
            // Fatalities dos lutadores do Versus no arquivo de textos: nome em base + i, comando em base + 0x78 + i; só as que têm
            // nome (as outras são "(PH) ...", nunca feitas)
            struct FatVs { int f; uint32_t base, n; };
            static const FatVs fatVs[4] = {{83, 0x462u, 2u}, {84, 0x46Eu, 3u}, {89, 0x486u, 2u}, {90, 0x492u, 3u}};
            bool monkUses[4] = {}, outro = false, fatKL = false;
            const FatVs *vs = nullptr;
            uint32_t especiais = 0; // bits: 1 quadrado, 2 triângulo, 4 bola
            for (int j = 0; j < 2; ++j)
            {
                const int f = fighterId(rdram, save, j);
                if (f < 0) continue;
                const int r = static_cast<int>(std::find(monkRoot, monkRoot + 4, f) - monkRoot);
                if (r < 4) { monkUses[r] = true; continue; }
                outro = true;
                for (const FatVs &v : fatVs)
                    if (v.f == f && !vs) vs = &v;
                // a fatality emprestada é a do Kung Lao; o L1 dos Goros 47 e 57 e do Shao Kahn 64 não chega ao FINISH HIM
                // (PLANO_AJUSTES.md A6)
                fatKL |= foraVersus(f) && !kungLaoJoga && f != 47 && f != 57 && f != 64;
                const int32_t block = static_cast<int16_t>(rd32(rdram, 0x5E6B40u + j * 0x33C0u + 0x1E0Cu) >> 16);
                if (block < 0 || block >= 256) continue;
                for (uint32_t n = rd32(rdram, 0x5CCF88u + static_cast<uint32_t>(block) * 0x6Cu), k = 0; n && k < 400; n = rd32(rdram, n + 0x24u), ++k)
                    if (rd32(rdram, n + 0x8u) & 0x10000u)
                        especiais |= rd32(rdram, n + 0x14u) == 0x80u ? 1u : rd32(rdram, n + 0x14u) == 0x10u ? 2u : rd32(rdram, n + 0x14u) == 0x20u ? 4u : 0u;
            }
            if (file != g_menuFile) g_menuFile = file, std::fill(std::begin(g_menuNodes), std::end(g_menuNodes), MenuNode{});
            const auto childWith = [&](uint32_t node, uint32_t txt) -> uint32_t {
                for (uint32_t c = 0; node && !(node & 3u) && c < rd32(rdram, node + 0xCu) && c < 12u; ++c)
                    if (const uint32_t kid = rd32(rdram, node + 0x30u + 4u * c); kid && !(kid & 3u) && rd32(rdram, kid + 0x18u) == txt) return kid;
                return 0u; };
            const uint32_t klFat = fatKL ? childWith(rd32(rdram, file + 0x24u), 0x190u) : 0u; // Fatalities da árvore do Kung Lao
            std::fill(std::begin(g_fatShow), std::end(g_fatShow), 0u);
            for (uint32_t i = 0; i < 4; ++i)
            {
                const uint32_t root = rd32(rdram, file + 0x20u + 4u * i);
                if (!root || (root & 3u) || root - file > 0x10000u) continue;
                const bool restore = !outro || monkUses[i];
                MenuNode &rm = g_menuNodes[i];
                uint32_t mySpec = 0, myFat = 0;
                if (!restore && rm.node == root) // nós próprios, a partir dos originais desta árvore
                {
                    const uint32_t area = kMenuArea + i * 0x400u;
                    uint32_t spec = 0, fat = 0, plat = 0;
                    for (uint32_t c = 0; c < rm.n; ++c)
                    {
                        const uint32_t t = rd32(rdram, rm.kids[c] + 0x18u);
                        spec = t == 0x1CDu ? rm.kids[c] : spec, fat = t == 0x190u ? rm.kids[c] : fat, plat = t == 0x1CEu ? rm.kids[c] : plat;
                    }
                    const uint32_t leafTpl = plat && rd32(rdram, plat + 0xCu) ? rd32(rdram, plat + 0x30u) : 0u; // folha sem compra (Wall Climb)
                    if (spec && leafTpl)
                    {
                        uint32_t kids[4], n = 0;
                        for (uint32_t c = 0; c < rd32(rdram, spec + 0xCu) && c < 4u; ++c)
                        {
                            const uint32_t sp = rd32(rdram, spec + 0x30u + 4u * c), t = rd32(rdram, sp + 0x18u);
                            if (t == 0x1D5u || (t == 0x1D2u && (especiais & 1u)) || (t == 0x1D3u && (especiais & 2u)) || (t == 0x1D4u && (especiais & 4u)))
                            {
                                kids[n] = menuCopy(rdram, area + 0x80u + n * 0x30u, leafTpl, 0, t, rd32(rdram, sp + 0x1Cu));
                                wr32(rdram, kids[n] + 0x24u, 0xFFFFFFFFu), wr32(rdram, kids[n] + 0x2Cu, 1u); // sem a imagem do monge; à mostra
                                ++n;
                            }
                        }
                        mySpec = menuList(rdram, area, spec, root, kids, n);
                    }
                    if (vs && fat && rd32(rdram, fat + 0xCu))
                    {
                        // depois das próprias, a Multality e a Brutality do Kung Lao que estiverem no gerente de golpes finais do
                        // lutador (lendKungLaoFinishers: +4 = o texto, 0x43B Tornado, 0x43C Hat Control, 0x43D Razor Edge)
                        // Só o que o gerente tem (o Johnny tem o texto da Torso Rip, mas nenhuma entrada dela); sem gerente, os nomes.
                        uint32_t txt[6], nt = 0;
                        bool gerente = false;
                        for (uint32_t g = 0; g < kFinishers && !gerente; ++g)
                        {
                            const uint32_t m = kFinisherBase + g * kFinisherStride;
                            if (rd32(rdram, m) != static_cast<uint32_t>(vs->f)) continue;
                            gerente = true;
                            for (int pass = 0; pass < 2; ++pass) // as próprias primeiro, depois as do Kung Lao
                                for (uint32_t e = 0, ne = std::min(rd32(rdram, m + 0x60Cu), 25u); e < ne && nt < 6u; ++e)
                                {
                                    const uint32_t t = rd32(rdram, m + 0x30u + e * 0x3Cu + 0x4u);
                                    const bool ok = pass == 0 ? t >= vs->base && t < vs->base + vs->n : t >= 0x43Bu && t <= 0x43Du;
                                    if (ok && std::find(txt, txt + nt, t) == txt + nt) txt[nt++] = t;
                                }
                        }
                        for (uint32_t k = 0; !gerente && k < vs->n; ++k) txt[nt++] = vs->base + k;
                        uint32_t kids[6];
                        for (uint32_t k = 0; k < nt; ++k)
                        {
                            kids[k] = menuCopy(rdram, area + 0x280u + k * 0x30u, rd32(rdram, fat + 0x30u), 0, txt[k], txt[k] + 0x78u);
                            wr32(rdram, kids[k] + 0x24u, 0xFFFFFFFFu), wr32(rdram, kids[k] + 0x2Cu, 1u); // sem imagem do monge; à mostra
                            wr32(rdram, kids[k], 0x4D4B0000u + txt[k]); // identificador próprio (com o do modelo, só a 1ª aparecia)
                        }
                        myFat = menuList(rdram, area + 0x200u, fat, root, kids, nt);
                    }
                }
                // Basic Moves, os Specials próprios, Platform e Skill (de todos) e as Fatalities do Versus ou as do Kung Lao
                menuApply(rdram, rm, root, restore, [&](uint32_t kid) -> uint32_t {
                    const uint32_t t = rd32(rdram, kid + 0x18u);
                    return t == 0x192u || t == 0x1CEu || t == 0x1D0u ? kid : t == 0x1CDu ? mySpec : t == 0x190u ? (myFat ? myFat : klFat) : 0u; });
                if (!restore) g_fatShow[i] = myFat ? myFat : klFat;
            }
        }
        PS2Runtime::RecompiledFunction g_origMenuFlags;
        void hookMenuFlags(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            g_origMenuFlags(rdram, ctx, runtime); // g_fatShow é da GameThread, como o hookFrame que o grava: sem trava
            for (const uint32_t fat : g_fatShow)
                for (uint32_t c = 0; fat && !(fat & 3u) && c < rd32(rdram, fat + 0xCu) && c < 16u; ++c)
                    if (const uint32_t leaf = rd32(rdram, fat + 0x30u + 4u * c); leaf && !(leaf & 3u))
                        wr32(rdram, leaf + 0x2Cu, 1u);
        }
        // Golpes da Shiva (23): as animações dela, cortadas, não têm os eventos de golpe que as dos outros lutadores têm (o
        // interpretador func_345B10 roda os comandos de cada quadro; medido em 12/12 no quadrado do Liu Kang, animação 0xDF:
        // no quadro do golpe, 0x6F grava +0x4A no registro da animação (sem ele não há dano), 0x8E/0x92/0x91/0x90/0x82/0x85/
        // 0x94/0x95 definem o golpe por grupo e 0xAB acende os membros 9, 10 e 11 em +0x248; o teste de acerto (func_302220)
        // só olha os membros acesos; dois quadros depois, 0xAC apaga).
        // Sem eles a máscara fica zerada e nada acerta. Aqui os mesmos comandos entram nos quadros certos das animações dela.
        PS2Runtime::RecompiledFunction g_evento = nullptr;
        struct GolpeShiva
        {
            uint32_t anim, ini, fim, membros;
        };
        // Janela do acerto (quadros) e pontos de golpe acesos de cada animação dela (pontos em 0x624290 + (obj+0x68 − 1)×0x420;
        // 1–3 e 4–6 pernas, 9–11 e 12–14 braços). Ficam boas na tela as que mexem o corpo: no teste do usuário (13/12) a bola
        // (0x3BD) e o andar (0x3B5) ficaram bons, e o quadrado 0x3C1, o triângulo 0x3B4 e as paradas 0x3B3 e 0x3BB, que quase
        // não mexem, ficaram ruins. As que mexem: 0x3BD–0x3C0, 0x3C3, 0x3C5–0x3C8 (medido pelos pontos, 12/12).
        constexpr GolpeShiva kGolpesShiva[] = {{0x3BDu, 18u, 34u, 0x7Eu},     {0x3BEu, 10u, 26u, 0x7E7Eu}, {0x3BFu, 10u, 40u, 0x7E7Eu},
                                               {0x3C0u, 6u, 20u, 0x7E7Eu},    {0x3C1u, 3u, 16u, 0x7E00u},  {0x3B4u, 8u, 18u, 0x7E00u},
                                               {0x3C3u, 6u, 40u, 0x7E7Eu},    {0x3C8u, 6u, 70u, 0x7E7Eu}};
        // Animação de cada botão e da parada; o mksm.ini troca sem recompilar (SHIVA_Q, SHIVA_T, SHIVA_O, SHIVA_PARADA, com
        // números da faixa dela, 0x3B3–0x3C8). A que não está na tabela acima acerta nos quadros 4–30 com braços e pernas.
        uint32_t animShiva(const char *chave, uint32_t padrao)
        {
            const char *v = std::getenv(chave);
            const uint32_t a = v ? static_cast<uint32_t>(std::strtoul(v, nullptr, 0)) : 0u;
            return a >= 0x3B3u && a <= 0x3C8u ? a : padrao;
        }
        struct BotaoShiva
        {
            uint32_t botao;
            const char *chave;
            uint32_t padrao;
        };
        constexpr BotaoShiva kBotoesShiva[] = {{0x80u, "SHIVA_Q", 0x3BEu}, {0x10u, "SHIVA_T", 0x3C0u}, {0x20u, "SHIVA_O", 0x3BDu}};
        // Com R1 (pedido do usuário, 13/12: outras animações dela): 0x3BF (pés no alto, longa), 0x3C8 (braço longe no quadro 42),
        // 0x3C3 (pés sobem nos quadros 18–26). 0x3C7 é uma queda e 0x3C6 é a parada.
        constexpr BotaoShiva kBotoesShivaR1[] = {{0x80u, "SHIVA_R1Q", 0x3BFu}, {0x10u, "SHIVA_R1T", 0x3C8u}, {0x20u, "SHIVA_R1O", 0x3C3u}};
        // Nos nós emprestados da Shiva (bloco 23) ficam só quadrado, triângulo e bola, com as animações dela e sem a sublista de
        // combo (os golpes e especiais do Kung Lao não tocam no corpo dela: ela fica de braços abertos), cada um também com R1
        // (kBotoesShivaR1), na frente dos sem R1.
        uint32_t nosShiva(uint8_t *rdram, uint32_t base, uint32_t n, uint32_t next)
        {
            uint8_t nos[3][0x38];
            uint32_t k = 0;
            for (uint32_t i = 0; i < n && k < 3; ++i)
            {
                const uint32_t at = base + i * 0x38u, b = rd32(rdram, at + 0x14u);
                if (rd32(rdram, at + 0x8u) & ~0xF00u)
                    continue;
                for (const auto &g : kBotoesShiva)
                    if (b == g.botao && k < 3)
                    {
                        std::memcpy(nos[k], rdram + at, 0x38);
                        const uint32_t anim = animShiva(g.chave, g.padrao), zero = 0u;
                        std::memcpy(nos[k], &anim, 4), std::memcpy(nos[k] + 0x20, &zero, 4);
                        ++k;
                    }
            }
            for (uint32_t i = 0; i < k; ++i)
            {
                std::memcpy(rdram + base + i * 0x38u, nos[i], 0x38);
                wr32(rdram, base + i * 0x38u + 0x8u, rd32(rdram, base + i * 0x38u + 0x8u) | 0x10000u); // R1
                for (const auto &g : kBotoesShivaR1)
                    if (rd32(rdram, base + i * 0x38u + 0x14u) == g.botao)
                        wr32(rdram, base + i * 0x38u, animShiva(g.chave, g.padrao));
                std::memcpy(rdram + base + (k + i) * 0x38u, nos[i], 0x38);
            }
            for (uint32_t i = 0; i < 2 * k; ++i)
                wr32(rdram, base + i * 0x38u + 0x24u, i + 1 < 2 * k ? base + (i + 1) * 0x38u : next);
            return 2 * k;
        }
        void golpesShiva(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            static uint32_t ultA[3] = {}, ultQ[3] = {}, aceso[3] = {};
            if (!g_evento)
                return;
            for (uint32_t k = 1; k <= 2; ++k)
            {
                const uint32_t o = 0x5E3780u + k * 0x33C0u, anim = rd32(rdram, o + 0x24u), q = rd32(rdram, o + 0x1Cu);
                const bool shiva = (rd32(rdram, o + 0x1E0Cu) >> 16) == 23u;
                // Parada: a espera do jogador vem de 0x4E8388 + jogador×4 (o início da faixa dela, 0x3B3, de pé e reta); a tabela de
                // 0x62EEA8 não muda a espera (medido em 12/12). 0x3C6: laço de 164 quadros, um braço baixo e os pés juntos.
                static const uint32_t parada = animShiva("SHIVA_PARADA", 0x3C6u);
                if (const uint32_t espera = 0x4E8388u + (k - 1u) * 4u, e = rd32(rdram, espera); shiva && e != parada && e >= 0x3B3u && e <= 0x3C8u)
                    wr32(rdram, espera, parada);
                // golpe: a animação de um dos botões, com a janela da tabela (ou 4–30, braços e pernas)
                static GolpeShiva outro[6];
                const GolpeShiva *g = nullptr;
                for (uint32_t i = 0; shiva && !g && i < 6; ++i)
                    if (const BotaoShiva &bs = i < 3 ? kBotoesShiva[i] : kBotoesShivaR1[i - 3]; animShiva(bs.chave, bs.padrao) == anim)
                    {
                        outro[i] = {anim, 4u, 30u, 0x7E7Eu};
                        g = &outro[i];
                        for (const auto &gs : kGolpesShiva)
                            if (gs.anim == anim)
                                g = &gs;
                    }
                const bool mesma = g && ultA[k] == anim && q >= ultQ[k];
                const auto evento = [&](uint32_t op, uint64_t arg) {
                    const R5900Context keep = *ctx;
                    ctx->r[4] = _mm_set_epi64x(0, o), ctx->r[5] = _mm_set_epi64x(0, op), ctx->r[6] = _mm_set_epi64x(0, static_cast<int64_t>(arg));
                    ctx->r[7] = _mm_set_epi64x(0, anim), ctx->r[8] = _mm_set_epi64x(0, q);
                    g_evento(rdram, ctx, runtime);
                    *ctx = keep;
                };
                const auto membros = [&](uint32_t op, uint32_t m) {
                    for (uint32_t b = 0; b < 32; ++b)
                        if (m >> b & 1u)
                            evento(op, b);
                };
                if (aceso[k] && (!g || !mesma || q >= g->fim)) // fim da janela, ou a animação trocou no meio
                    membros(0xACu, aceso[k]), aceso[k] = 0;
                if (g && !aceso[k] && q >= g->ini && q < g->fim && !(mesma && ultQ[k] >= g->ini))
                {
                    // definição do golpe, igual à do quadrado do Liu Kang (grupos 0x0001 e 0x0004; dano 10)
                    static const uint64_t def[][2] = {{0xB3, 5}, {0x72, 7}, {0x72, 0x000200004dbdfe03ull}, {0x72, 7}, {0x72, 0x000100004dbcfe03ull}, {0x6F, 5},
                                                      {0x8E, 0x0000080001000052ull}, {0x8E, 0x0000200001000055ull}, {0x8E, 0x0000400001000054ull}, {0x8E, 0x0000100001000053ull},
                                                      {0x92, 0x0000080001ffffffull}, {0x91, 0x0000080001000032ull}, {0x90, 0x0000080001000190ull}, {0x82, 0x0000080001000001ull},
                                                      {0x8E, 0x0000080004000048ull}, {0x8E, 0x000020000400004bull}, {0x8E, 0x000040000400004aull}, {0x8E, 0x0000100004000049ull},
                                                      {0x85, 0x000008000400000aull}, {0x94, 0x0000080004000032ull}, {0x95, 0x0000080004000001ull}, {0x92, 0x0000080004fffff7ull},
                                                      {0x91, 0x0000080004000032ull}, {0x90, 0x0000080004000190ull}, {0x82, 0x0000080004000001ull},
                                                      {0x57, 1}, {0x12F, 0x12}}; // 0x72, 0x57 e 0x12F: som e efeito do impacto
                    for (const auto &d : def)
                        evento(static_cast<uint32_t>(d[0]), d[1]);
                    membros(0xABu, g->membros), aceso[k] = g->membros;
                }
                ultA[k] = anim, ultQ[k] = q;
            }
        }

        void hookFrame(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            {
                std::lock_guard<std::mutex> lock(g_mutex);
                const uint32_t save = saveBlock(rdram), mode = save ? rd32(rdram, save + 0x88u) : 9u;
                if (save && mode <= 1u)
                    lendKungLaoFinishers(rdram), multalityLocked(rdram);
                // MKSM_DIAG_ANIM=1 (scripts/teste_lutador_novo.sh): a cada 10 quadros, animação (+0x20) e altura (+0x84, negativa para
                // cima) dos dois jogadores. Um lutador que pula sozinho ou toca a animação de outro aparece aqui (ARQUITETURA.md §5).
                if (static const bool diagAnim = std::getenv("MKSM_DIAG_ANIM") != nullptr; diagAnim)
                {
                    static uint32_t n = 0;
                    if ((++n % 10u) == 0u)
                    {
                        float y0, y1;
                        std::memcpy(&y0, rdram + 0x5E6B40u + 0x84u, 4);
                        std::memcpy(&y1, rdram + 0x5E9F00u + 0x84u, 4);
                        std::fprintf(stderr, "[anim] %x %.0f %x %.0f\n", rd32(rdram, 0x5E6B40u + 0x20u), y0, rd32(rdram, 0x5E9F00u + 0x20u), y1);
                    }
                }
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
                if (save && mode <= 1u)
                    filterMovesMenu(rdram, save, kungLaoJoga);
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
                        // a Shiva não: os golpes do Kung Lao não tocam no corpo dela, e os R1 dela (0x3BF, 0x3C3) a tiram do chão
                        if (!objs[j] || !foraVersus(block) || block == 23) continue;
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
                            const uint32_t tot = block == 23 ? nosShiva(rdram, base, nb + nk, next) : nb + nk;
                            wr32(rdram, after + 0x24u, tot ? base : next);
                            feito[j] = tot ? sig : 0u;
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
                g_vsync.store(rd32(rdram, 0x67B79Cu), std::memory_order_relaxed);
                // Golpe no L3 do lutador novo (golpe_l3, pedido do usuário, 16/12): o nó do doador vai para a fila do jogador pela
                // func_16C968 (a mesma que o casador chama quando a combinação bate; ela não olha os botões e não entra se o jogador
                // não pode agir, +0x2769). O doador é carregado escondido na sala (hookLoadChar), como nas trocas GOLPE_*.
                for (int j = 0; j < 2; ++j)
                    if (const uint32_t sub = std::exchange(g_sublistaPendente[j], 0u); sub && sub < PS2_RAM_SIZE && objs[j])
                        wr32(rdram, 0x5E6B40u + static_cast<uint32_t>(j) * 0x33C0u + 0x24Cu, sub);
                for (int j = 0; j < 2; ++j)
                    if (g_golpePedido[j].exchange(false, std::memory_order_relaxed) && objs[j] && mode <= 1u && inGameplay(rdram) && temGolpe(j))
                    {
                        const std::string &g = mksm_mods::lutador(g_logico[j])->golpeL3;
                        const size_t sep = g.find('_');
                        Botao b{};
                        const uint32_t dn = sep != std::string::npos && lerBotao(g.c_str() + sep + 1, b)
                                                ? donorNode(rdram, donorList(rdram, std::atoi(g.c_str())), b) : 0u;
                        if (!dn)
                            continue;
                        const R5900Context antes = *ctx;
                        ctx->r[4] = _mm_set_epi64x(0, 0x5E6B40u + static_cast<uint32_t>(j) * 0x33C0u); // controle do jogador (o do hookMatch), não o [0x6826A8]
                        ctx->r[5] = _mm_set_epi64x(0, dn);
                        g_origMatch(rdram, ctx, runtime);
                        // a sublista do nó vira a lista ativa, como no casador: nela está a continuação do golpe (o pisão do Kintaro);
                        // sem isso o Lagando só subia e voltava ao chão de uma vez (16/12)
                        if (getRegU32(ctx, 2) == 1u)
                            if (const uint32_t sub = rd32(rdram, dn + 0x20u); sub && sub < PS2_RAM_SIZE)
                                wr32(rdram, 0x5E6B40u + static_cast<uint32_t>(j) * 0x33C0u + 0x24Cu, sub);
                        *ctx = antes;
                    }
                if (g_state.active && save && mode <= 1u) // habilidades ativas: atalhos L3/R3 e o pedido do botão
                {
                    const Arvore &a = arvore();
                    for (int j = 0; j < 2; ++j)
                    {
                        Player &p = g_state.players[j];
                        bool liberada[kHabCount] = {};
                        for (size_t n = 0; n < a.nos.size(); ++n)
                            if (a.nos[n].ativa >= 0 && pego(p, static_cast<int>(n)))
                                liberada[a.nos[n].ativa] = true;
                        for (int8_t &s : p.atalho)
                            if (s >= 0 && (s >= kHabCount || !liberada[s]))
                                s = -1; // refez a árvore: o atalho sai
                        const int h = p.pedido;
                        p.pedido = -1;
                        const uint32_t agora = g_vsync.load(std::memory_order_relaxed);
                        if (h < 0 || h >= kHabCount || !liberada[h] || agora < p.recargaAte[h] || !objs[j] || !inGameplay(rdram))
                            continue;
                        p.ativaAte[h] = agora + static_cast<uint32_t>(kHabilidades[h].duracao) * 60u;
                        p.recargaAte[h] = agora + static_cast<uint32_t>(kHabilidades[h].recarga) * 60u;
                        ++p.ativacoes, p.ultimaAtiva = static_cast<int8_t>(h);
                        if (h == HabFolego) // cura 30% da vida na hora
                        {
                            const int32_t hp = static_cast<int32_t>(rd32(rdram, objs[j] + 0x398u)), max = static_cast<int32_t>(rd32(rdram, objs[j] + 0x3A0u));
                            if (hp > 0 && hp < max)
                            {
                                const int32_t now = std::min(max, hp + max * 3 / 10);
                                wr32(rdram, objs[j] + 0x398u, static_cast<uint32_t>(now));
                                hudHealed(rdram, now - hp);
                            }
                        }
                        if (h == HabGrito && mode == 1u && objs[1 - j]) // Ko-op: o parceiro também
                            g_state.players[1 - j].ativaAte[HabGrito] = p.ativaAte[HabGrito];
                    }
                }
                if (g_state.active && save && mode <= 1u)
                    for (int j = 0; j < 2; ++j)
                        g_state.extraInimigo[j] = extraInimigo(cfg(), g_state.players[j], rd32(rdram, save + 0x4BE4u + static_cast<uint32_t>(j) * 0x60u));
                if (g_state.active && save && mode <= 1u && rd32(rdram, 0x6427B0u) == kSalaFinal) // abriu a sala final: +1 refazer
                    for (Player &p : g_state.players)
                        if (!p.refazerFinal)
                            p.refazerFinal = true, ++p.refazer;
                if (g_state.active && save && mode <= 1u) // região da árvore pelo lutador; nós soltos (outra árvore) voltam
                    for (int j = 0; j < 2; ++j)
                        if (const int reg = objs[j] ? regiaoDoLutador(fighterId(rdram, save, j)) : -1; reg != g_state.regiao[j])
                        {
                            g_state.regiao[j] = reg;
                            Player &p = g_state.players[j];
                            if (!conectada(p, reg))
                                std::fill(std::begin(p.nos), std::end(p.nos), uint8_t(0)), p.aviso = true;
                        }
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
                        want[j] = static_cast<int32_t>(std::lround(base * vidaMult(efeitosDe(c, g_state.players[j]))));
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
                            const Efeitos e = efeitosDe(c, p);
                            double rate = regenPorSegundo(e);
                            if (e.v[EfPeleFechada] > 0 && rd32(rdram, 0x67B79Cu) - p.ultimoGolpe > 300u) // 5 s sem apanhar
                                rate *= 1.0 + e.v[EfPeleFechada];
                            const double r = max * rate / 60.0 + p.regenCarry; // 60 quadros/s
                            int32_t add = static_cast<int32_t>(r);
                            p.regenCarry = r - add;
                            if (const uint32_t other = objs[1 - j]; add > 0 && e.v[EfEloIrmaos] > 0 && mode == 1u && other) // Elo de Irmãos
                            {
                                const int32_t half = add / 2, ohp = static_cast<int32_t>(rd32(rdram, other + 0x398u));
                                if (half > 0 && ohp > 0 && ohp < static_cast<int32_t>(rd32(rdram, other + 0x3A0u)))
                                    wr32(rdram, other + 0x398u, static_cast<uint32_t>(ohp + half)), hudHealed(rdram, half), add -= half;
                            }
                            const int32_t before = hp;
                            hp = std::min(max, hp + add);
                            hudHealed(rdram, hp - before);
                        }
                        if (hp > 0)
                            wr32(rdram, obj + 0x398u, static_cast<uint32_t>(hp));
                    }
                }
            }
            golpesShiva(rdram, ctx, runtime); // fora da trava: os eventos podem chamar o dano (hookDamage)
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
            if (g_desligaEstatua) // fora da trava: activatetrigger com 0 no gatilho 3 (o da luta), como o fim da luta do Ermac
            {
                g_desligaEstatua = false;
                if (const uint32_t v = rd32(rdram, kEst + 0x24u))
                {
                    const R5900Context keep = *ctx;
                    std::memcpy(rdram + kEst + 0x80u, rdram + v, 0x18);
                    wr32(rdram, kEst + 0x80u, 0u), wr32(rdram, kEst + 0x30u + 8u, kEst + 0x80u);
                    ctx->r[4] = _mm_set_epi64x(0, 0), ctx->r[5] = _mm_set_epi64x(0, kEst + 0x30u);
                    g_origTrigger(rdram, ctx, runtime);
                    *ctx = keep;
                }
                // E solta a câmera de luta, como a ação "fightcam_off" do roteiro (comando cameraoffon, func_161550, valores {0x40, 0}):
                // câmera 0x40 da lista em [0x4B2180] (+284 primeiro número, +28 + i×4 objetos), +652 = ligada. Escrito direto porque a
                // função cede no meio quando chamada de fora (medido em 06/12); sem isso a câmera ficava presa depois da vitória.
                if (const uint32_t m = rd32(rdram, 0x4B2180u); m >= 0x80000u && m < PS2_RAM_SIZE)
                    if (const uint32_t c = rd32(rdram, m + (0x40u - rd32(rdram, m + 284u)) * 4u + 28u); c >= 0x80000u && c < PS2_RAM_SIZE)
                        wr32(rdram, c + 652u, 0u);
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
                // Depois da luta do Ermac a entrada do gatilho 3 guarda em +0x10 quando ele disparou (-1 = nunca) e ligar de novo não
                // dispara mais: as estátuas não soltavam ninguém nem saindo e voltando (save do usuário de 06/12). Volta a "nunca".
                if (const uint32_t m = rd32(rdram, 0x525260u); m >= 0x80000u && m < PS2_RAM_SIZE)
                    wr32(rdram, m + 3u * 0x110u + 0x10u, 0xFFFFFFFFu);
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
                    // Lutador escolhido com L2/R2 na tela de dificuldade: gravado no save quando a primeira sala é
                    // montada (antes disso o jogo ainda reescreve save+0xCC/0xD0 com a seleção). Sempre pendente: sem
                    // escolha (-1) a sala zera o lutador novo do jogo anterior (o Lagando, na vaga do Liu Kang, voltava
                    // quando o Liu Kang era escolhido na seleção do jogo; 16/12) e não grava nada no save.
                    g_fighterPending = true;
                    const bool rpg = g_state.armed && difficulty == 2u;
                    g_state = State{};
                    g_state.active = rpg;
                    if (const char *xp = std::getenv("MKSM_RPG_TEST_XP"); rpg && xp) // roteiro de teste: começa com XP
                        for (Player &p : g_state.players)
                            p.xpGained = std::max(0LL, std::atoll(xp)), p.shownLevel = levelLocked(p);
                    if (const char *ids = std::getenv("MKSM_RPG_TEST_ARVORE"); rpg && ids) // roteiro de teste: começa com estes nós
                    {
                        std::istringstream in(ids);
                        const Arvore &a = arvore();
                        for (std::string id; std::getline(in, id, ',');)
                            for (size_t n = 0; n < a.nos.size(); ++n)
                                if (a.nos[n].id == id)
                                    for (Player &p : g_state.players)
                                        marca(p, static_cast<int>(n), true), atalhoNovo(p, static_cast<int>(n));
                    }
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
                    // lutador novo do slot (ou nenhum: desfaz o empréstimo de um jogo anterior na próxima sala)
                    g_logico[0] = g_logico[1] = -1;
                    if (slot >= 0)
                    {
                        std::ifstream in(lutadoresFile(0, slot));
                        for (std::string linha; std::getline(in, linha);)
                            if (linha.size() > 3 && (linha.rfind("J1=", 0) == 0 || linha.rfind("J2=", 0) == 0))
                                g_logico[linha[1] - '1'] = std::atoi(linha.c_str() + 3);
                    }
                    g_logicoPendente = true;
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

        // Ganho da barra de fatality (func_17BB50(objeto, ganho em $f12), chamada pela func_1757D0 a cada acerto): o Carniceiro
        // dobra o ganho de quem o tem. Muda o argumento antes da original (ARQUITETURA.md §5: nada depois dela).
        PS2Runtime::RecompiledFunction g_origBarGain;
        void hookBarGain(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            {
                std::lock_guard<std::mutex> lock(g_mutex);
                const uint32_t o = getRegU32(ctx, 4);
                for (int j = 0; j < 2; ++j)
                    if (g_state.active && o == 0x5E6B40u + static_cast<uint32_t>(j) * 0x33C0u && efeitosDe(cfg(), g_state.players[j]).v[EfCarniceiro] > 0)
                        ctx->f[12] *= 2.0f;
            }
            g_origBarGain(rdram, ctx, runtime);
        }

        // Depois da func_2ED5C0 (calcula os pontos de golpe de todos os objetos) o jogo chama a func_3069A0, só dali e uma vez
        // por quadro, antes da colisão: o ponto da cabeça é reescrito na entrada dela (um gancho depois da 2ED5C0 podia rodar
        // antes de ela terminar, ARQUITETURA.md §5).
        PS2Runtime::RecompiledFunction g_origAfterPoints;
        void hookAfterPoints(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            for (int k = 0; k < 2; ++k)
                throwStep(rdram, k);
            g_origAfterPoints(rdram, ctx, runtime);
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
        replace(runtime, 0x1A1B48u, hookMenuFlags, g_origMenuFlags);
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
        g_evento = runtime.lookupFunction(0x345B10u);
        replace(runtime, 0x183978u, hookFrame, g_origFrame);
        replace(runtime, 0x3069A0u, hookAfterPoints, g_origAfterPoints);
        replace(runtime, 0x17BB50u, hookBarGain, g_origBarGain);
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
        const int j = std::clamp(player, 0, 1);
        const Player &p = g_state.players[j];
        s.active = g_state.active && g_inStory.load(std::memory_order_relaxed);
        s.coop = g_state.coop;
        s.maxLevel = cfg().maxLevel;
        s.pointsPerLevel = cfg().pointsPerLevel;
        s.xpGained = p.xpGained;
        s.level = levelFor(cfg(), p.xpGained, &s.xpInLevel, &s.xpStep);
        s.freePoints = freeLocked(p);
        s.spentPoints = gastos(p);
        s.bossPoints = std::popcount(p.chefes) * cfg().pontosPorChefe;
        s.respecs = p.refazer;
        s.respecFree = cfg().refazerLivre;
        s.notice = p.aviso;
        s.region = g_state.regiao[j];
        const Config &c = cfg();
        s.enemyDamagePct = static_cast<int>(std::lround(c.enemyDamage + c.enemyPerLevel * (s.level - 1) + g_state.extraInimigo[j]));
        s.enemyHealthPct = static_cast<int>(std::lround(c.enemyHealth + c.enemyPerLevel * (s.level - 1) + g_state.extraInimigo[j]));
        s.bossHealthPct = static_cast<int>(std::lround(c.bossHealth));
        const uint32_t agora = g_vsync.load(std::memory_order_relaxed);
        for (int k = 0; k < 2; ++k)
            if (const int h = p.atalho[k] == -1 && k == 0 && temGolpe(j) ? kAbilityMove : p.atalho[k]; h == kAbilityMove)
                s.slotAbility[k] = h;
            else if (h >= 0)
            {
                s.slotAbility[k] = h;
                s.slotActiveSec[k] = p.ativaAte[h] > agora ? static_cast<int>((p.ativaAte[h] - agora + 59u) / 60u) : 0;
                s.slotCooldownSec[k] = p.recargaAte[h] > agora ? static_cast<int>((p.recargaAte[h] - agora + 59u) / 60u) : 0;
            }
        s.activations = p.ativacoes, s.lastActivated = p.ultimaAtiva;
        return s;
    }

    std::vector<TreeNode> treeView(int player, int &region)
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        const int j = std::clamp(player, 0, 1);
        const Player &p = g_state.players[j];
        const Arvore &a = arvore();
        region = g_state.regiao[j];
        const bool livre = freeLocked(p) > 0;
        std::vector<TreeNode> out(a.nos.size());
        for (size_t n = 0; n < a.nos.size(); ++n)
        {
            const No &no = a.nos[n];
            TreeNode &t = out[n];
            t.x = no.x, t.y = no.y, t.type = no.tipo, t.region = no.regiao;
            t.name = mksm_idioma::tr(no.nome), t.links = no.viz;
            if (!no.texto.empty())
                t.text = mksm_idioma::tr(no.texto);
            else
                for (const auto &[formato, valor] : no.textoEf) // sem descrição: os efeitos por extenso, no idioma
                {
                    char buf[160];
                    std::snprintf(buf, sizeof buf, mksm_idioma::tr(formato), valor);
                    t.text += (t.text.empty() ? "" : "; ") + std::string(buf);
                }
            t.taken = pegoOuEntrada(p, region, static_cast<int>(n));
            t.ability = no.ativa;
            if (no.tipo == NoPequeno && !no.ef.empty())
                switch (no.ef[0].first)
                {
                case EfDano: case EfDanoMais: case EfDanoCombo: case EfDanoEspecial: case EfGolpeFinal: case EfAdrenalina: case EfCacador: t.stat = 0; break;
                case EfDefesa: case EfRecebidoMais: case EfMuralha: t.stat = 1; break;
                case EfVida: case EfVidaMais: t.stat = 2; break;
                case EfRoubo: case EfRouboMais: case EfSede: t.stat = 3; break;
                case EfRegen: case EfRegenMais: case EfPeleFechada: t.stat = 4; break;
                case EfXp: case EfXpMais: t.stat = 5; break;
                default: break;
                }
            t.available = livre && alcancavel(p, region, static_cast<int>(n));
        }
        return out;
    }

    bool takeNode(int player, int node)
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        const int j = std::clamp(player, 0, 1);
        Player &p = g_state.players[j];
        if (!g_state.active || freeLocked(p) <= 0 || !alcancavel(p, g_state.regiao[j], node))
            return false;
        marca(p, node, true);
        atalhoNovo(p, node, temGolpe(j));
        p.aviso = false;
        return true;
    }

    bool respec(int player)
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        Player &p = g_state.players[std::clamp(player, 0, 1)];
        if (!g_state.active || gastos(p) == 0 || (p.refazer <= 0 && !cfg().refazerLivre))
            return false;
        std::fill(std::begin(p.nos), std::end(p.nos), uint8_t(0));
        if (!cfg().refazerLivre)
            --p.refazer;
        return true;
    }

    void useAbility(int player, int slot)
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        const int j = std::clamp(player, 0, 1);
        Player &p = g_state.players[j];
        if (slot < 0 || slot > 1)
            return;
        // golpe do lutador: só no L3 (o R3 é a câmera do jogo; usuário, 16/12); no RPG, se o L3 está com ele ou vazio
        const int h = slot == 0 && (!g_state.active || p.atalho[0] < 0) ? kAbilityMove : g_state.active ? p.atalho[slot] : -1;
        if (h == kAbilityMove && temGolpe(j))
            g_golpePedido[j].store(true, std::memory_order_relaxed);
        else if (g_state.active && h >= 0)
            p.pedido = static_cast<int8_t>(h);
    }
    bool hasFighterMove(int player) { return temGolpe(std::clamp(player, 0, 1)); }
    const char *abilityName(int ability)
    {
        if (ability == kAbilityMove)
            return mksm_idioma::tr("Golpe especial");
        return ability >= 0 && ability < kHabCount ? mksm_idioma::tr(kHabilidades[ability].nome) : "";
    }
    std::vector<int> unlockedAbilities(int player)
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        const Player &p = g_state.players[std::clamp(player, 0, 1)];
        const Arvore &a = arvore();
        std::vector<int> out;
        for (size_t n = 0; n < a.nos.size(); ++n)
            if (a.nos[n].ativa >= 0 && pego(p, static_cast<int>(n)) && std::find(out.begin(), out.end(), a.nos[n].ativa) == out.end())
                out.push_back(a.nos[n].ativa);
        std::sort(out.begin(), out.end());
        return out;
    }
    void setAbilitySlot(int player, int slot, int ability)
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        Player &p = g_state.players[std::clamp(player, 0, 1)];
        if (slot < 0 || slot > 1 || ability < (slot == 0 ? kAbilityMove : -1) || ability >= kHabCount) // o golpe só no L3
            return;
        if (ability >= 0 && p.atalho[1 - slot] == ability) // a mesma no outro botão: troca
            p.atalho[1 - slot] = p.atalho[slot];
        p.atalho[slot] = static_cast<int8_t>(ability);
    }

    std::vector<std::string> effectSummary(int player)
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        const Player &p = g_state.players[std::clamp(player, 0, 1)];
        const Efeitos e = efeitosDe(cfg(), p);
        std::vector<std::string> out;
        char buf[96];
        const auto pct = [](double f) { return static_cast<int>(std::lround(f * 100.0)); };
        if (const int d = pct(danoMult(e) - 1.0); d) std::snprintf(buf, sizeof buf, mksm_idioma::tr("Dano causado %+d%%"), d), out.push_back(buf);
        if (const int d = pct(recebidoMult(e) - 1.0); d) std::snprintf(buf, sizeof buf, mksm_idioma::tr("Dano recebido %+d%%"), d), out.push_back(buf);
        if (const int d = pct(vidaMult(e) - 1.0); d) std::snprintf(buf, sizeof buf, mksm_idioma::tr("Vida máxima %+d%%"), d), out.push_back(buf);
        if (const double r = rouboFrac(e); r > 0) std::snprintf(buf, sizeof buf, mksm_idioma::tr("Roubo de vida %.1f%% do dano"), r * 100.0), out.push_back(buf);
        if (const double r = regenPorSegundo(e); r > 0) std::snprintf(buf, sizeof buf, mksm_idioma::tr("Regeneração %.1f%% da vida por segundo"), r * 100.0), out.push_back(buf);
        if (const int d = pct(xpMult(e) - 1.0); d) std::snprintf(buf, sizeof buf, mksm_idioma::tr("XP para o nível %+d%%"), d), out.push_back(buf);
        const Arvore &a = arvore();
        for (size_t n = 0; n < a.nos.size(); ++n) // notáveis e chaves pegos, pelo nome
            if (pego(p, static_cast<int>(n)) && a.nos[n].tipo != NoPequeno)
                out.push_back(mksm_idioma::tr(a.nos[n].nome));
        return out;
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
        // Diálogo "Sim/Não" do menu (0x5CC634 = 1, 0x5CC608 = 2) fora de uma partida (0x50BC14 = 0), por cima da seleção de
        // personagem: a lista de nomes dela (0x5CC640..0x5CC6A0, textos do jogo; 0x67C = LIU KANG) está montada. Antes era
        // "fora do Load Game" (0x4AFC1C = 0), mas o jogo não zera essa marca depois de carregar um save: jogar, sair e
        // começar um jogo novo escondia o painel de lutador (pedido do usuário, 15/12). 0x5BE708, usado antes, pisca.
        bool selecao = false;
        for (uint32_t a = 0x5CC640u; a < 0x5CC6A0u && !selecao; a += 4u)
            selecao = rd32(rdram, a) == 0x67Cu;
        const bool open = rd32(rdram, 0x5CC634u) == 1u && rd32(rdram, 0x5CC608u) == 2u && rd32(rdram, 0x4F4B68u) == 0u &&
                          rd32(rdram, 0x50BC14u) == 0u && selecao;
        cursorHard = open && rd32(rdram, 0x6FA678u) == 0u;
        return open;
    }

    void setInStory(bool on)
    {
        if (g_inStory.exchange(on, std::memory_order_relaxed) != on)
        {
            std::lock_guard<std::mutex> lock(g_mutex);
            if (on != g_nomeAplicado)
                aplicaNomes(on);
        }
    }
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
            {
                writeCardLocked(port, k);
                std::error_code ec;
                if (g_logico[0] >= 0 || g_logico[1] >= 0)
                {
                    std::ofstream out(lutadoresFile(port, k), std::ios::trunc);
                    out << "# Lutadores novos (mods/lutadores) do slot " << k + 1 << ": o save guarda só a vaga. Copie junto com o save.\n";
                    for (int j = 0; j < 2; ++j)
                        if (g_logico[j] >= 0)
                            out << 'J' << j + 1 << '=' << g_logico[j] << '\n';
                }
                else
                    std::filesystem::remove(lutadoresFile(port, k), ec);
            }
        }
        g_card[port] = std::move(now);
        g_cardPath[port] = path;
    }

#include "mksm_autoteste.inc" // selfTest()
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
