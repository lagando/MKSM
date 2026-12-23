// Enxertos de golpes por jogador (hookFrame, sob g_mutex): item, agarrão, R1/R2 + botão, golpes emprestados, L1 de
// finalizar. Incluído no mksm_rpg.cpp (mesma unidade de compilação, ROTEIRO Q4).
        void enxertaGolpes(uint8_t *rdram, const uint32_t objs[2], bool kungLaoJoga)
        {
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
                        Troca tr[kMaxTrocas];
                        const uint32_t ntr = trocasDe(block, tr);
                        for (uint32_t t = 0; t < ntr; ++t)
                        {
                            const uint32_t dn = tr[t].recebe.f8 == kL2 ? 0u : donorNode(rdram, donorList(rdram, tr[t].doador), tr[t].doa); // L2: hookMatch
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
                    Troca tr[kMaxTrocas];
                    Botao skip[kMaxTrocas];
                    const uint32_t ntr = onlyEmptyNodes(rdram, root) ? trocasDe(block, tr) : 0u;
                    uint32_t dn[kMaxTrocas] = {}, nskip = 0, sig = klOk ? kl : 0u;
                    for (uint32_t t = 0; t < ntr; ++t) // L2 + botão não vira nó: o hookMatch troca o golpe comum na hora
                        if (tr[t].recebe.f8 != kL2 && (dn[t] = donorNode(rdram, donorList(rdram, tr[t].doador), tr[t].doa)))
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
        }
