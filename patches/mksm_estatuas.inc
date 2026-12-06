// Estátuas da Warrior Shrine: incluído dentro do namespace anônimo de mksm_rpg.cpp (mesma unidade de compilação).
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
        // Johnny Cage, Jax e Sub-Zero, a da Sonya três Jax e a do Goro um Shokan (o 31, guerreiro cortado da raça do Goro; pedidos do
        // usuário: o Goro não cabe, abaixo, e o Kintaro 58 aparece e trava o jogo, medido em 03/12). O estado fica na RAM em 0xDD800
        // ("MKS2", sobrevive ao save state): +4 estátua pendente (índice + 1), +8 espera, +0xC estátua com chefes em campo,
        // +0x10 definição 15 guardada (1), +0x14 quadros sem chefe, +0x18 última sala, +0x20 roteiro achado (só na Warrior Shrine),
        // +0x24 valores da ação "(a)_d_ermac" (o roteiro liga esse gatilho, o 3, antes do callspawn 15; sem ele a definição não traz
        // ninguém: medido em 03/12), +0x30 ação falsa para o activatetrigger, +0x40 valores das 12 ações, +0x80 cópia dos valores do
        // gatilho 3, +0xA0 contadores (um byte por estátua), +0xA8 entrada da tabela de textos trocada e +0xAC o ponteiro original,
        // +0xB0 vagas de modelo trocadas (um bit por vaga) e +0xB4 o lutador original de cada vaga,
        // +0x98 o +0xAB8 da definição 15, +0x100 cópia dos primeiros 0x2E8 bytes dela (cabeçalho e 6 pontos), +0x400 a frase.
        constexpr uint32_t kEst = 0xDD800u, kEstMagic = 0x32534B4Du, kDef15 = 0x6FB570u + 15u * 0xAC0u;
        struct Estatua { uint32_t texto; int32_t chefes[6]; const char *chave, *frase; };
        constexpr Estatua kEstatuas[] = {
            {0x76u, {64, 64, 64}, "FRASE_LIU", "The statue's eyes burn red...\nLagando sends three Shao Kahns\nto defend the shrine!"},
            {0x77u, {31}, "FRASE_GORO", "The ground trembles...\nLagando sends a Shokan warrior\nto defend the shrine!"},
            {0x78u, {2, 2, 2, 28, 28, 28}, "FRASE_KANO", "A blade flashes in the dark...\nLagando sends Banshees and\nTarkatas to defend the shrine!"},
            {0x79u, {71, 86}, "FRASE_CAGE", "The statue cracks a smile...\nLagando sends Johnny Cage\nand his stone double!"},
            {0x75u, {71, 74, 69}, "FRASE_RAIDEN", "Thunder roars over the shrine!\nRaiden and Lagando send\nEarthrealm warriors for you!"},
            {0x74u, {74, 74, 74}, "FRASE_SONYA", "Metal fists pound the stone...\nLagando sends three Jax\nto defend the shrine!"}};
        static_assert(std::size(kEstatuas) <= 8u, "um contador por estátua em +0xA0");
        constexpr const char *kEstatuaGatilhos[] = {"(d)_d_statliu", "(d)_d_statgoro", "(d)_d_statkano", "(d)_d_statcage", "(d)_d_statraid",
                                                     "(d)_d_statsony", "(d)_d_liur2",   "(d)_d_goror2",   "(d)_d_kanor2",   "(d)_d_cager2",
                                                     "(d)_d_raidr2",   "(d)_d_sonyr2"};
        bool g_spawnEstatua = false, g_religarEstatuas = false, g_desligaEstatua = false;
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
            if (const uint32_t e = rd32(rdram, kEst + 0xA8u); e && rd32(rdram, e) == kEst + 0x400u)
                wr32(rdram, e, rd32(rdram, kEst + 0xACu));
            wr32(rdram, kEst + 0xA8u, 0u);
        }
        void restauraDef15(uint8_t *rdram)
        {
            if (rd32(rdram, kEst + 0x10u) == 1u)
                std::memcpy(rdram + kDef15, rdram + kEst + 0x100u, 0x2E8u), wr32(rdram, kDef15 + 0xAB8u, rd32(rdram, kEst + 0x98u));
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
                std::memcpy(rdram + kEst + 0x100u, rdram + kDef15, 0x2E8u); // cabeçalho e 6 pontos
                wr32(rdram, kEst + 0x98u, rd32(rdram, kDef15 + 0xAB8u)), wr32(rdram, kEst + 0x10u, 1u);
            }
            const uint32_t vagasA = rd32(rdram, 0x64E958u + 0x24u);
            // Os chefes nascem em volta do jogador (na frente da estátua com que ele falou), não no ponto do Ermac: aquele fica no
            // tablado da estátua dele, do outro lado da sala, e os grandes (Shokan) não desciam de lá (medido em 03/12).
            float pos[3];
            std::memcpy(pos, rdram + 0x5E3780u + 0x33C0u + 0x80u, sizeof pos);
            const bool perto = std::isfinite(pos[0]) && std::isfinite(pos[1]) && std::isfinite(pos[2]);
            const int32_t dx[] = {300, -300, 0, 450, -450, 0}, dz[] = {0, 0, -300, -300, -300, -550};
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
                std::memset(rdram + kEst, 0, 0x500), wr32(rdram, kEst, kEstMagic);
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
                if (ausente == 60u) // 1 s sem chefe: desliga o gatilho 3, que deixava a câmera de luta presa depois da vitória
                    g_desligaEstatua = true;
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
                            std::memset(rdram + kEst + 0x400u, 0, 0x100u);
                            std::memcpy(rdram + kEst + 0x400u, frase.data(), frase.size());
                            wr32(rdram, kEst + 0xA8u, ent), wr32(rdram, kEst + 0xACu, rd32(rdram, ent)), wr32(rdram, ent, kEst + 0x400u);
                        }
                        break;
                    }
            }
            g_origMsg(rdram, ctx, runtime);
        }
