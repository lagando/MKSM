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
no est1 0 -250 pequeno espirito regen=0.08 | Respiração
no est2 0 -340 pequeno espirito regen=0.08 | Respiração
no est3 0 -430 pequeno espirito regen=0.08 | Respiração
no estx 0 -520 notavel espirito regen=0.2 | Fôlego
no esa1 -56 -592 pequeno espirito xp=2 | Estudo
no esa2 -126 -658 pequeno espirito xp=2 | Estudo
no esa3 -209 -715 pequeno espirito xp=2 | Estudo
no esax -303 -762 notavel espirito xp=6 | Estudo Profundo
no esaa1 -370 -815 pequeno espirito xp=2 | Estudo
no esaa2 -443 -863 pequeno espirito xp=2 | Estudo
no esaa3 -520 -906 pequeno espirito xp=2 | Estudo
no esaax -603 -944 notavel espirito sabio=1 | Sábio | +1 ponto da árvore a cada 10 níveis
no esaaa1 -667 -992 pequeno espirito xp=2 | Estudo
no esaaa2 -734 -1037 pequeno espirito xp=2 | Estudo
no esaaa3 -803 -1079 pequeno espirito xp=2 | Estudo
no esaaax -874 -1119 chave espirito xp_mais=50,regen_mais=100,vida_mais=-20 | Monge Iluminado | 50% mais XP para o nível e regeneração 2×; 20% menos vida máxima
no esaab1 -619 -1022 pequeno espirito regen=0.08 | Respiração
no esaab2 -632 -1101 pequeno espirito regen=0.08 | Respiração
no esaab3 -642 -1182 pequeno espirito regen=0.08 | Respiração
no esaabx -648 -1264 notavel espirito xp=20 | Erudito
no esab1 -291 -846 pequeno espirito regen=0.08 | Respiração
no esab2 -272 -931 pequeno espirito regen=0.08 | Respiração
no esab3 -245 -1016 pequeno espirito regen=0.08 | Respiração
no esabx -211 -1100 notavel espirito xp=15 | Ladrão de Almas
no esaba1 -253 -1168 pequeno espirito xp=2 | Estudo
no esaba2 -298 -1235 pequeno espirito xp=2 | Estudo
no esaba3 -346 -1300 pequeno espirito xp=2 | Estudo
no esabax -398 -1363 notavel espirito xp=10,sede=3 | Colecionador de Almas
no esabb1 -197 -1179 pequeno espirito regen=0.08 | Respiração
no esabb2 -180 -1257 pequeno espirito regen=0.08 | Respiração
no esabb3 -159 -1336 pequeno espirito regen=0.08 | Respiração
no esabbx -134 -1414 chave espirito xp_mais=40,vida_mais=-15 | Mente Aberta | 40% mais XP para o nível; 15% menos vida máxima
no esb1 56 -592 pequeno espirito regen=0.08 | Respiração
no esb2 126 -658 pequeno espirito regen=0.08 | Respiração
no esb3 209 -715 pequeno espirito regen=0.08 | Respiração
no esbx 303 -762 notavel espirito regen=0.3 | Respiração do Monge
no esba1 291 -846 pequeno espirito xp=2 | Estudo
no esba2 272 -931 pequeno espirito xp=2 | Estudo
no esba3 245 -1016 pequeno espirito xp=2 | Estudo
no esbax 211 -1100 notavel espirito regen=0.4 | Meditação
no esbaa1 197 -1179 pequeno espirito xp=2 | Estudo
no esbaa2 180 -1257 pequeno espirito xp=2 | Estudo
no esbaa3 159 -1336 pequeno espirito xp=2 | Estudo
no esbaax 134 -1414 chave espirito elo_irmaos=1,vida_mais=-10 | Elo de Irmãos | No Ko-op, metade da sua cura vai para o parceiro; 10% menos vida própria
no esbab1 253 -1168 pequeno espirito regen=0.08 | Respiração
no esbab2 298 -1235 pequeno espirito regen=0.08 | Respiração
no esbab3 346 -1300 pequeno espirito regen=0.08 | Respiração
no esbabx 398 -1363 notavel espirito regen=0.6 | Fonte
no esbb1 370 -815 pequeno espirito regen=0.08 | Respiração
no esbb2 443 -863 pequeno espirito regen=0.08 | Respiração
no esbb3 520 -906 pequeno espirito regen=0.08 | Respiração
no esbbx 603 -944 notavel espirito defesa=4,regen=0.2 | Calma
no esbba1 619 -1022 pequeno espirito xp=2 | Estudo
no esbba2 632 -1101 pequeno espirito xp=2 | Estudo
no esbba3 642 -1182 pequeno espirito xp=2 | Estudo
no esbbax 648 -1264 notavel espirito pele_fechada=150,regen=0.2 | Serenidade
no esbbb1 667 -992 pequeno espirito regen=0.08 | Respiração
no esbbb2 734 -1037 pequeno espirito regen=0.08 | Respiração
no esbbb3 803 -1079 pequeno espirito regen=0.08 | Respiração
no esbbbx 874 -1119 chave espirito regen_mais=150,dano_mais=-20 | Ascese | Regeneração 2,5×; 20% menos dano causado
no fu0 160 0 entrada furia - | Entrada: Fúria
entrada furia fu0
no fut1 250 0 pequeno furia dano=3 | Força
no fut2 340 0 pequeno furia dano=3 | Força
no fut3 430 0 pequeno furia dano=3 | Força
no futx 520 0 notavel furia dano=6 | Ímpeto
no fua1 592 -56 pequeno furia dano_combo=4 | Ritmo
no fua2 658 -126 pequeno furia dano_combo=4 | Ritmo
no fua3 715 -209 pequeno furia dano_combo=4 | Ritmo
no fuax 762 -303 notavel furia dano_combo=10 | Ritmo de Batalha
no fuaa1 815 -370 pequeno furia dano_combo=4 | Ritmo
no fuaa2 863 -443 pequeno furia dano_combo=4 | Ritmo
no fuaa3 906 -520 pequeno furia dano_combo=4 | Ritmo
no fuaax 944 -603 notavel furia adrenalina=20 | Adrenalina | Depois de apanhar, +20% de dano por 3 s
no fuaaa1 992 -667 pequeno furia dano_combo=4 | Ritmo
no fuaaa2 1037 -734 pequeno furia dano_combo=4 | Ritmo
no fuaaa3 1079 -803 pequeno furia dano_combo=4 | Ritmo
no fuaaax 1119 -874 chave furia furia_sem_fim=1,recebido_mais=15 | Fúria Sem Fim | Cada acerto do combo +2% de dano (até +40%), zera ao apanhar; 15% mais dano recebido
no fuaab1 1022 -619 pequeno furia dano_especial=4 | Técnica
no fuaab2 1101 -632 pequeno furia dano_especial=4 | Técnica
no fuaab3 1182 -642 pequeno furia dano_especial=4 | Técnica
no fuaabx 1264 -648 notavel furia adrenalina=30,dano=5 | Frenesi
no fuab1 846 -291 pequeno furia dano_especial=4 | Técnica
no fuab2 931 -272 pequeno furia dano_especial=4 | Técnica
no fuab3 1016 -245 pequeno furia dano_especial=4 | Técnica
no fuabx 1100 -211 notavel furia dano_combo=12 | Encadear
no fuaba1 1168 -253 pequeno furia dano_combo=4 | Ritmo
no fuaba2 1235 -298 pequeno furia dano_combo=4 | Ritmo
no fuaba3 1300 -346 pequeno furia dano_combo=4 | Ritmo
no fuabax 1363 -398 notavel furia dano_combo=20 | Avalanche
no fuabb1 1179 -197 pequeno furia dano_especial=4 | Técnica
no fuabb2 1257 -180 pequeno furia dano_especial=4 | Técnica
no fuabb3 1336 -159 pequeno furia dano_especial=4 | Técnica
no fuabbx 1414 -134 chave furia dano_mais=25,recebido_mais=25 | Berserker | 25% mais dano causado; 25% mais dano recebido
no fub1 592 56 pequeno furia dano_especial=4 | Técnica
no fub2 658 126 pequeno furia dano_especial=4 | Técnica
no fub3 715 209 pequeno furia dano_especial=4 | Técnica
no fubx 762 303 notavel furia dano_especial=10 | Técnica Apurada
no fuba1 846 291 pequeno furia dano_combo=4 | Ritmo
no fuba2 931 272 pequeno furia dano_combo=4 | Ritmo
no fuba3 1016 245 pequeno furia dano_combo=4 | Ritmo
no fubax 1100 211 notavel furia cacador=25 | Caçador de Demônios | +25% de dano em Onis, Tarkatas e demônios
no fubaa1 1179 197 pequeno furia dano_combo=4 | Ritmo
no fubaa2 1257 180 pequeno furia dano_combo=4 | Ritmo
no fubaa3 1336 159 pequeno furia dano_combo=4 | Ritmo
no fubaax 1414 134 chave furia carniceiro=1,roubo_mais=-100 | Carniceiro | A barra de fatality enche 2× e a fatality cura 30%; sem roubo de vida
no fubab1 1168 253 pequeno furia dano_especial=4 | Técnica
no fubab2 1235 298 pequeno furia dano_especial=4 | Técnica
no fubab3 1300 346 pequeno furia dano_especial=4 | Técnica
no fubabx 1363 398 notavel furia cacador=35 | Exorcista
no fubb1 815 370 pequeno furia dano_especial=4 | Técnica
no fubb2 863 443 pequeno furia dano_especial=4 | Técnica
no fubb3 906 520 pequeno furia dano_especial=4 | Técnica
no fubbx 944 603 notavel furia dano_especial=15 | Mestre dos Especiais
no fubba1 1022 619 pequeno furia dano_combo=4 | Ritmo
no fubba2 1101 632 pequeno furia dano_combo=4 | Ritmo
no fubba3 1182 642 pequeno furia dano_combo=4 | Ritmo
no fubbax 1264 648 notavel furia dano_especial=25 | Grão-Mestre
no fubbb1 992 667 pequeno furia dano_especial=4 | Técnica
no fubbb2 1037 734 pequeno furia dano_especial=4 | Técnica
no fubbb3 1079 803 pequeno furia dano_especial=4 | Técnica
no fubbbx 1119 874 chave furia dano_especial=50,dano_combo=-20 | Arte Perfeita | +50% de dano dos especiais; -20% de dano de combo
no pe0 0 160 entrada pedra - | Entrada: Pedra
entrada pedra pe0
no pet1 0 250 pequeno pedra vida=4 | Vigor
no pet2 0 340 pequeno pedra vida=4 | Vigor
no pet3 0 430 pequeno pedra vida=4 | Vigor
no petx 0 520 notavel pedra vida=8,defesa=3 | Rocha
no pea1 56 592 pequeno pedra vida=4 | Vigor
no pea2 126 658 pequeno pedra vida=4 | Vigor
no pea3 209 715 pequeno pedra vida=4 | Vigor
no peax 303 762 notavel pedra muralha=50 | Muralha | 50% menos dano dos chefes
no peaa1 370 815 pequeno pedra vida=4 | Vigor
no peaa2 443 863 pequeno pedra vida=4 | Vigor
no peaa3 520 906 pequeno pedra vida=4 | Vigor
no peaax 603 944 notavel pedra vida=10 | Bastião
no peaaa1 667 992 pequeno pedra vida=4 | Vigor
no peaaa2 734 1037 pequeno pedra vida=4 | Vigor
no peaaa3 803 1079 pequeno pedra vida=4 | Vigor
no peaaax 874 1119 chave pedra imortal=1 | Imortal | Um golpe que mataria deixa com 1 de vida; volta a cada sala
no peaab1 619 1022 pequeno pedra defesa=2 | Couraça
no peaab2 632 1101 pequeno pedra defesa=2 | Couraça
no peaab3 642 1182 pequeno pedra defesa=2 | Couraça
no peaabx 648 1264 notavel pedra vida=15 | Montanha
no peab1 291 846 pequeno pedra defesa=2 | Couraça
no peab2 272 931 pequeno pedra defesa=2 | Couraça
no peab3 245 1016 pequeno pedra defesa=2 | Couraça
no peabx 211 1100 notavel pedra regen=0.3,pele_fechada=200 | Pele Fechada | Regenera 0,3% da vida por segundo; +200% depois de 5 s sem apanhar
no peaba1 253 1168 pequeno pedra vida=4 | Vigor
no peaba2 298 1235 pequeno pedra vida=4 | Vigor
no peaba3 346 1300 pequeno pedra vida=4 | Vigor
no peabax 398 1363 notavel pedra regen=0.3,vida=6 | Pedra Viva
no peabb1 197 1179 pequeno pedra defesa=2 | Couraça
no peabb2 180 1257 pequeno pedra defesa=2 | Couraça
no peabb3 159 1336 pequeno pedra defesa=2 | Couraça
no peabbx 134 1414 chave pedra vida_mais=30,dano_mais=-15 | Coração de Pedra | 30% mais vida máxima; 15% menos dano causado
no peb1 -56 592 pequeno pedra defesa=2 | Couraça
no peb2 -126 658 pequeno pedra defesa=2 | Couraça
no peb3 -209 715 pequeno pedra defesa=2 | Couraça
no pebx -303 762 notavel pedra defesa=6 | Couraça Grossa
no peba1 -291 846 pequeno pedra vida=4 | Vigor
no peba2 -272 931 pequeno pedra vida=4 | Vigor
no peba3 -245 1016 pequeno pedra vida=4 | Vigor
no pebax -211 1100 notavel pedra defesa=8 | Escudo de Ferro
no pebaa1 -197 1179 pequeno pedra vida=4 | Vigor
no pebaa2 -180 1257 pequeno pedra vida=4 | Vigor
no pebaa3 -159 1336 pequeno pedra vida=4 | Vigor
no pebaax -134 1414 chave pedra recebido_mais=-40,dano_mais=-25 | Pele de Pedra | 40% menos dano recebido; 25% menos dano causado
no pebab1 -253 1168 pequeno pedra defesa=2 | Couraça
no pebab2 -298 1235 pequeno pedra defesa=2 | Couraça
no pebab3 -346 1300 pequeno pedra defesa=2 | Couraça
no pebabx -398 1363 notavel pedra defesa=10 | Inabalável
no pebb1 -370 815 pequeno pedra defesa=2 | Couraça
no pebb2 -443 863 pequeno pedra defesa=2 | Couraça
no pebb3 -520 906 pequeno pedra defesa=2 | Couraça
no pebbx -603 944 notavel pedra vida=8,regen=0.1 | Raízes
no pebba1 -619 1022 pequeno pedra vida=4 | Vigor
no pebba2 -632 1101 pequeno pedra vida=4 | Vigor
no pebba3 -642 1182 pequeno pedra vida=4 | Vigor
no pebbax -648 1264 notavel pedra muralha=25,defesa=4 | Guardião
no pebbb1 -667 992 pequeno pedra defesa=2 | Couraça
no pebbb2 -734 1037 pequeno pedra defesa=2 | Couraça
no pebbb3 -803 1079 pequeno pedra defesa=2 | Couraça
no pebbbx -874 1119 chave pedra recebido_mais=-25,regen_mais=-50 | Fortaleza | 25% menos dano recebido; regeneração pela metade
no sa0 -160 0 entrada sangue - | Entrada: Sangue
entrada sangue sa0
no sat1 -250 0 pequeno sangue dano=3 | Força
no sat2 -340 0 pequeno sangue dano=3 | Força
no sat3 -430 0 pequeno sangue dano=3 | Força
no satx -520 0 notavel sangue dano=8 | Sede de Sangue
no saa1 -592 56 pequeno sangue dano=3 | Força
no saa2 -658 126 pequeno sangue dano=3 | Força
no saa3 -715 209 pequeno sangue dano=3 | Força
no saax -762 303 notavel sangue dano=6,golpe_final=20 | Lâmina Rubra
no saaa1 -815 370 pequeno sangue dano=3 | Força
no saaa2 -863 443 pequeno sangue dano=3 | Força
no saaa3 -906 520 pequeno sangue dano=3 | Força
no saaax -944 603 notavel sangue golpe_final=40 | Carrasco
no saaaa1 -992 667 pequeno sangue dano=3 | Força
no saaaa2 -1037 734 pequeno sangue dano=3 | Força
no saaaa3 -1079 803 pequeno sangue dano=3 | Força
no saaaax -1119 874 chave sangue ultimo_suspiro=1 | Último Suspiro | Abaixo de 25% de vida, 60% mais dano; acima de 75%, 20% menos dano
no saaab1 -1022 619 pequeno sangue roubo=0.3 | Sanguessuga
no saaab2 -1101 632 pequeno sangue roubo=0.3 | Sanguessuga
no saaab3 -1182 642 pequeno sangue roubo=0.3 | Sanguessuga
no saaabx -1264 648 notavel sangue golpe_final=60,dano=5 | Execução
no saab1 -846 291 pequeno sangue roubo=0.3 | Sanguessuga
no saab2 -931 272 pequeno sangue roubo=0.3 | Sanguessuga
no saab3 -1016 245 pequeno sangue roubo=0.3 | Sanguessuga
no saabx -1100 211 notavel sangue dano=10 | Fúria Vermelha
no saaba1 -1168 253 pequeno sangue dano=3 | Força
no saaba2 -1235 298 pequeno sangue dano=3 | Força
no saaba3 -1300 346 pequeno sangue dano=3 | Força
no saabax -1363 398 notavel sangue dano=15 | Massacre
no saabb1 -1179 197 pequeno sangue roubo=0.3 | Sanguessuga
no saabb2 -1257 180 pequeno sangue roubo=0.3 | Sanguessuga
no saabb3 -1336 159 pequeno sangue roubo=0.3 | Sanguessuga
no saabbx -1414 134 chave sangue dano_mais=30,recebido_mais=20 | Fio da Navalha | 30% mais dano causado; 20% mais dano recebido
no sab1 -592 -56 pequeno sangue roubo=0.3 | Sanguessuga
no sab2 -658 -126 pequeno sangue roubo=0.3 | Sanguessuga
no sab3 -715 -209 pequeno sangue roubo=0.3 | Sanguessuga
no sabx -762 -303 notavel sangue roubo=1.5 | Veias Abertas
no saba1 -846 -291 pequeno sangue dano=3 | Força
no saba2 -931 -272 pequeno sangue dano=3 | Força
no saba3 -1016 -245 pequeno sangue dano=3 | Força
no sabax -1100 -211 notavel sangue roubo=2 | Vampiro
no sabaa1 -1179 -197 pequeno sangue dano=3 | Força
no sabaa2 -1257 -180 pequeno sangue dano=3 | Força
no sabaa3 -1336 -159 pequeno sangue dano=3 | Força
no sabaax -1414 -134 chave sangue roubo_mais=200,regen_mais=-100 | Pacto de Sangue | Roubo de vida 3×; a regeneração não funciona
no sabab1 -1168 -253 pequeno sangue roubo=0.3 | Sanguessuga
no sabab2 -1235 -298 pequeno sangue roubo=0.3 | Sanguessuga
no sabab3 -1300 -346 pequeno sangue roubo=0.3 | Sanguessuga
no sababx -1363 -398 notavel sangue roubo=3 | Sanguessuga Maior
no sabb1 -815 -370 pequeno sangue roubo=0.3 | Sanguessuga
no sabb2 -863 -443 pequeno sangue roubo=0.3 | Sanguessuga
no sabb3 -906 -520 pequeno sangue roubo=0.3 | Sanguessuga
no sabbx -944 -603 notavel sangue sede=4 | Banquete
no sabba1 -1022 -619 pequeno sangue dano=3 | Força
no sabba2 -1101 -632 pequeno sangue dano=3 | Força
no sabba3 -1182 -642 pequeno sangue dano=3 | Força
no sabbax -1264 -648 notavel sangue sede=8 | Festim
no sabbb1 -992 -667 pequeno sangue roubo=0.3 | Sanguessuga
no sabbb2 -1037 -734 pequeno sangue roubo=0.3 | Sanguessuga
no sabbb3 -1079 -803 pequeno sangue roubo=0.3 | Sanguessuga
no sabbbx -1119 -874 chave sangue roubo_mais=60,vida_mais=-15 | Sede Eterna | 60% mais roubo de vida; 15% menos vida máxima
no c1 163 -163 pequeno centro vida=3 | Caminho
no c2 163 163 pequeno centro vida=3 | Caminho
no c3 -163 163 pequeno centro vida=3 | Caminho
no c4 -163 -163 pequeno centro vida=3 | Caminho
liga es0 est1
liga est1 est2
liga est2 est3
liga est3 estx
liga estx esa1
liga esa1 esa2
liga esa2 esa3
liga esa3 esax
liga esax esaa1
liga esaa1 esaa2
liga esaa2 esaa3
liga esaa3 esaax
liga esaax esaaa1
liga esaaa1 esaaa2
liga esaaa2 esaaa3
liga esaaa3 esaaax
liga esaax esaab1
liga esaab1 esaab2
liga esaab2 esaab3
liga esaab3 esaabx
liga esax esab1
liga esab1 esab2
liga esab2 esab3
liga esab3 esabx
liga esabx esaba1
liga esaba1 esaba2
liga esaba2 esaba3
liga esaba3 esabax
liga esabx esabb1
liga esabb1 esabb2
liga esabb2 esabb3
liga esabb3 esabbx
liga estx esb1
liga esb1 esb2
liga esb2 esb3
liga esb3 esbx
liga esbx esba1
liga esba1 esba2
liga esba2 esba3
liga esba3 esbax
liga esbax esbaa1
liga esbaa1 esbaa2
liga esbaa2 esbaa3
liga esbaa3 esbaax
liga esbax esbab1
liga esbab1 esbab2
liga esbab2 esbab3
liga esbab3 esbabx
liga esbx esbb1
liga esbb1 esbb2
liga esbb2 esbb3
liga esbb3 esbbx
liga esbbx esbba1
liga esbba1 esbba2
liga esbba2 esbba3
liga esbba3 esbbax
liga esbbx esbbb1
liga esbbb1 esbbb2
liga esbbb2 esbbb3
liga esbbb3 esbbbx
liga fu0 fut1
liga fut1 fut2
liga fut2 fut3
liga fut3 futx
liga futx fua1
liga fua1 fua2
liga fua2 fua3
liga fua3 fuax
liga fuax fuaa1
liga fuaa1 fuaa2
liga fuaa2 fuaa3
liga fuaa3 fuaax
liga fuaax fuaaa1
liga fuaaa1 fuaaa2
liga fuaaa2 fuaaa3
liga fuaaa3 fuaaax
liga fuaax fuaab1
liga fuaab1 fuaab2
liga fuaab2 fuaab3
liga fuaab3 fuaabx
liga fuax fuab1
liga fuab1 fuab2
liga fuab2 fuab3
liga fuab3 fuabx
liga fuabx fuaba1
liga fuaba1 fuaba2
liga fuaba2 fuaba3
liga fuaba3 fuabax
liga fuabx fuabb1
liga fuabb1 fuabb2
liga fuabb2 fuabb3
liga fuabb3 fuabbx
liga futx fub1
liga fub1 fub2
liga fub2 fub3
liga fub3 fubx
liga fubx fuba1
liga fuba1 fuba2
liga fuba2 fuba3
liga fuba3 fubax
liga fubax fubaa1
liga fubaa1 fubaa2
liga fubaa2 fubaa3
liga fubaa3 fubaax
liga fubax fubab1
liga fubab1 fubab2
liga fubab2 fubab3
liga fubab3 fubabx
liga fubx fubb1
liga fubb1 fubb2
liga fubb2 fubb3
liga fubb3 fubbx
liga fubbx fubba1
liga fubba1 fubba2
liga fubba2 fubba3
liga fubba3 fubbax
liga fubbx fubbb1
liga fubbb1 fubbb2
liga fubbb2 fubbb3
liga fubbb3 fubbbx
liga pe0 pet1
liga pet1 pet2
liga pet2 pet3
liga pet3 petx
liga petx pea1
liga pea1 pea2
liga pea2 pea3
liga pea3 peax
liga peax peaa1
liga peaa1 peaa2
liga peaa2 peaa3
liga peaa3 peaax
liga peaax peaaa1
liga peaaa1 peaaa2
liga peaaa2 peaaa3
liga peaaa3 peaaax
liga peaax peaab1
liga peaab1 peaab2
liga peaab2 peaab3
liga peaab3 peaabx
liga peax peab1
liga peab1 peab2
liga peab2 peab3
liga peab3 peabx
liga peabx peaba1
liga peaba1 peaba2
liga peaba2 peaba3
liga peaba3 peabax
liga peabx peabb1
liga peabb1 peabb2
liga peabb2 peabb3
liga peabb3 peabbx
liga petx peb1
liga peb1 peb2
liga peb2 peb3
liga peb3 pebx
liga pebx peba1
liga peba1 peba2
liga peba2 peba3
liga peba3 pebax
liga pebax pebaa1
liga pebaa1 pebaa2
liga pebaa2 pebaa3
liga pebaa3 pebaax
liga pebax pebab1
liga pebab1 pebab2
liga pebab2 pebab3
liga pebab3 pebabx
liga pebx pebb1
liga pebb1 pebb2
liga pebb2 pebb3
liga pebb3 pebbx
liga pebbx pebba1
liga pebba1 pebba2
liga pebba2 pebba3
liga pebba3 pebbax
liga pebbx pebbb1
liga pebbb1 pebbb2
liga pebbb2 pebbb3
liga pebbb3 pebbbx
liga sa0 sat1
liga sat1 sat2
liga sat2 sat3
liga sat3 satx
liga satx saa1
liga saa1 saa2
liga saa2 saa3
liga saa3 saax
liga saax saaa1
liga saaa1 saaa2
liga saaa2 saaa3
liga saaa3 saaax
liga saaax saaaa1
liga saaaa1 saaaa2
liga saaaa2 saaaa3
liga saaaa3 saaaax
liga saaax saaab1
liga saaab1 saaab2
liga saaab2 saaab3
liga saaab3 saaabx
liga saax saab1
liga saab1 saab2
liga saab2 saab3
liga saab3 saabx
liga saabx saaba1
liga saaba1 saaba2
liga saaba2 saaba3
liga saaba3 saabax
liga saabx saabb1
liga saabb1 saabb2
liga saabb2 saabb3
liga saabb3 saabbx
liga satx sab1
liga sab1 sab2
liga sab2 sab3
liga sab3 sabx
liga sabx saba1
liga saba1 saba2
liga saba2 saba3
liga saba3 sabax
liga sabax sabaa1
liga sabaa1 sabaa2
liga sabaa2 sabaa3
liga sabaa3 sabaax
liga sabax sabab1
liga sabab1 sabab2
liga sabab2 sabab3
liga sabab3 sababx
liga sabx sabb1
liga sabb1 sabb2
liga sabb2 sabb3
liga sabb3 sabbx
liga sabbx sabba1
liga sabba1 sabba2
liga sabba2 sabba3
liga sabba3 sabbax
liga sabbx sabbb1
liga sabbb1 sabbb2
liga sabbb2 sabbb3
liga sabbb3 sabbbx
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
                    if (a.nos.size() > kMaxNos) return falha("mais de " + std::to_string(kMaxNos) + " nós");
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
