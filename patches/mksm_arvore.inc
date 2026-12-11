// Árvore de passivas do RPG (PLANO_ARVORE.md): incluído no namespace anônimo de mksm_rpg.cpp, depois de Player e State.
// A árvore vem de arvore_rpg.txt ao lado do mksm.ini (fronteira de confiança: validada; com erro, volta à padrão) ou da
// padrão embutida abaixo, que também é gravada em arvore_rpg_padrao.txt para servir de modelo.
//
// Formato, uma linha por item (# comenta):
//   no <id> <x> <y> <pequeno|notavel|chave|entrada> <sangue|pedra|espirito|furia|centro> <efeitos ou -> | <nome> [| <descrição>]
//   liga <id> <id> [<id>...]      liga cada um ao seguinte (nos dois sentidos)
//   entrada <região> <id>         onde começa quem é daquela região
//   lutador <bloco> [<bloco>...] <região>
// Efeitos: chave=valor separados por vírgula, em %: dano, defesa (dano recebido a menos), vida, roubo (do dano causado),
// regen (%/s), xp; "mais/menos" (multiplicam): dano_mais, recebido_mais, vida_mais, regen_mais, xp_mais, roubo_mais
// (-100 = zera); especiais: golpe_final, sede, pele_fechada, muralha, adrenalina, cacador, dano_combo, dano_especial,
// e as chaves ultimo_suspiro, imortal, sabio, elo_irmaos, furia_sem_fim, carniceiro (=1).

        const char *const kArvorePadrao = R"ARV(
