#pragma once
// Modo RPG do Shaolin Monks (PLANO_RPG.md): o XP ganho dá níveis, cada nível um ponto para a árvore de passivas (PLANO_ARVORE.md).
// Só os .cpp que usam incluem este header (nunca o ps2_runtime.h: recompilaria o código gerado).
#include <cstdint>
#include <string>
#include <vector>

class PS2Runtime;

namespace mksm_rpg
{
    constexpr int kAtalhos = 1; // botões com poder: L3 (depois, o direcional para cima e para baixo: PLANO_ARVORE.md T11)
    struct Snapshot
    {
        bool active = false, coop = false; // o jogo carregado é RPG; no co-op cada jogador tem perfil
        int level = 1, maxLevel = 100, freePoints = 0, spentPoints = 0, bossPoints = 0, pointsPerLevel = 1;
        int64_t xpGained = 0, xpInLevel = 0, xpStep = 0; // progresso: xpInLevel / xpStep (0 no nível máximo)
        int respecs = 0;           // quantas vezes ainda pode refazer a árvore
        bool respecFree = false;   // RPG_REFAZER_LIVRE=1
        bool notice = false;       // os pontos voltaram livres (save de antes da árvore ou árvore trocada)
        int region = -1;           // região da árvore do lutador (0 Sangue, 1 Pedra, 2 Espírito, 3 Fúria)
        int enemyDamagePct = 0, enemyHealthPct = 0, bossHealthPct = 0; // dificuldade: % a mais nos inimigos (chefes: vida à parte)
        int slotAbility[kAtalhos] = {-1};  // habilidade ativa no L3 (abilityName), -1 nenhuma, kAbilityMove o golpe do lutador
        int slotActiveSec[kAtalhos] = {}, slotCooldownSec[kAtalhos] = {}; // segundos que faltam do efeito e da recarga
        uint32_t activations = 0;          // muda a cada uso: a janela mostra o nome da que foi usada
        int lastActivated = -1;
    };
    // Um nó da árvore de passivas (PLANO_ARVORE.md), como a janela desenha.
    struct TreeNode
    {
        float x = 0, y = 0;
        int type = 0, region = 0; // tipo: 0 pequeno, 1 notável, 2 chave, 3 entrada; região: 0..3, 4 = centro
        bool taken = false, available = false; // pego (ou a entrada do jogador); pode ser pego agora
        int ability = -1; // habilidade ativa que o nó libera (abilityName), -1 nenhuma
        int stat = -1;    // nó pequeno: 0 dano, 1 defesa, 2 vida, 3 roubo de vida, 4 regeneração, 5 XP (a cor dele)
        std::string name, text;
        std::vector<int> links;
    };

    void install(PS2Runtime &runtime); // game_overrides_mksm.cpp: troca as funções do jogo
    Snapshot snapshot(int player = 0); // 0 = jogador 1, 1 = jogador 2
    std::vector<TreeNode> treeView(int player, int &region);
    bool takeNode(int player, int node);  // false: sem ponto livre ou fora de alcance
    bool respec(int player);              // devolve todos os nós (gasta um refazer)
    std::vector<std::string> effectSummary(int player); // "Dano causado +12%", notáveis e chaves pegos
    // Habilidades ativas (L3 na luta): usar a do atalho, nomes, as liberadas pela árvore e qual vai no botão.
    constexpr int kAbilityMove = -2; // no atalho: o golpe no L3 do lutador novo (golpe_l3 no registro dele)
    void useAbility(int player, int slot);
    bool hasFighterMove(int player); // o lutador do jogador tem golpe no L3
    const char *abilityName(int ability);
    std::vector<int> unlockedAbilities(int player);
    void setAbilitySlot(int player, int slot, int ability);
    int takeLevelUps(int player, int &newLevel); // níveis ganhos desde a última chamada (aviso na tela)

    // Tela de dificuldade de um jogo novo: L3 (F2) arma o RPG; vale se o jogo começar no Hard.
    bool difficultyScreen(const uint8_t *rdram, bool &cursorHard);
    bool armed();
    void setArmed(bool on);
    void setInStory(bool on); // janela: há uma partida de história/co-op carregada (fora dela, o RPG não aparece)
    bool inStory();
    // Lutador do jogo novo (-1 = o da seleção do jogo): vale só ao começar um jogo novo (save+0xCC / save+0xD0).
    int fighterPick(int player);
    void setFighterPick(int player, int id);

    // O save do MKSM é um arquivo por cartão com 9 slots; o perfil RPG fica em rpg_mc<cartão>_slot<n>.ini.
    constexpr int kSlots = 9;
    bool slotIsRpg(int port, int slot, int &level); // tag na tela de load
    bool loadScreen(const uint8_t *rdram);          // a tela "Load Game" (lista de 9 slots) está aberta
    void noteCardFile(int port, const std::string &path); // MemoryCard.cpp: o jogo leu o save (guarda uma cópia)
    void onCardWrite(int port, const std::string &path);  // MemoryCard.cpp: o jogo gravou o save

    bool selfTest(); // curva, multiplicadores e árvore (PLANO_RPG.md B1, PLANO_ARVORE.md T2)
}
