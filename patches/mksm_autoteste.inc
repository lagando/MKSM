// Autoteste do RPG e dos enxertos: incluído no fim do namespace mksm_rpg de mksm_rpg.cpp.
    int noDe(const Arvore &a, const char *id) // índice de um nó pelo id (-1 se não existe)
    {
        for (size_t n = 0; n < a.nos.size(); ++n)
            if (a.nos[n].id == id)
                return static_cast<int>(n);
        return -1;
    }
    bool selfTestArvore(const Config &c)
    {
        Arvore a;
        std::string erro;
        if (!parseArvore(kArvorePadrao, a, erro) || a.nos.size() != 744 || a.regiaoDe[90] != RegFuria || a.regiaoDe[47] != RegPedra)
            return false;
        // arquivos quebrados: recusados com motivo
        const char *ruins[] = {
            "no a 0 0 entrada sangue - | A\nno a 1 1 pequeno sangue dano=4 | B\n",                                   // id repetido
            "no a 0 0 entrada sangue - | A\nno b 1 1 pequeno sangue forca=4 | B\nliga a b\n",                      // efeito desconhecido
            "no a 0 0 entrada sangue - | A\nno b 1 1 pequeno sangue dano=4 | B\nentrada sangue a\n",               // sem as outras entradas
            "no s 0 0 entrada sangue - | S\nno p 0 1 entrada pedra - | P\nno e 0 2 entrada espirito - | E\nno f 0 3 entrada furia - | F\n"
            "no x 9 9 pequeno centro dano=1 | X\nentrada sangue s\nentrada pedra p\nentrada espirito e\nentrada furia f\n", // nó solto
        };
        for (const char *r : ruins)
            if (Arvore x; parseArvore(r, x, erro))
                return false;
        // pegar: só vizinho da entrada (de graça) ou de um nó pego; nó solto derruba a árvore
        const Arvore &g = arvore();
        if (g.nos.size() != a.nos.size()) // arvore_rpg.txt do usuário: os testes de nó abaixo valem só para a padrão
            return true;
        Player p;
        const int t1 = noDe(g, "fut1"), t2 = noDe(g, "fut2"), t3 = noDe(g, "fut3"), longe = noDe(g, "fubbbx");
        if (t1 < 0 || !alcancavel(p, RegFuria, t1) || alcancavel(p, RegFuria, t2) || alcancavel(p, RegFuria, longe) || alcancavel(p, RegSangue, t1))
            return false;
        marca(p, t1, true), marca(p, t2, true), marca(p, t3, true);
        if (gastos(p) != 3 || !conectada(p, RegFuria) || conectada(p, RegSangue))
            return false;
        marca(p, t2, false);
        if (conectada(p, RegFuria)) // t3 ficou solto
            return false;
        marca(p, t2, true);
        const Efeitos e = efeitosDe(c, p); // três nós de +3% de dano
        if (std::fabs(e.v[EfDano] - 0.09) > 1e-9 || std::fabs(danoMult(e) - 1.09) > 1e-9)
            return false;
        Player k; // chave Pele de Pedra: 40% menos dano recebido e 25% menos dano causado (multiplicam)
        marca(k, noDe(g, "pebaax"), true);
        const Efeitos ek = efeitosDe(c, k);
        if (chefeBit(47) != 0 || chefeBit(64) < 0 || chefeBit(15) >= 0 || std::size(kChefes) > 32) // Goro é chefe; Oni não; cabe no bitset
            return false;
        Player boss; // um chefe derrotado dá um ponto a mais, sem nível
        boss.chefes = 0b101;
        if (pontosTotais(c, boss) != 2 * c.pontosPorChefe) // nível 1: só os dois chefes
            return false;
        { // dificuldade: (3 chefes − 1) × 6% + 3 moedas × 4% = 24%; teto de 100%
            Config d = c;
            d.enemyPerBoss = 6, d.enemyFromBoss = 1, d.enemyPerCoin = 4, d.enemyExtraMax = 100, d.bossHealth = 50;
            Player q;
            q.chefes = 0b111;
            if (std::fabs(extraInimigo(d, q, 0x881u) - 24.0) > 1e-9 || std::fabs(extraInimigo(d, Player{}, 0u)) > 1e-9)
                return false;
            q.chefes = 0xFFFFFFFFu;
            if (std::fabs(extraInimigo(d, q, 0xFFFFFFFFu) - 100.0) > 1e-9 || dealtDamage(d, 100, Efeitos{}, 1, 0.0, true) != 51) // 100 / 1,3 / 1,5
                return false;
        }
        Efeitos fur; // Fúria Sem Fim +2% por acerto até +40%; combo do 5º acerto; Adrenalina 3 s; Caçador; especial
        fur.v[EfFuriaSemFim] = 1.0, fur.v[EfDanoCombo] = 0.06, fur.v[EfAdrenalina] = 0.2, fur.v[EfCacador] = 0.25, fur.v[EfDanoEspecial] = 0.06;
        if (std::fabs(bonusCombate(fur, 1, ~0u, false, false) - 1.0) > 1e-9 || std::fabs(bonusCombate(fur, 4, ~0u, false, false) - 1.06) > 1e-9 ||
            std::fabs(bonusCombate(fur, 5, ~0u, false, false) - 1.08 * 1.06) > 1e-9 || std::fabs(bonusCombate(fur, 99, ~0u, false, false) - 1.4 * 1.06) > 1e-9 ||
            std::fabs(bonusCombate(fur, 1, 100u, true, true) - 1.2 * 1.25 * 1.06) > 1e-9 || std::fabs(bonusCombate(fur, 1, 180u, false, false) - 1.0) > 1e-9)
            return false;
        Efeitos sus, fin; // Último Suspiro: 60% mais abaixo de 25% de vida, 20% menos acima de 75%; Golpe Final: inimigo abaixo de 20%
        sus.v[EfUltimoSuspiro] = 1.0, fin.v[EfGolpeFinal] = 0.5;
        if (std::fabs(bonusSituacao(sus, 20, 100, 50, 100) - 1.6) > 1e-9 || std::fabs(bonusSituacao(sus, 90, 100, 50, 100) - 0.8) > 1e-9 ||
            std::fabs(bonusSituacao(sus, 50, 100, 50, 100) - 1.0) > 1e-9 || std::fabs(bonusSituacao(fin, 50, 100, 19, 100) - 1.5) > 1e-9 ||
            std::fabs(bonusSituacao(fin, 50, 100, 20, 100) - 1.0) > 1e-9)
            return false;
        { // cada trecho tem dois caminhos: o notável do meio liga a 2 de onde veio, 4 dos dois ramos e à ponte; anel de fora
            const int meio = noDe(g, "sabx"), anel = noDe(g, "r1a"), ativa = noDe(g, "saaabx");
            if (meio < 0 || g.nos[meio].viz.size() != 7 || anel < 0 || g.nos[anel].viz.size() != 2 || ativa < 0 || g.nos[ativa].ativa != HabFrenesi)
                return false;
            Player h; // habilidade em andamento entra nos efeitos: Pele de Ferro, 70% menos dano recebido
            h.ativaAte[HabPeleFerro] = ~0u;
            if (std::fabs(recebidoMult(efeitosDe(c, h)) - 0.3) > 1e-9 || std::fabs(recebidoMult(efeitosDe(c, Player{})) - 1.0) > 1e-9)
                return false;
        }
        return std::fabs(recebidoMult(ek) - 0.6) < 1e-9 && std::fabs(danoMult(ek) - 0.75) < 1e-9;
    }
    bool selfTest()
    {
        // trigonometria própria (determinística entre Linux e Windows): perto da da biblioteca
        for (float x = -20.0f; x <= 20.0f; x += 0.37f)
            if (std::fabs(senoFixo(x) - std::sin(x)) > 4e-6f || std::fabs(cossenoFixo(x) - std::cos(x)) > 4e-6f)
                return false;
        for (float y = -3.0f; y <= 3.0f; y += 0.25f)
            for (float x = -3.0f; x <= 3.0f; x += 0.25f)
                if (std::fabs(atan2Fixo(y, x) - std::atan2(y, x)) > 2e-5f && !(x == 0.0f && y == 0.0f))
                    return false;
        Config c; // os padrões do plano, independentes do mksm.ini
        c.xpFirst = 300, c.xpStep = 100, c.xpAccel = 50, c.maxLevel = 100, c.enemyDamage = c.enemyHealth = 30, c.enemyPerLevel = 0;
        c.xpExtra[0] = c.xpExtra[1] = c.xpExtra[2] = 0; // a tabela abaixo é a curva base; os acréscimos são conferidos depois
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
                !lerBotao("L2Q", b) || b.bt != 0x80u || b.f8 != kL2 || lerBotao("R3Q", b) || lerBotao("L1Q", b) || lerBotao("TT", b) ||
                lerBotao("", b))
                return false;
            Troca tr[kMaxTrocas];
            bool chave75 = false; // com alguma GOLPE_75_* no ambiente, o padrão da Sonya não vale e o teste dele pula
            for (const char *bn : kBotoes)
                chave75 = chave75 || std::getenv((std::string("GOLPE_75_") + bn).c_str());
            if (!chave75 &&
                (trocasDe(75, tr) != 4u || tr[0].doador != 74 || tr[0].recebe.bt != 0x80u || tr[0].recebe.f8 != 0x10000u ||
                 tr[0].doa.bt != 0x20u || tr[0].doa.f8 != 0u || tr[1].doador != 74 || tr[1].recebe.bt != 0x10u ||
                 tr[1].recebe.f8 != 0x10000u || tr[1].doa.bt != 0x10u || tr[1].doa.f8 != 0u || tr[2].doador != 74 ||
                 tr[2].recebe.bt != 0x20u || tr[2].recebe.f8 != 0x10000u || tr[2].doa.bt != 0x80u || tr[2].doa.f8 != 0u ||
                 tr[3].doador != 74 || tr[3].recebe.bt != 0x80u || tr[3].recebe.f8 != kL2 || tr[3].doa.bt != 0x80u || tr[3].doa.f8 != 0u))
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
        { // frase das estátuas: "\n" escrito vira quebra, acento fica (Latin-1), aspa curva vira reta, até 0xFF bytes
            if (fraseJogo("Ol\xC3\xA1\\nmundo \xC3\x87\xE2\x80\x99!") != "Ol\xE1\nmundo \xC7'!" || fraseJogo(std::string(300, 'a').c_str()).size() != 0xFFu)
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
        Efeitos forte, duro, regen;
        forte.v[EfDano] = 0.2, duro.v[EfDefesa] = 0.95, regen.v[EfRegen] = 0.5;
        return dealtDamage(c, 100, forte, 1) == 92 && dealtDamage(c, 100, Efeitos{}, 1) == 77 && takenDamage(c, 100, Efeitos{}, 1) == 130 &&
            takenDamage(c, 1, duro, 1) == 1 && near(recebidoMult(duro), 0.1) && near(regenPorSegundo(regen), 0.1) && selfTestArvore(c);
    }