no es0 0 -160 entrada espirito - | Entrada: Espírito
entrada espirito es0
no est1 0 -260 pequeno espirito regen=0.1 | Respiração
no est2 0 -360 pequeno espirito regen=0.1 | Respiração
no est3 0 -460 pequeno espirito regen=0.1 | Respiração
no esa1 -192 -526 pequeno espirito xp=3 | Estudo
no esa2 -226 -620 pequeno espirito xp=3 | Estudo
no esa3 -260 -714 pequeno espirito xp=3 | Estudo
no esa4 -294 -808 pequeno espirito xp=3 | Estudo
no esan -328 -902 notavel espirito sabio=1 | Sábio | +1 ponto da árvore a cada 10 níveis
no esa5 -414 -976 pequeno espirito regen=0.1 | Respiração
no esa6 -453 -1068 pequeno espirito regen=0.1 | Respiração
no esak -565 -1159 chave espirito xp_mais=50,regen_mais=100,vida_mais=-20 | Monge Iluminado | 50% mais XP para o nível e regeneração 2×; 20% menos vida máxima
no esb1 192 -526 pequeno espirito regen=0.1 | Respiração
no esb2 226 -620 pequeno espirito regen=0.1 | Respiração
no esb3 260 -714 pequeno espirito regen=0.1 | Respiração
no esb4 294 -808 pequeno espirito regen=0.1 | Respiração
no esbn 328 -902 notavel espirito xp=15 | Ladrão de Almas | +15% de XP para o nível
no esb5 414 -976 pequeno espirito regen=0.1 | Respiração
no esb6 453 -1068 pequeno espirito regen=0.1 | Respiração
no esbk 565 -1159 chave espirito elo_irmaos=1,vida_mais=-10 | Elo de Irmãos | No Ko-op, metade da sua cura vai para o parceiro; 10% menos vida própria
no fu0 160 0 entrada furia - | Entrada: Fúria
entrada furia fu0
no fut1 260 0 pequeno furia dano=4 | Força
no fut2 360 0 pequeno furia dano=4 | Força
no fut3 460 0 pequeno furia dano=4 | Força
no fua1 526 -192 pequeno furia dano_combo=6 | Ritmo
no fua2 620 -226 pequeno furia dano_combo=6 | Ritmo
no fua3 714 -260 pequeno furia dano_combo=6 | Ritmo
no fua4 808 -294 pequeno furia dano_combo=6 | Ritmo
no fuan 902 -328 notavel furia adrenalina=20 | Adrenalina | Depois de apanhar, +20% de dano por 3 s
no fua5 976 -414 pequeno furia dano_combo=6 | Ritmo
no fua6 1068 -453 pequeno furia dano_combo=6 | Ritmo
no fuak 1159 -565 chave furia furia_sem_fim=1,recebido_mais=15 | Fúria Sem Fim | Cada acerto do combo +2% de dano (até +40%), zera ao apanhar; 15% mais dano recebido
no fub1 526 192 pequeno furia dano_especial=6 | Técnica
no fub2 620 226 pequeno furia dano_especial=6 | Técnica
no fub3 714 260 pequeno furia dano_especial=6 | Técnica
no fub4 808 294 pequeno furia dano_especial=6 | Técnica
no fubn 902 328 notavel furia cacador=25 | Caçador de Demônios | +25% de dano em Onis, Tarkatas e demônios
no fub5 976 414 pequeno furia dano_especial=6 | Técnica
no fub6 1068 453 pequeno furia dano_especial=6 | Técnica
no fubk 1159 565 chave furia carniceiro=1,roubo_mais=-100 | Carniceiro | A barra de fatality enche 2× e a fatality cura 30%; sem roubo de vida
no pe0 0 160 entrada pedra - | Entrada: Pedra
entrada pedra pe0
no pet1 0 260 pequeno pedra vida=5 | Vigor
no pet2 0 360 pequeno pedra vida=5 | Vigor
no pet3 0 460 pequeno pedra vida=5 | Vigor
no pea1 192 526 pequeno pedra defesa=3 | Couraça
no pea2 226 620 pequeno pedra defesa=3 | Couraça
no pea3 260 714 pequeno pedra defesa=3 | Couraça
no pea4 294 808 pequeno pedra defesa=3 | Couraça
no pean 328 902 notavel pedra regen=0.3,pele_fechada=200 | Pele Fechada | Regenera 0,3% da vida por segundo; +200% depois de 5 s sem apanhar
no pea5 414 976 pequeno pedra defesa=3 | Couraça
no pea6 453 1068 pequeno pedra defesa=3 | Couraça
no peak 565 1159 chave pedra recebido_mais=-40,dano_mais=-25 | Pele de Pedra | 40% menos dano recebido; 25% menos dano causado
no peb1 -192 526 pequeno pedra vida=5 | Vigor
no peb2 -226 620 pequeno pedra vida=5 | Vigor
no peb3 -260 714 pequeno pedra vida=5 | Vigor
no peb4 -294 808 pequeno pedra vida=5 | Vigor
no pebn -328 902 notavel pedra muralha=50 | Muralha | 50% menos dano dos chefes
no peb5 -414 976 pequeno pedra vida=5 | Vigor
no peb6 -453 1068 pequeno pedra vida=5 | Vigor
no pebk -565 1159 chave pedra imortal=1 | Imortal | Um golpe que mataria deixa com 1 de vida; volta a cada sala
no sa0 -160 0 entrada sangue - | Entrada: Sangue
entrada sangue sa0
no sat1 -260 0 pequeno sangue dano=4 | Força
no sat2 -360 0 pequeno sangue dano=4 | Força
no sat3 -460 0 pequeno sangue dano=4 | Força
no saa1 -526 192 pequeno sangue roubo=0.6 | Sanguessuga
no saa2 -620 226 pequeno sangue roubo=0.6 | Sanguessuga
no saa3 -714 260 pequeno sangue roubo=0.6 | Sanguessuga
no saa4 -808 294 pequeno sangue roubo=0.6 | Sanguessuga
no saan -902 328 notavel sangue golpe_final=50 | Golpe Final | +50% de dano em inimigo com menos de 20% de vida
no saa5 -976 414 pequeno sangue roubo=0.6 | Sanguessuga
no saa6 -1068 453 pequeno sangue roubo=0.6 | Sanguessuga
no saak -1159 565 chave sangue roubo_mais=200,regen_mais=-100 | Pacto de Sangue | Roubo de vida 3×; a regeneração não funciona
no sab1 -526 -192 pequeno sangue dano=4 | Força
no sab2 -620 -226 pequeno sangue dano=4 | Força
no sab3 -714 -260 pequeno sangue dano=4 | Força
no sab4 -808 -294 pequeno sangue dano=4 | Força
no sabn -902 -328 notavel sangue sede=5 | Sede | Matar um inimigo cura 5% da vida
no sab5 -976 -414 pequeno sangue dano=4 | Força
no sab6 -1068 -453 pequeno sangue dano=4 | Força
no sabk -1159 -565 chave sangue ultimo_suspiro=1 | Último Suspiro | Abaixo de 25% de vida, 60% mais dano; acima de 75%, 20% menos dano
no c1 163 -163 pequeno centro vida=3 | Caminho
no c2 163 163 pequeno centro vida=3 | Caminho
no c3 -163 163 pequeno centro vida=3 | Caminho
no c4 -163 -163 pequeno centro vida=3 | Caminho
liga es0 est1
liga est1 est2
liga est2 est3
liga est3 esa1
liga esa1 esa2
liga esa2 esa3
liga esa3 esa4
liga esa4 esan
liga esan esa5
liga esa5 esa6
liga esa6 esak
liga est3 esb1
liga esb1 esb2
liga esb2 esb3
liga esb3 esb4
liga esb4 esbn
liga esbn esb5
liga esb5 esb6
liga esb6 esbk
liga fu0 fut1
liga fut1 fut2
liga fut2 fut3
liga fut3 fua1
liga fua1 fua2
liga fua2 fua3
liga fua3 fua4
liga fua4 fuan
liga fuan fua5
liga fua5 fua6
liga fua6 fuak
liga fut3 fub1
liga fub1 fub2
liga fub2 fub3
liga fub3 fub4
liga fub4 fubn
liga fubn fub5
liga fub5 fub6
liga fub6 fubk
liga pe0 pet1
liga pet1 pet2
liga pet2 pet3
liga pet3 pea1
liga pea1 pea2
liga pea2 pea3
liga pea3 pea4
liga pea4 pean
liga pean pea5
liga pea5 pea6
liga pea6 peak
liga pet3 peb1
liga peb1 peb2
liga peb2 peb3
liga peb3 peb4
liga peb4 pebn
liga pebn peb5
liga peb5 peb6
liga peb6 pebk
liga sa0 sat1
liga sat1 sat2
liga sat2 sat3
liga sat3 saa1
liga saa1 saa2
liga saa2 saa3
liga saa3 saa4
liga saa4 saan
liga saan saa5
liga saa5 saa6
liga saa6 saak
liga sat3 sab1
liga sab1 sab2
liga sab2 sab3
liga sab3 sab4
liga sab4 sabn
liga sabn sab5
liga sab5 sab6
liga sab6 sabk
liga es0 c1
liga c1 fu0
liga fu0 c2
liga c2 pe0
liga pe0 c3
liga c3 sa0
liga sa0 c4
liga c4 es0
lutador 0 82 83 66 14 28 56 52 55 54 8 9 16 10 sangue
lutador 74 47 57 81 58 64 15 36 33 37 31 30 86 43 42 5 26 19 11 pedra
lutador 1 72 68 85 53 70 88 69 62 63 27 2 76 77 17 20 18 29 23 espirito
lutador 89 67 90 75 84 65 59 71 73 7 24 34 12 13 6 furia
)ARV";

        enum TipoNo : uint8_t { NoPequeno, NoNotavel, NoChave, NoEntrada };
        enum : int8_t { RegSangue, RegPedra, RegEspirito, RegFuria, RegCentro, RegCount = 4 };
        const char *const kRegioes[] = {"sangue", "pedra", "espirito", "furia", "centro"};
        const char *const kRegiaoNome[] = {"Sangue", "Pedra", "Espírito", "Fúria", "Centro"};
        struct No
        {
            std::string id, nome, texto; // texto: a descrição, ou os efeitos por extenso
            float x = 0, y = 0;
            TipoNo tipo = NoPequeno;
            int8_t regiao = RegCentro;
            std::vector<std::pair<int, double>> ef; // efeito, valor já na unidade da conta (fração ou fator)
            std::vector<int> viz;
        };
        struct Arvore
        {
            std::vector<No> nos;
            int entrada[RegCount] = {-1, -1, -1, -1};
            int8_t regiaoDe[256]; // lutador (bloco) -> região
            Arvore() { std::fill(std::begin(regiaoDe), std::end(regiaoDe), int8_t(RegSangue)); }
        };

        // chave do arquivo -> efeito; mult: o valor em % vira fator (1 + v/100); senão vira fração (v/100); flag: fica 1
        struct ChaveEf { const char *nome; int ef; bool mult, flag; const char *texto; };
        const ChaveEf kChavesEf[] = {
            {"dano", EfDano, false, false, "%+g%% de dano causado"}, {"defesa", EfDefesa, false, false, "-%g%% de dano recebido"},
            {"vida", EfVida, false, false, "%+g%% de vida máxima"}, {"roubo", EfRoubo, false, false, "cura %g%% do dano causado"},
            {"regen", EfRegen, false, false, "regenera %g%% da vida por segundo"}, {"xp", EfXp, false, false, "%+g%% de XP para o nível"},
            {"dano_mais", EfDanoMais, true, false, "%+g%% mais dano"}, {"recebido_mais", EfRecebidoMais, true, false, "%+g%% mais dano recebido"},
            {"vida_mais", EfVidaMais, true, false, "%+g%% mais vida máxima"}, {"regen_mais", EfRegenMais, true, false, "%+g%% mais regeneração"},
            {"xp_mais", EfXpMais, true, false, "%+g%% mais XP"}, {"roubo_mais", EfRouboMais, true, false, "%+g%% mais roubo de vida"},
            {"dano_combo", EfDanoCombo, false, false, "%+g%% de dano a partir do 5º acerto do combo"},
            {"dano_especial", EfDanoEspecial, false, false, "%+g%% de dano dos especiais (R1 + botão)"},
            {"golpe_final", EfGolpeFinal, false, false, "%+g%% de dano em inimigo com menos de 20%% de vida"},
            {"sede", EfSede, false, false, "matar um inimigo cura %g%% da vida"},
            {"pele_fechada", EfPeleFechada, false, false, "regeneração %+g%% depois de 5 s sem apanhar"},
            {"muralha", EfMuralha, false, false, "-%g%% de dano dos chefes"},
            {"adrenalina", EfAdrenalina, false, false, "depois de apanhar, %+g%% de dano por 3 s"},
            {"cacador", EfCacador, false, false, "%+g%% de dano em Onis, Tarkatas e demônios"},
            {"ultimo_suspiro", EfUltimoSuspiro, false, true, nullptr}, {"imortal", EfImortal, false, true, nullptr},
            {"sabio", EfSabio, false, true, nullptr}, {"elo_irmaos", EfEloIrmaos, false, true, nullptr},
            {"furia_sem_fim", EfFuriaSemFim, false, true, nullptr}, {"carniceiro", EfCarniceiro, false, true, nullptr},
        };

        bool parseArvore(const std::string &text, Arvore &out, std::string &erro)
        {
            Arvore a;
            std::map<std::string, int> idx;
            std::vector<std::vector<std::string>> ligas;
            std::istringstream in(text);
            int linha = 0;
            char *end = nullptr;
            const auto regiaoDe = [](const std::string &s) { for (int r = 0; r <= RegCentro; ++r) if (s == kRegioes[r]) return r; return -1; };
            for (std::string l; std::getline(in, l);)
            {
                ++linha;
                if (const size_t h = l.find('#'); h != std::string::npos)
                    l.erase(h);
                std::string resto;
                if (const size_t bar = l.find('|'); bar != std::string::npos)
                    resto = l.substr(bar + 1), l.erase(bar);
                std::istringstream ls(l);
                std::vector<std::string> t;
                for (std::string w; ls >> w;)
                    t.push_back(w);
                if (t.empty())
                    continue;
                const auto falha = [&](const std::string &m) { erro = "linha " + std::to_string(linha) + ": " + m; return false; };
                if (t[0] == "no")
                {
                    if (t.size() != 7 || resto.empty())
                        return falha("no <id> <x> <y> <tipo> <região> <efeitos> | <nome>");
                    No n;
                    n.id = t[1];
                    n.x = std::strtof(t[2].c_str(), &end);
                    if (*end) return falha("x inválido");
                    n.y = std::strtof(t[3].c_str(), &end);
                    if (*end) return falha("y inválido");
                    static const char *tipos[] = {"pequeno", "notavel", "chave", "entrada"};
                    int tipo = -1;
                    for (int k = 0; k < 4; ++k) if (t[4] == tipos[k]) tipo = k;
                    if (tipo < 0) return falha("tipo desconhecido: " + t[4]);
                    n.tipo = static_cast<TipoNo>(tipo);
                    const int reg = regiaoDe(t[5]);
                    if (reg < 0) return falha("região desconhecida: " + t[5]);
                    n.regiao = static_cast<int8_t>(reg);
                    std::string textos;
                    if (t[6] != "-")
                    {
                        std::istringstream es(t[6]);
                        for (std::string kv; std::getline(es, kv, ',');)
                        {
                            const size_t eq = kv.find('=');
                            const std::string k = kv.substr(0, eq);
                            const ChaveEf *c = nullptr;
                            for (const ChaveEf &ce : kChavesEf) if (k == ce.nome) c = &ce;
                            if (!c || eq == std::string::npos) return falha("efeito desconhecido: " + kv);
                            const double v = std::strtod(kv.c_str() + eq + 1, &end);
                            if (*end || !std::isfinite(v) || v < -100.0 || v > 1000.0) return falha("valor inválido: " + kv);
                            n.ef.push_back({c->ef, c->flag ? 1.0 : c->mult ? 1.0 + v / 100.0 : v / 100.0});
                            if (c->texto)
                            {
                                char buf[96];
                                std::snprintf(buf, sizeof buf, c->texto, v);
                                textos += (textos.empty() ? "" : "; ") + std::string(buf);
                            }
                        }
                    }
                    const size_t bar2 = resto.find('|');
                    const auto apara = [](std::string s) { s.erase(0, s.find_first_not_of(" \t")); s.erase(s.find_last_not_of(" \t\r") + 1); return s; };
                    n.nome = apara(resto.substr(0, bar2));
                    n.texto = bar2 != std::string::npos ? apara(resto.substr(bar2 + 1)) : textos;
                    if (n.nome.empty()) return falha("nó sem nome");
                    if (!idx.emplace(n.id, static_cast<int>(a.nos.size())).second) return falha("id repetido: " + n.id);
                    a.nos.push_back(std::move(n));
                    if (a.nos.size() > kMaxNos) return falha("mais de 256 nós");
                }
                else if (t[0] == "liga")
                {
                    if (t.size() < 3) return falha("liga <id> <id>...");
                    ligas.push_back(t), ligas.back().push_back(std::to_string(linha));
                }
                else if (t[0] == "entrada")
                {
                    const int reg = t.size() == 3 ? regiaoDe(t[1]) : -1;
                    if (reg < 0 || reg >= RegCount || !idx.count(t[2])) return falha("entrada <região> <id de um nó já definido>");
                    a.entrada[reg] = idx[t[2]];
                }
                else if (t[0] == "lutador")
                {
                    const int reg = t.size() >= 3 ? regiaoDe(t.back()) : -1;
                    if (reg < 0 || reg >= RegCount) return falha("lutador <bloco>... <região>");
                    for (size_t k = 1; k + 1 < t.size(); ++k)
                    {
                        const long b = std::strtol(t[k].c_str(), &end, 10);
                        if (*end || b < 0 || b > 255) return falha("bloco inválido: " + t[k]);
                        a.regiaoDe[b] = static_cast<int8_t>(reg);
                    }
                }
                else
                    return falha("linha desconhecida: " + t[0]);
            }
            for (const auto &l : ligas)
                for (size_t k = 1; k + 2 < l.size(); ++k)
                {
                    if (!idx.count(l[k]) || !idx.count(l[k + 1]))
                    {
                        erro = "linha " + l.back() + ": liga com id desconhecido";
                        return false;
                    }
                    const int p = idx[l[k]], q = idx[l[k + 1]];
                    if (p == q) { erro = "linha " + l.back() + ": nó ligado a ele mesmo"; return false; }
                    if (std::find(a.nos[p].viz.begin(), a.nos[p].viz.end(), q) == a.nos[p].viz.end())
                        a.nos[p].viz.push_back(q), a.nos[q].viz.push_back(p);
                }
            std::vector<bool> visto(a.nos.size(), false);
            std::vector<int> fila;
            for (int r = 0; r < RegCount; ++r)
            {
                if (a.entrada[r] < 0) { erro = std::string("falta a entrada de ") + kRegioes[r]; return false; }
                fila.push_back(a.entrada[r]), visto[a.entrada[r]] = true;
            }
            while (!fila.empty())
            {
                const int n = fila.back();
                fila.pop_back();
                for (int v : a.nos[n].viz)
                    if (!visto[v]) visto[v] = true, fila.push_back(v);
            }
            for (size_t n = 0; n < a.nos.size(); ++n)
                if (!visto[n]) { erro = "nó solto (sem caminho até uma entrada): " + a.nos[n].id; return false; }
            out = std::move(a);
            return true;
        }

        std::filesystem::path pastaDoIni()
        {
            if (const char *ini = std::getenv("MKSM_INI"); ini && *ini)
                return std::filesystem::path(ini).parent_path();
            return ".";
        }
        const Arvore &arvore()
        {
            static const Arvore a = []
            {
                Arvore r;
                std::string erro;
                if (!parseArvore(kArvorePadrao, r, erro))
                    std::fprintf(stderr, "[rpg] árvore padrão inválida (%s)\n", erro.c_str()); // o autoteste pega antes
                std::error_code ec;
                const std::filesystem::path dir = pastaDoIni();
                std::ofstream(dir / "arvore_rpg_padrao.txt", std::ios::trunc) << "# Árvore padrão do RPG. Para mudar, copie para arvore_rpg.txt e edite.\n" << kArvorePadrao;
                if (std::ifstream f(dir / "arvore_rpg.txt"); f)
                {
                    const std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
                    Arvore u;
                    if (parseArvore(text, u, erro))
                        return u;
                    std::fprintf(stderr, "[rpg] arvore_rpg.txt: %s; usando a árvore padrão\n", erro.c_str());
                }
                return r;
            }();
            return a;
        }

        bool pego(const Player &p, int n) { return n >= 0 && n < kMaxNos && (p.nos[n / 8] >> (n % 8) & 1); }
        void marca(Player &p, int n, bool on) { if (on) p.nos[n / 8] |= uint8_t(1u << (n % 8)); else p.nos[n / 8] &= uint8_t(~(1u << (n % 8))); }
        int gastos(const Player &p) { int k = 0; for (uint8_t b : p.nos) k += std::popcount(b); return k; }
        int regiaoDoLutador(int bloco) { return bloco >= 0 && bloco < 256 ? arvore().regiaoDe[bloco] : RegSangue; }
        // O nó de entrada da região do jogador conta como pego (de graça), como o começo de cada classe no Path of Exile.
        bool pegoOuEntrada(const Player &p, int reg, int n) { return pego(p, n) || (reg >= 0 && n == arvore().entrada[reg]); }
        bool alcancavel(const Player &p, int reg, int n)
        {
            const Arvore &a = arvore();
            if (n < 0 || n >= static_cast<int>(a.nos.size()) || pegoOuEntrada(p, reg, n))
                return false;
            for (int v : a.nos[n].viz)
                if (pegoOuEntrada(p, reg, v))
                    return true;
            return false;
        }
        // Todos os nós pegos ligados à entrada por nós pegos (arquivo editado, árvore trocada, outro lutador): senão, a
        // árvore volta inteira para os pontos.
        bool conectada(const Player &p, int reg)
        {
            const Arvore &a = arvore();
            if (reg < 0)
                return true;
            std::vector<bool> visto(a.nos.size(), false);
            std::vector<int> fila{a.entrada[reg]};
            visto[a.entrada[reg]] = true;
            int achados = 0;
            while (!fila.empty())
            {
                const int n = fila.back();
                fila.pop_back();
                for (int v : a.nos[n].viz)
                    if (!visto[v] && pego(p, v))
                        visto[v] = true, ++achados, fila.push_back(v);
            }
            return achados == gastos(p) - (pego(p, a.entrada[reg]) ? 1 : 0);
        }
        Efeitos efeitosDe(const Config &, const Player &p)
        {
            Efeitos e;
            const Arvore &a = arvore();
            for (size_t n = 0; n < a.nos.size(); ++n)
                if (pego(p, static_cast<int>(n)))
                    for (const auto &[ef, v] : a.nos[n].ef)
                        e.v[ef] = ef >= EfDanoMais && ef <= EfRouboMais ? e.v[ef] * v : e.v[ef] + v;
            return e;
        }
