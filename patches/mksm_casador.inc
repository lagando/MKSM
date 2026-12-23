// Casador de golpes (func_16C968, PLANO_PERSONAGENS.md, último capítulo): o golpe próprio de R2 dos inimigos do mesmo tipo do
// jogador (ownTwin), a barra de fatality dos golpes de quem não é do Versus (giveBarGain) e o hookMatch (golpes emprestados,
// agarrão que espera, trocas GOLPE_*). Incluído no namespace anônimo de mksm_rpg.cpp, no mesmo ponto de antes (ROTEIRO.md Q4).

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
                    Troca tr[kMaxTrocas];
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
                // L2 + quadrado, triângulo ou bola do lutador novo (golpe_l2q/t/o, pedido do usuário, 16/12) ou de uma troca de golpe
                // (GOLPE_<bloco>_L2Q/T/O, quem recebe de fora do Versus; a Sonya tem o quadrado do Jax de fábrica, 23/12): o jogo só tem
                // L2 + X (esquiva) e, com o L2 segurado, o botão casa o golpe comum; vai para a fila o nó do doador no lugar dele.
                if (const uint32_t face = bt & 0xFFFFu; (held & 0x1u) && (face == 0x80u || face == 0x10u || face == 0x20u))
                {
                    const int i = face == 0x80u ? 0 : face == 0x10u ? 1 : 2;
                    const mksm_mods::Lutador *l = g_logico[own] >= 0 ? mksm_mods::lutador(g_logico[own]) : nullptr;
                    const std::string *g = l && !l->golpeL2[i].empty() ? &l->golpeL2[i] : nullptr;
                    int32_t doador = -1;
                    Botao b{};
                    if (g && g->find('_') != std::string::npos && lerBotao(g->c_str() + g->find('_') + 1, b))
                        doador = std::atoi(g->c_str());
                    Troca tr[kMaxTrocas];
                    for (uint32_t t = 0, ntr = !g && foraVersus(blk) ? trocasDe(blk, tr) : 0u; t < ntr; ++t)
                        if (tr[t].recebe.f8 == kL2 && tr[t].recebe.bt == face)
                            doador = tr[t].doador, b = tr[t].doa;
                    if (doador >= 0)
                        if (const uint32_t dn = donorNode(rdram, donorList(rdram, doador), b); dn && dn != node)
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
