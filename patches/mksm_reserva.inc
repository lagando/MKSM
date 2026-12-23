// Reserva e jogadores escondidos (PLANO_PERSONAGENS.md, PLANO_JOGADOR3.md): o Kung Lao da reserva (jogador 3), os doadores
// das trocas de golpe (jogadores 4 e 5), a carga do lutador (hookLoadChar), o pedido de pacote e o registro das animações.
// Incluído no namespace anônimo de mksm_rpg.cpp, no mesmo ponto de antes (ROTEIRO.md Q4): o código compilado não muda.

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
                    Troca tr[kMaxTrocas + 4];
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
            wr32(rdram, kExtraInfo + 0x10u + (idx - 2u) * 4u, rd32(rdram, o + 0x258u)); // tabela de eventos dele (tabEventosDoDono)
            std::memcpy(rdram + o, obj, sizeof obj); std::memcpy(rdram + vaga, slot, sizeof slot);
        }
