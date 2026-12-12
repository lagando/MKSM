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
// e as chaves ultimo_suspiro, imortal, sabio, elo_irmaos, furia_sem_fim, carniceiro (=1); ativa=<n> libera a habilidade
// ativa n (1 a 8, kHabilidades em mksm_rpg.cpp), usada com L3 ou R3.

        const char *const kArvorePadrao = R"ARV(
no es0 0 -160 entrada espirito - | Entrada: Espírito
entrada espirito es0
no est1 0 -240 pequeno espirito regen=0.08 | Respiração
no est2 0 -320 pequeno espirito regen=0.08 | Respiração
no est3 0 -400 pequeno espirito regen=0.08 | Respiração
no est4 0 -480 pequeno espirito regen=0.08 | Respiração
no est5 0 -560 pequeno espirito regen=0.08 | Respiração
no estx 0 -640 notavel espirito regen=0.2 | Fôlego
no esa1 -45 -709 pequeno espirito xp=2 | Estudo
no esa2 -98 -774 pequeno espirito xp=2 | Estudo
no esa3 -160 -835 pequeno espirito xp=2 | Estudo
no esa4 -230 -891 pequeno espirito xp=2 | Estudo
no esa5 -307 -941 pequeno espirito xp=2 | Estudo
no esax -392 -985 notavel espirito xp=6 | Estudo Profundo
no esaa1 -451 -1036 pequeno espirito xp=2 | Estudo
no esaa2 -513 -1085 pequeno espirito xp=2 | Estudo
no esaa3 -579 -1130 pequeno espirito xp=2 | Estudo
no esaa4 -649 -1173 pequeno espirito xp=2 | Estudo
no esaa5 -721 -1212 pequeno espirito xp=2 | Estudo
no esaax -797 -1247 notavel espirito sabio=1 | Sábio | +1 ponto da árvore a cada 10 níveis
no esaaa1 -855 -1293 pequeno espirito xp=2 | Estudo
no esaaa2 -915 -1337 pequeno espirito xp=2 | Estudo
no esaaa3 -976 -1380 pequeno espirito xp=2 | Estudo
no esaaa4 -1039 -1420 pequeno espirito xp=2 | Estudo
no esaaa5 -1104 -1460 pequeno espirito xp=2 | Estudo
no esaaax -1170 -1497 chave espirito xp_mais=50,regen_mais=100,vida_mais=-20 | Monge Iluminado | 50% mais XP para o nível e regeneração 2×; 20% menos vida máxima
no esaab1 -814 -1319 pequeno espirito regen=0.08 | Respiração
no esaab2 -829 -1392 pequeno espirito regen=0.08 | Respiração
no esaab3 -841 -1466 pequeno espirito regen=0.08 | Respiração
no esaab4 -852 -1540 pequeno espirito regen=0.08 | Respiração
no esaab5 -860 -1615 pequeno espirito regen=0.08 | Respiração
no esaabx -867 -1691 notavel espirito ativa=5 | Meditação | Ativa (L3/R3): 8 s regenerando 3% da vida por segundo; recarga 50 s
no esab1 -385 -1062 pequeno espirito regen=0.08 | Respiração
no esab2 -373 -1141 pequeno espirito regen=0.08 | Respiração
no esab3 -356 -1219 pequeno espirito regen=0.08 | Respiração
no esab4 -335 -1297 pequeno espirito regen=0.08 | Respiração
no esab5 -309 -1376 pequeno espirito regen=0.08 | Respiração
no esabx -279 -1454 notavel espirito xp=15 | Ladrão de Almas
no esaba1 -316 -1517 pequeno espirito xp=2 | Estudo
no esaba2 -355 -1581 pequeno espirito xp=2 | Estudo
no esaba3 -397 -1643 pequeno espirito xp=2 | Estudo
no esaba4 -440 -1704 pequeno espirito xp=2 | Estudo
no esaba5 -485 -1764 pequeno espirito xp=2 | Estudo
no esabax -533 -1824 notavel espirito xp=10,sede=3 | Colecionador de Almas
no esabb1 -268 -1527 pequeno espirito regen=0.08 | Respiração
no esabb2 -255 -1600 pequeno espirito regen=0.08 | Respiração
no esabb3 -239 -1673 pequeno espirito regen=0.08 | Respiração
no esabb4 -222 -1746 pequeno espirito regen=0.08 | Respiração
no esabb5 -202 -1819 pequeno espirito regen=0.08 | Respiração
no esabbx -180 -1891 chave espirito xp_mais=40,vida_mais=-15 | Mente Aberta | 40% mais XP para o nível; 15% menos vida máxima
no esb1 45 -709 pequeno espirito regen=0.08 | Respiração
no esb2 98 -774 pequeno espirito regen=0.08 | Respiração
no esb3 160 -835 pequeno espirito regen=0.08 | Respiração
no esb4 230 -891 pequeno espirito regen=0.08 | Respiração
no esb5 307 -941 pequeno espirito regen=0.08 | Respiração
no esbx 392 -985 notavel espirito regen=0.3 | Respiração do Monge
no esba1 385 -1062 pequeno espirito xp=2 | Estudo
no esba2 373 -1141 pequeno espirito xp=2 | Estudo
no esba3 356 -1219 pequeno espirito xp=2 | Estudo
no esba4 335 -1297 pequeno espirito xp=2 | Estudo
no esba5 309 -1376 pequeno espirito xp=2 | Estudo
no esbax 279 -1454 notavel espirito regen=0.4 | Contemplação
no esbaa1 268 -1527 pequeno espirito xp=2 | Estudo
no esbaa2 255 -1600 pequeno espirito xp=2 | Estudo
no esbaa3 239 -1673 pequeno espirito xp=2 | Estudo
no esbaa4 222 -1746 pequeno espirito xp=2 | Estudo
no esbaa5 202 -1819 pequeno espirito xp=2 | Estudo
no esbaax 180 -1891 chave espirito elo_irmaos=1,vida_mais=-10 | Elo de Irmãos | No Ko-op, metade da sua cura vai para o parceiro; 10% menos vida própria
no esbab1 316 -1517 pequeno espirito regen=0.08 | Respiração
no esbab2 355 -1581 pequeno espirito regen=0.08 | Respiração
no esbab3 397 -1643 pequeno espirito regen=0.08 | Respiração
no esbab4 440 -1704 pequeno espirito regen=0.08 | Respiração
no esbab5 485 -1764 pequeno espirito regen=0.08 | Respiração
no esbabx 533 -1824 notavel espirito regen=0.6 | Fonte
no esbb1 451 -1036 pequeno espirito regen=0.08 | Respiração
no esbb2 513 -1085 pequeno espirito regen=0.08 | Respiração
no esbb3 579 -1130 pequeno espirito regen=0.08 | Respiração
no esbb4 649 -1173 pequeno espirito regen=0.08 | Respiração
no esbb5 721 -1212 pequeno espirito regen=0.08 | Respiração
no esbbx 797 -1247 notavel espirito defesa=4,regen=0.2 | Calma
no esbba1 814 -1319 pequeno espirito xp=2 | Estudo
no esbba2 829 -1392 pequeno espirito xp=2 | Estudo
no esbba3 841 -1466 pequeno espirito xp=2 | Estudo
no esbba4 852 -1540 pequeno espirito xp=2 | Estudo
no esbba5 860 -1615 pequeno espirito xp=2 | Estudo
no esbbax 867 -1691 notavel espirito ativa=6 | Exibir-se | Ativa (L3/R3): o dobro de XP por 15 s; recarga 60 s
no esbbb1 855 -1293 pequeno espirito regen=0.08 | Respiração
no esbbb2 915 -1337 pequeno espirito regen=0.08 | Respiração
no esbbb3 976 -1380 pequeno espirito regen=0.08 | Respiração
no esbbb4 1039 -1420 pequeno espirito regen=0.08 | Respiração
no esbbb5 1104 -1460 pequeno espirito regen=0.08 | Respiração
no esbbbx 1170 -1497 chave espirito regen_mais=150,dano_mais=-20 | Ascese | Regeneração 2,5×; 20% menos dano causado
no esla1 -200 -1041 pequeno espirito regen=0.08 | Respiração
no esla2 0 -1060 pequeno espirito xp=2 | Estudo
no esla3 200 -1041 pequeno espirito regen=0.08 | Respiração
no eslaa1 -633 -1338 pequeno espirito regen=0.08 | Respiração
no eslaa2 -460 -1407 pequeno espirito xp=2 | Estudo
no eslab1 -93 -1477 pequeno espirito regen=0.08 | Respiração
no eslab2 93 -1477 pequeno espirito xp=2 | Estudo
no eslba1 460 -1407 pequeno espirito regen=0.08 | Respiração
no eslba2 633 -1338 pequeno espirito xp=2 | Estudo
no eslaaa1 -1023 -1601 pequeno espirito regen=0.08 | Respiração
no eslaab1 -703 -1765 pequeno espirito regen=0.08 | Respiração
no eslaba1 -358 -1866 pequeno espirito regen=0.08 | Respiração
no eslabb1 0 -1900 pequeno espirito regen=0.08 | Respiração
no eslbaa1 358 -1866 pequeno espirito regen=0.08 | Respiração
no eslbab1 703 -1765 pequeno espirito regen=0.08 | Respiração
no eslbba1 1023 -1601 pequeno espirito regen=0.08 | Respiração
no fu0 160 0 entrada furia - | Entrada: Fúria
entrada furia fu0
no fut1 240 0 pequeno furia dano=3 | Força
no fut2 320 0 pequeno furia dano=3 | Força
no fut3 400 0 pequeno furia dano=3 | Força
no fut4 480 0 pequeno furia dano=3 | Força
no fut5 560 0 pequeno furia dano=3 | Força
no futx 640 0 notavel furia dano=6 | Ímpeto
no fua1 709 -45 pequeno furia dano_combo=4 | Ritmo
no fua2 774 -98 pequeno furia dano_combo=4 | Ritmo
no fua3 835 -160 pequeno furia dano_combo=4 | Ritmo
no fua4 891 -230 pequeno furia dano_combo=4 | Ritmo
no fua5 941 -307 pequeno furia dano_combo=4 | Ritmo
no fuax 985 -392 notavel furia dano_combo=10 | Ritmo de Batalha
no fuaa1 1036 -451 pequeno furia dano_combo=4 | Ritmo
no fuaa2 1085 -513 pequeno furia dano_combo=4 | Ritmo
no fuaa3 1130 -579 pequeno furia dano_combo=4 | Ritmo
no fuaa4 1173 -649 pequeno furia dano_combo=4 | Ritmo
no fuaa5 1212 -721 pequeno furia dano_combo=4 | Ritmo
no fuaax 1247 -797 notavel furia adrenalina=20 | Adrenalina | Depois de apanhar, +20% de dano por 3 s
no fuaaa1 1293 -855 pequeno furia dano_combo=4 | Ritmo
no fuaaa2 1337 -915 pequeno furia dano_combo=4 | Ritmo
no fuaaa3 1380 -976 pequeno furia dano_combo=4 | Ritmo
no fuaaa4 1420 -1039 pequeno furia dano_combo=4 | Ritmo
no fuaaa5 1460 -1104 pequeno furia dano_combo=4 | Ritmo
no fuaaax 1497 -1170 chave furia furia_sem_fim=1,recebido_mais=15 | Fúria Sem Fim | Cada acerto do combo +2% de dano (até +40%), zera ao apanhar; 15% mais dano recebido
no fuaab1 1319 -814 pequeno furia dano_especial=4 | Técnica
no fuaab2 1392 -829 pequeno furia dano_especial=4 | Técnica
no fuaab3 1466 -841 pequeno furia dano_especial=4 | Técnica
no fuaab4 1540 -852 pequeno furia dano_especial=4 | Técnica
no fuaab5 1615 -860 pequeno furia dano_especial=4 | Técnica
no fuaabx 1691 -867 notavel furia ativa=7 | Fúria Desperta | Ativa (L3/R3): 8 s com 50% mais dano; recarga 45 s
no fuab1 1062 -385 pequeno furia dano_especial=4 | Técnica
no fuab2 1141 -373 pequeno furia dano_especial=4 | Técnica
no fuab3 1219 -356 pequeno furia dano_especial=4 | Técnica
no fuab4 1297 -335 pequeno furia dano_especial=4 | Técnica
no fuab5 1376 -309 pequeno furia dano_especial=4 | Técnica
no fuabx 1454 -279 notavel furia dano_combo=12 | Encadear
no fuaba1 1517 -316 pequeno furia dano_combo=4 | Ritmo
no fuaba2 1581 -355 pequeno furia dano_combo=4 | Ritmo
no fuaba3 1643 -397 pequeno furia dano_combo=4 | Ritmo
no fuaba4 1704 -440 pequeno furia dano_combo=4 | Ritmo
no fuaba5 1764 -485 pequeno furia dano_combo=4 | Ritmo
no fuabax 1824 -533 notavel furia dano_combo=20 | Avalanche
no fuabb1 1527 -268 pequeno furia dano_especial=4 | Técnica
no fuabb2 1600 -255 pequeno furia dano_especial=4 | Técnica
no fuabb3 1673 -239 pequeno furia dano_especial=4 | Técnica
no fuabb4 1746 -222 pequeno furia dano_especial=4 | Técnica
no fuabb5 1819 -202 pequeno furia dano_especial=4 | Técnica
no fuabbx 1891 -180 chave furia dano_mais=25,recebido_mais=25 | Berserker | 25% mais dano causado; 25% mais dano recebido
no fub1 709 45 pequeno furia dano_especial=4 | Técnica
no fub2 774 98 pequeno furia dano_especial=4 | Técnica
no fub3 835 160 pequeno furia dano_especial=4 | Técnica
no fub4 891 230 pequeno furia dano_especial=4 | Técnica
no fub5 941 307 pequeno furia dano_especial=4 | Técnica
no fubx 985 392 notavel furia dano_especial=10 | Técnica Apurada
no fuba1 1062 385 pequeno furia dano_combo=4 | Ritmo
no fuba2 1141 373 pequeno furia dano_combo=4 | Ritmo
no fuba3 1219 356 pequeno furia dano_combo=4 | Ritmo
no fuba4 1297 335 pequeno furia dano_combo=4 | Ritmo
no fuba5 1376 309 pequeno furia dano_combo=4 | Ritmo
no fubax 1454 279 notavel furia cacador=25 | Caçador de Demônios | +25% de dano em Onis, Tarkatas e demônios
no fubaa1 1527 268 pequeno furia dano_combo=4 | Ritmo
no fubaa2 1600 255 pequeno furia dano_combo=4 | Ritmo
no fubaa3 1673 239 pequeno furia dano_combo=4 | Ritmo
no fubaa4 1746 222 pequeno furia dano_combo=4 | Ritmo
no fubaa5 1819 202 pequeno furia dano_combo=4 | Ritmo
no fubaax 1891 180 chave furia carniceiro=1,roubo_mais=-100 | Carniceiro | A barra de fatality enche 2× e a fatality cura 30%; sem roubo de vida
no fubab1 1517 316 pequeno furia dano_especial=4 | Técnica
no fubab2 1581 355 pequeno furia dano_especial=4 | Técnica
no fubab3 1643 397 pequeno furia dano_especial=4 | Técnica
no fubab4 1704 440 pequeno furia dano_especial=4 | Técnica
no fubab5 1764 485 pequeno furia dano_especial=4 | Técnica
no fubabx 1824 533 notavel furia cacador=35 | Exorcista
no fubb1 1036 451 pequeno furia dano_especial=4 | Técnica
no fubb2 1085 513 pequeno furia dano_especial=4 | Técnica
no fubb3 1130 579 pequeno furia dano_especial=4 | Técnica
no fubb4 1173 649 pequeno furia dano_especial=4 | Técnica
no fubb5 1212 721 pequeno furia dano_especial=4 | Técnica
no fubbx 1247 797 notavel furia dano_especial=15 | Mestre dos Especiais
no fubba1 1319 814 pequeno furia dano_combo=4 | Ritmo
no fubba2 1392 829 pequeno furia dano_combo=4 | Ritmo
no fubba3 1466 841 pequeno furia dano_combo=4 | Ritmo
no fubba4 1540 852 pequeno furia dano_combo=4 | Ritmo
no fubba5 1615 860 pequeno furia dano_combo=4 | Ritmo
no fubbax 1691 867 notavel furia ativa=8 | Grito de Guerra | Ativa (L3/R3): 10 s com +25% de dano e 20% menos dano recebido, nos dois jogadores no Ko-op; recarga 60 s
no fubbb1 1293 855 pequeno furia dano_especial=4 | Técnica
no fubbb2 1337 915 pequeno furia dano_especial=4 | Técnica
no fubbb3 1380 976 pequeno furia dano_especial=4 | Técnica
no fubbb4 1420 1039 pequeno furia dano_especial=4 | Técnica
no fubbb5 1460 1104 pequeno furia dano_especial=4 | Técnica
no fubbbx 1497 1170 chave furia dano_especial=50,dano_combo=-20 | Arte Perfeita | +50% de dano dos especiais; -20% de dano de combo
no fula1 1041 -200 pequeno furia dano_especial=4 | Técnica
no fula2 1060 0 pequeno furia dano_combo=4 | Ritmo
no fula3 1041 200 pequeno furia dano_especial=4 | Técnica
no fulaa1 1338 -633 pequeno furia dano_especial=4 | Técnica
no fulaa2 1407 -460 pequeno furia dano_combo=4 | Ritmo
no fulab1 1477 -93 pequeno furia dano_especial=4 | Técnica
no fulab2 1477 93 pequeno furia dano_combo=4 | Ritmo
no fulba1 1407 460 pequeno furia dano_especial=4 | Técnica
no fulba2 1338 633 pequeno furia dano_combo=4 | Ritmo
no fulaaa1 1601 -1023 pequeno furia dano_especial=4 | Técnica
no fulaab1 1765 -703 pequeno furia dano_especial=4 | Técnica
no fulaba1 1866 -358 pequeno furia dano_especial=4 | Técnica
no fulabb1 1900 0 pequeno furia dano_especial=4 | Técnica
no fulbaa1 1866 358 pequeno furia dano_especial=4 | Técnica
no fulbab1 1765 703 pequeno furia dano_especial=4 | Técnica
no fulbba1 1601 1023 pequeno furia dano_especial=4 | Técnica
no pe0 0 160 entrada pedra - | Entrada: Pedra
entrada pedra pe0
no pet1 0 240 pequeno pedra vida=4 | Vigor
no pet2 0 320 pequeno pedra vida=4 | Vigor
no pet3 0 400 pequeno pedra vida=4 | Vigor
no pet4 0 480 pequeno pedra vida=4 | Vigor
no pet5 0 560 pequeno pedra vida=4 | Vigor
no petx 0 640 notavel pedra vida=8,defesa=3 | Rocha
no pea1 45 709 pequeno pedra vida=4 | Vigor
no pea2 98 774 pequeno pedra vida=4 | Vigor
no pea3 160 835 pequeno pedra vida=4 | Vigor
no pea4 230 891 pequeno pedra vida=4 | Vigor
no pea5 307 941 pequeno pedra vida=4 | Vigor
no peax 392 985 notavel pedra muralha=50 | Muralha | 50% menos dano dos chefes
no peaa1 451 1036 pequeno pedra vida=4 | Vigor
no peaa2 513 1085 pequeno pedra vida=4 | Vigor
no peaa3 579 1130 pequeno pedra vida=4 | Vigor
no peaa4 649 1173 pequeno pedra vida=4 | Vigor
no peaa5 721 1212 pequeno pedra vida=4 | Vigor
no peaax 797 1247 notavel pedra vida=10 | Bastião
no peaaa1 855 1293 pequeno pedra vida=4 | Vigor
no peaaa2 915 1337 pequeno pedra vida=4 | Vigor
no peaaa3 976 1380 pequeno pedra vida=4 | Vigor
no peaaa4 1039 1420 pequeno pedra vida=4 | Vigor
no peaaa5 1104 1460 pequeno pedra vida=4 | Vigor
no peaaax 1170 1497 chave pedra imortal=1 | Imortal | Um golpe que mataria deixa com 1 de vida; volta a cada sala
no peaab1 814 1319 pequeno pedra defesa=2 | Couraça
no peaab2 829 1392 pequeno pedra defesa=2 | Couraça
no peaab3 841 1466 pequeno pedra defesa=2 | Couraça
no peaab4 852 1540 pequeno pedra defesa=2 | Couraça
no peaab5 860 1615 pequeno pedra defesa=2 | Couraça
no peaabx 867 1691 notavel pedra ativa=3 | Pele de Ferro | Ativa (L3/R3): 6 s com 70% menos dano recebido; recarga 45 s
no peab1 385 1062 pequeno pedra defesa=2 | Couraça
no peab2 373 1141 pequeno pedra defesa=2 | Couraça
no peab3 356 1219 pequeno pedra defesa=2 | Couraça
no peab4 335 1297 pequeno pedra defesa=2 | Couraça
no peab5 309 1376 pequeno pedra defesa=2 | Couraça
no peabx 279 1454 notavel pedra regen=0.3,pele_fechada=200 | Pele Fechada | Regenera 0,3% da vida por segundo; +200% depois de 5 s sem apanhar
no peaba1 316 1517 pequeno pedra vida=4 | Vigor
no peaba2 355 1581 pequeno pedra vida=4 | Vigor
no peaba3 397 1643 pequeno pedra vida=4 | Vigor
no peaba4 440 1704 pequeno pedra vida=4 | Vigor
no peaba5 485 1764 pequeno pedra vida=4 | Vigor
no peabax 533 1824 notavel pedra regen=0.3,vida=6 | Pedra Viva
no peabb1 268 1527 pequeno pedra defesa=2 | Couraça
no peabb2 255 1600 pequeno pedra defesa=2 | Couraça
no peabb3 239 1673 pequeno pedra defesa=2 | Couraça
no peabb4 222 1746 pequeno pedra defesa=2 | Couraça
no peabb5 202 1819 pequeno pedra defesa=2 | Couraça
no peabbx 180 1891 chave pedra vida_mais=30,dano_mais=-15 | Coração de Pedra | 30% mais vida máxima; 15% menos dano causado
no peb1 -45 709 pequeno pedra defesa=2 | Couraça
no peb2 -98 774 pequeno pedra defesa=2 | Couraça
no peb3 -160 835 pequeno pedra defesa=2 | Couraça
no peb4 -230 891 pequeno pedra defesa=2 | Couraça
no peb5 -307 941 pequeno pedra defesa=2 | Couraça
no pebx -392 985 notavel pedra defesa=6 | Couraça Grossa
no peba1 -385 1062 pequeno pedra vida=4 | Vigor
no peba2 -373 1141 pequeno pedra vida=4 | Vigor
no peba3 -356 1219 pequeno pedra vida=4 | Vigor
no peba4 -335 1297 pequeno pedra vida=4 | Vigor
no peba5 -309 1376 pequeno pedra vida=4 | Vigor
no pebax -279 1454 notavel pedra defesa=8 | Escudo de Ferro
no pebaa1 -268 1527 pequeno pedra vida=4 | Vigor
no pebaa2 -255 1600 pequeno pedra vida=4 | Vigor
no pebaa3 -239 1673 pequeno pedra vida=4 | Vigor
no pebaa4 -222 1746 pequeno pedra vida=4 | Vigor
no pebaa5 -202 1819 pequeno pedra vida=4 | Vigor
no pebaax -180 1891 chave pedra recebido_mais=-40,dano_mais=-25 | Pele de Pedra | 40% menos dano recebido; 25% menos dano causado
no pebab1 -316 1517 pequeno pedra defesa=2 | Couraça
no pebab2 -355 1581 pequeno pedra defesa=2 | Couraça
no pebab3 -397 1643 pequeno pedra defesa=2 | Couraça
no pebab4 -440 1704 pequeno pedra defesa=2 | Couraça
no pebab5 -485 1764 pequeno pedra defesa=2 | Couraça
no pebabx -533 1824 notavel pedra defesa=10 | Inabalável
no pebb1 -451 1036 pequeno pedra defesa=2 | Couraça
no pebb2 -513 1085 pequeno pedra defesa=2 | Couraça
no pebb3 -579 1130 pequeno pedra defesa=2 | Couraça
no pebb4 -649 1173 pequeno pedra defesa=2 | Couraça
no pebb5 -721 1212 pequeno pedra defesa=2 | Couraça
no pebbx -797 1247 notavel pedra vida=8,regen=0.1 | Raízes
no pebba1 -814 1319 pequeno pedra vida=4 | Vigor
no pebba2 -829 1392 pequeno pedra vida=4 | Vigor
no pebba3 -841 1466 pequeno pedra vida=4 | Vigor
no pebba4 -852 1540 pequeno pedra vida=4 | Vigor
no pebba5 -860 1615 pequeno pedra vida=4 | Vigor
no pebbax -867 1691 notavel pedra ativa=4 | Segundo Fôlego | Ativa (L3/R3): cura 30% da vida na hora; recarga 60 s
no pebbb1 -855 1293 pequeno pedra defesa=2 | Couraça
no pebbb2 -915 1337 pequeno pedra defesa=2 | Couraça
no pebbb3 -976 1380 pequeno pedra defesa=2 | Couraça
no pebbb4 -1039 1420 pequeno pedra defesa=2 | Couraça
no pebbb5 -1104 1460 pequeno pedra defesa=2 | Couraça
no pebbbx -1170 1497 chave pedra recebido_mais=-25,regen_mais=-50 | Fortaleza | 25% menos dano recebido; regeneração pela metade
no pela1 200 1041 pequeno pedra defesa=2 | Couraça
no pela2 0 1060 pequeno pedra vida=4 | Vigor
no pela3 -200 1041 pequeno pedra defesa=2 | Couraça
no pelaa1 633 1338 pequeno pedra defesa=2 | Couraça
no pelaa2 460 1407 pequeno pedra vida=4 | Vigor
no pelab1 93 1477 pequeno pedra defesa=2 | Couraça
no pelab2 -93 1477 pequeno pedra vida=4 | Vigor
no pelba1 -460 1407 pequeno pedra defesa=2 | Couraça
no pelba2 -633 1338 pequeno pedra vida=4 | Vigor
no pelaaa1 1023 1601 pequeno pedra defesa=2 | Couraça
no pelaab1 703 1765 pequeno pedra defesa=2 | Couraça
no pelaba1 358 1866 pequeno pedra defesa=2 | Couraça
no pelabb1 0 1900 pequeno pedra defesa=2 | Couraça
no pelbaa1 -358 1866 pequeno pedra defesa=2 | Couraça
no pelbab1 -703 1765 pequeno pedra defesa=2 | Couraça
no pelbba1 -1023 1601 pequeno pedra defesa=2 | Couraça
no sa0 -160 0 entrada sangue - | Entrada: Sangue
entrada sangue sa0
no sat1 -240 0 pequeno sangue dano=3 | Força
no sat2 -320 0 pequeno sangue dano=3 | Força
no sat3 -400 0 pequeno sangue dano=3 | Força
no sat4 -480 0 pequeno sangue dano=3 | Força
no sat5 -560 0 pequeno sangue dano=3 | Força
no satx -640 0 notavel sangue dano=8 | Sede de Sangue
no saa1 -709 45 pequeno sangue dano=3 | Força
no saa2 -774 98 pequeno sangue dano=3 | Força
no saa3 -835 160 pequeno sangue dano=3 | Força
no saa4 -891 230 pequeno sangue dano=3 | Força
no saa5 -941 307 pequeno sangue dano=3 | Força
no saax -985 392 notavel sangue dano=6,golpe_final=20 | Lâmina Rubra
no saaa1 -1036 451 pequeno sangue dano=3 | Força
no saaa2 -1085 513 pequeno sangue dano=3 | Força
no saaa3 -1130 579 pequeno sangue dano=3 | Força
no saaa4 -1173 649 pequeno sangue dano=3 | Força
no saaa5 -1212 721 pequeno sangue dano=3 | Força
no saaax -1247 797 notavel sangue golpe_final=40 | Carrasco
no saaaa1 -1293 855 pequeno sangue dano=3 | Força
no saaaa2 -1337 915 pequeno sangue dano=3 | Força
no saaaa3 -1380 976 pequeno sangue dano=3 | Força
no saaaa4 -1420 1039 pequeno sangue dano=3 | Força
no saaaa5 -1460 1104 pequeno sangue dano=3 | Força
no saaaax -1497 1170 chave sangue ultimo_suspiro=1 | Último Suspiro | Abaixo de 25% de vida, 60% mais dano; acima de 75%, 20% menos dano
no saaab1 -1319 814 pequeno sangue roubo=0.3 | Sanguessuga
no saaab2 -1392 829 pequeno sangue roubo=0.3 | Sanguessuga
no saaab3 -1466 841 pequeno sangue roubo=0.3 | Sanguessuga
no saaab4 -1540 852 pequeno sangue roubo=0.3 | Sanguessuga
no saaab5 -1615 860 pequeno sangue roubo=0.3 | Sanguessuga
no saaabx -1691 867 notavel sangue ativa=1 | Frenesi de Sangue | Ativa (L3/R3): 8 s com +25% de dano e cura 10% do dano causado; recarga 40 s
no saab1 -1062 385 pequeno sangue roubo=0.3 | Sanguessuga
no saab2 -1141 373 pequeno sangue roubo=0.3 | Sanguessuga
no saab3 -1219 356 pequeno sangue roubo=0.3 | Sanguessuga
no saab4 -1297 335 pequeno sangue roubo=0.3 | Sanguessuga
no saab5 -1376 309 pequeno sangue roubo=0.3 | Sanguessuga
no saabx -1454 279 notavel sangue dano=10 | Fúria Vermelha
no saaba1 -1517 316 pequeno sangue dano=3 | Força
no saaba2 -1581 355 pequeno sangue dano=3 | Força
no saaba3 -1643 397 pequeno sangue dano=3 | Força
no saaba4 -1704 440 pequeno sangue dano=3 | Força
no saaba5 -1764 485 pequeno sangue dano=3 | Força
no saabax -1824 533 notavel sangue dano=15 | Massacre
no saabb1 -1527 268 pequeno sangue roubo=0.3 | Sanguessuga
no saabb2 -1600 255 pequeno sangue roubo=0.3 | Sanguessuga
no saabb3 -1673 239 pequeno sangue roubo=0.3 | Sanguessuga
no saabb4 -1746 222 pequeno sangue roubo=0.3 | Sanguessuga
no saabb5 -1819 202 pequeno sangue roubo=0.3 | Sanguessuga
no saabbx -1891 180 chave sangue dano_mais=30,recebido_mais=20 | Fio da Navalha | 30% mais dano causado; 20% mais dano recebido
no sab1 -709 -45 pequeno sangue roubo=0.3 | Sanguessuga
no sab2 -774 -98 pequeno sangue roubo=0.3 | Sanguessuga
no sab3 -835 -160 pequeno sangue roubo=0.3 | Sanguessuga
no sab4 -891 -230 pequeno sangue roubo=0.3 | Sanguessuga
no sab5 -941 -307 pequeno sangue roubo=0.3 | Sanguessuga
no sabx -985 -392 notavel sangue roubo=1.5 | Veias Abertas
no saba1 -1062 -385 pequeno sangue dano=3 | Força
no saba2 -1141 -373 pequeno sangue dano=3 | Força
no saba3 -1219 -356 pequeno sangue dano=3 | Força
no saba4 -1297 -335 pequeno sangue dano=3 | Força
no saba5 -1376 -309 pequeno sangue dano=3 | Força
no sabax -1454 -279 notavel sangue roubo=2 | Vampiro
no sabaa1 -1527 -268 pequeno sangue dano=3 | Força
no sabaa2 -1600 -255 pequeno sangue dano=3 | Força
no sabaa3 -1673 -239 pequeno sangue dano=3 | Força
no sabaa4 -1746 -222 pequeno sangue dano=3 | Força
no sabaa5 -1819 -202 pequeno sangue dano=3 | Força
no sabaax -1891 -180 chave sangue roubo_mais=200,regen_mais=-100 | Pacto de Sangue | Roubo de vida 3×; a regeneração não funciona
no sabab1 -1517 -316 pequeno sangue roubo=0.3 | Sanguessuga
no sabab2 -1581 -355 pequeno sangue roubo=0.3 | Sanguessuga
no sabab3 -1643 -397 pequeno sangue roubo=0.3 | Sanguessuga
no sabab4 -1704 -440 pequeno sangue roubo=0.3 | Sanguessuga
no sabab5 -1764 -485 pequeno sangue roubo=0.3 | Sanguessuga
no sababx -1824 -533 notavel sangue roubo=3 | Sanguessuga Maior
no sabb1 -1036 -451 pequeno sangue roubo=0.3 | Sanguessuga
no sabb2 -1085 -513 pequeno sangue roubo=0.3 | Sanguessuga
no sabb3 -1130 -579 pequeno sangue roubo=0.3 | Sanguessuga
no sabb4 -1173 -649 pequeno sangue roubo=0.3 | Sanguessuga
no sabb5 -1212 -721 pequeno sangue roubo=0.3 | Sanguessuga
no sabbx -1247 -797 notavel sangue sede=4 | Banquete
no sabba1 -1319 -814 pequeno sangue dano=3 | Força
no sabba2 -1392 -829 pequeno sangue dano=3 | Força
no sabba3 -1466 -841 pequeno sangue dano=3 | Força
no sabba4 -1540 -852 pequeno sangue dano=3 | Força
no sabba5 -1615 -860 pequeno sangue dano=3 | Força
no sabbax -1691 -867 notavel sangue ativa=2 | Lâmina Faminta | Ativa (L3/R3): 10 s em que inimigo fraco toma o dobro e matar cura 5%; recarga 45 s
no sabbb1 -1293 -855 pequeno sangue roubo=0.3 | Sanguessuga
no sabbb2 -1337 -915 pequeno sangue roubo=0.3 | Sanguessuga
no sabbb3 -1380 -976 pequeno sangue roubo=0.3 | Sanguessuga
no sabbb4 -1420 -1039 pequeno sangue roubo=0.3 | Sanguessuga
no sabbb5 -1460 -1104 pequeno sangue roubo=0.3 | Sanguessuga
no sabbbx -1497 -1170 chave sangue roubo_mais=60,vida_mais=-15 | Sede Eterna | 60% mais roubo de vida; 15% menos vida máxima
no sala1 -1041 200 pequeno sangue roubo=0.3 | Sanguessuga
no sala2 -1060 0 pequeno sangue dano=3 | Força
no sala3 -1041 -200 pequeno sangue roubo=0.3 | Sanguessuga
no salaa1 -1338 633 pequeno sangue roubo=0.3 | Sanguessuga
no salaa2 -1407 460 pequeno sangue dano=3 | Força
no salab1 -1477 93 pequeno sangue roubo=0.3 | Sanguessuga
no salab2 -1477 -93 pequeno sangue dano=3 | Força
no salba1 -1407 -460 pequeno sangue roubo=0.3 | Sanguessuga
no salba2 -1338 -633 pequeno sangue dano=3 | Força
no salaaa1 -1601 1023 pequeno sangue roubo=0.3 | Sanguessuga
no salaab1 -1765 703 pequeno sangue roubo=0.3 | Sanguessuga
no salaba1 -1866 358 pequeno sangue roubo=0.3 | Sanguessuga
no salabb1 -1900 0 pequeno sangue roubo=0.3 | Sanguessuga
no salbaa1 -1866 -358 pequeno sangue roubo=0.3 | Sanguessuga
no salbab1 -1765 -703 pequeno sangue roubo=0.3 | Sanguessuga
no salbba1 -1601 -1023 pequeno sangue roubo=0.3 | Sanguessuga
no c1 163 -163 pequeno centro vida=3 | Caminho
no c2 163 163 pequeno centro vida=3 | Caminho
no c3 -163 163 pequeno centro vida=3 | Caminho
no c4 -163 -163 pequeno centro vida=3 | Caminho
no r1a 1288 -1397 pequeno espirito xp=2 | Estudo
no r1b 1397 -1288 pequeno furia dano_especial=4 | Técnica
no r2a 1397 1288 pequeno furia dano_combo=4 | Ritmo
no r2b 1288 1397 pequeno pedra defesa=2 | Couraça
no r3a -1288 1397 pequeno pedra vida=4 | Vigor
no r3b -1397 1288 pequeno sangue roubo=0.3 | Sanguessuga
no r4a -1397 -1288 pequeno sangue dano=3 | Força
no r4b -1288 -1397 pequeno espirito regen=0.08 | Respiração
liga es0 est1
liga est1 est2
liga est2 est3
liga est3 est4
liga est4 est5
liga est5 estx
liga estx esa1
liga esa1 esa2
liga esa2 esa3
liga esa3 esa4
liga esa4 esa5
liga esa5 esax
liga esax esaa1
liga esaa1 esaa2
liga esaa2 esaa3
liga esaa3 esaa4
liga esaa4 esaa5
liga esaa5 esaax
liga esaax esaaa1
liga esaaa1 esaaa2
liga esaaa2 esaaa3
liga esaaa3 esaaa4
liga esaaa4 esaaa5
liga esaaa5 esaaax
liga esaax esaab1
liga esaab1 esaab2
liga esaab2 esaab3
liga esaab3 esaab4
liga esaab4 esaab5
liga esaab5 esaabx
liga esax esab1
liga esab1 esab2
liga esab2 esab3
liga esab3 esab4
liga esab4 esab5
liga esab5 esabx
liga esabx esaba1
liga esaba1 esaba2
liga esaba2 esaba3
liga esaba3 esaba4
liga esaba4 esaba5
liga esaba5 esabax
liga esabx esabb1
liga esabb1 esabb2
liga esabb2 esabb3
liga esabb3 esabb4
liga esabb4 esabb5
liga esabb5 esabbx
liga estx esb1
liga esb1 esb2
liga esb2 esb3
liga esb3 esb4
liga esb4 esb5
liga esb5 esbx
liga esbx esba1
liga esba1 esba2
liga esba2 esba3
liga esba3 esba4
liga esba4 esba5
liga esba5 esbax
liga esbax esbaa1
liga esbaa1 esbaa2
liga esbaa2 esbaa3
liga esbaa3 esbaa4
liga esbaa4 esbaa5
liga esbaa5 esbaax
liga esbax esbab1
liga esbab1 esbab2
liga esbab2 esbab3
liga esbab3 esbab4
liga esbab4 esbab5
liga esbab5 esbabx
liga esbx esbb1
liga esbb1 esbb2
liga esbb2 esbb3
liga esbb3 esbb4
liga esbb4 esbb5
liga esbb5 esbbx
liga esbbx esbba1
liga esbba1 esbba2
liga esbba2 esbba3
liga esbba3 esbba4
liga esbba4 esbba5
liga esbba5 esbbax
liga esbbx esbbb1
liga esbbb1 esbbb2
liga esbbb2 esbbb3
liga esbbb3 esbbb4
liga esbbb4 esbbb5
liga esbbb5 esbbbx
liga esax esla1
liga esla1 esla2
liga esla2 esla3
liga esla3 esbx
liga esaax eslaa1
liga eslaa1 eslaa2
liga eslaa2 esabx
liga esabx eslab1
liga eslab1 eslab2
liga eslab2 esbax
liga esbax eslba1
liga eslba1 eslba2
liga eslba2 esbbx
liga esaaax eslaaa1
liga eslaaa1 esaabx
liga esaabx eslaab1
liga eslaab1 esabax
liga esabax eslaba1
liga eslaba1 esabbx
liga esabbx eslabb1
liga eslabb1 esbaax
liga esbaax eslbaa1
liga eslbaa1 esbabx
liga esbabx eslbab1
liga eslbab1 esbbax
liga esbbax eslbba1
liga eslbba1 esbbbx
liga fu0 fut1
liga fut1 fut2
liga fut2 fut3
liga fut3 fut4
liga fut4 fut5
liga fut5 futx
liga futx fua1
liga fua1 fua2
liga fua2 fua3
liga fua3 fua4
liga fua4 fua5
liga fua5 fuax
liga fuax fuaa1
liga fuaa1 fuaa2
liga fuaa2 fuaa3
liga fuaa3 fuaa4
liga fuaa4 fuaa5
liga fuaa5 fuaax
liga fuaax fuaaa1
liga fuaaa1 fuaaa2
liga fuaaa2 fuaaa3
liga fuaaa3 fuaaa4
liga fuaaa4 fuaaa5
liga fuaaa5 fuaaax
liga fuaax fuaab1
liga fuaab1 fuaab2
liga fuaab2 fuaab3
liga fuaab3 fuaab4
liga fuaab4 fuaab5
liga fuaab5 fuaabx
liga fuax fuab1
liga fuab1 fuab2
liga fuab2 fuab3
liga fuab3 fuab4
liga fuab4 fuab5
liga fuab5 fuabx
liga fuabx fuaba1
liga fuaba1 fuaba2
liga fuaba2 fuaba3
liga fuaba3 fuaba4
liga fuaba4 fuaba5
liga fuaba5 fuabax
liga fuabx fuabb1
liga fuabb1 fuabb2
liga fuabb2 fuabb3
liga fuabb3 fuabb4
liga fuabb4 fuabb5
liga fuabb5 fuabbx
liga futx fub1
liga fub1 fub2
liga fub2 fub3
liga fub3 fub4
liga fub4 fub5
liga fub5 fubx
liga fubx fuba1
liga fuba1 fuba2
liga fuba2 fuba3
liga fuba3 fuba4
liga fuba4 fuba5
liga fuba5 fubax
liga fubax fubaa1
liga fubaa1 fubaa2
liga fubaa2 fubaa3
liga fubaa3 fubaa4
liga fubaa4 fubaa5
liga fubaa5 fubaax
liga fubax fubab1
liga fubab1 fubab2
liga fubab2 fubab3
liga fubab3 fubab4
liga fubab4 fubab5
liga fubab5 fubabx
liga fubx fubb1
liga fubb1 fubb2
liga fubb2 fubb3
liga fubb3 fubb4
liga fubb4 fubb5
liga fubb5 fubbx
liga fubbx fubba1
liga fubba1 fubba2
liga fubba2 fubba3
liga fubba3 fubba4
liga fubba4 fubba5
liga fubba5 fubbax
liga fubbx fubbb1
liga fubbb1 fubbb2
liga fubbb2 fubbb3
liga fubbb3 fubbb4
liga fubbb4 fubbb5
liga fubbb5 fubbbx
liga fuax fula1
liga fula1 fula2
liga fula2 fula3
liga fula3 fubx
liga fuaax fulaa1
liga fulaa1 fulaa2
liga fulaa2 fuabx
liga fuabx fulab1
liga fulab1 fulab2
liga fulab2 fubax
liga fubax fulba1
liga fulba1 fulba2
liga fulba2 fubbx
liga fuaaax fulaaa1
liga fulaaa1 fuaabx
liga fuaabx fulaab1
liga fulaab1 fuabax
liga fuabax fulaba1
liga fulaba1 fuabbx
liga fuabbx fulabb1
liga fulabb1 fubaax
liga fubaax fulbaa1
liga fulbaa1 fubabx
liga fubabx fulbab1
liga fulbab1 fubbax
liga fubbax fulbba1
liga fulbba1 fubbbx
liga pe0 pet1
liga pet1 pet2
liga pet2 pet3
liga pet3 pet4
liga pet4 pet5
liga pet5 petx
liga petx pea1
liga pea1 pea2
liga pea2 pea3
liga pea3 pea4
liga pea4 pea5
liga pea5 peax
liga peax peaa1
liga peaa1 peaa2
liga peaa2 peaa3
liga peaa3 peaa4
liga peaa4 peaa5
liga peaa5 peaax
liga peaax peaaa1
liga peaaa1 peaaa2
liga peaaa2 peaaa3
liga peaaa3 peaaa4
liga peaaa4 peaaa5
liga peaaa5 peaaax
liga peaax peaab1
liga peaab1 peaab2
liga peaab2 peaab3
liga peaab3 peaab4
liga peaab4 peaab5
liga peaab5 peaabx
liga peax peab1
liga peab1 peab2
liga peab2 peab3
liga peab3 peab4
liga peab4 peab5
liga peab5 peabx
liga peabx peaba1
liga peaba1 peaba2
liga peaba2 peaba3
liga peaba3 peaba4
liga peaba4 peaba5
liga peaba5 peabax
liga peabx peabb1
liga peabb1 peabb2
liga peabb2 peabb3
liga peabb3 peabb4
liga peabb4 peabb5
liga peabb5 peabbx
liga petx peb1
liga peb1 peb2
liga peb2 peb3
liga peb3 peb4
liga peb4 peb5
liga peb5 pebx
liga pebx peba1
liga peba1 peba2
liga peba2 peba3
liga peba3 peba4
liga peba4 peba5
liga peba5 pebax
liga pebax pebaa1
liga pebaa1 pebaa2
liga pebaa2 pebaa3
liga pebaa3 pebaa4
liga pebaa4 pebaa5
liga pebaa5 pebaax
liga pebax pebab1
liga pebab1 pebab2
liga pebab2 pebab3
liga pebab3 pebab4
liga pebab4 pebab5
liga pebab5 pebabx
liga pebx pebb1
liga pebb1 pebb2
liga pebb2 pebb3
liga pebb3 pebb4
liga pebb4 pebb5
liga pebb5 pebbx
liga pebbx pebba1
liga pebba1 pebba2
liga pebba2 pebba3
liga pebba3 pebba4
liga pebba4 pebba5
liga pebba5 pebbax
liga pebbx pebbb1
liga pebbb1 pebbb2
liga pebbb2 pebbb3
liga pebbb3 pebbb4
liga pebbb4 pebbb5
liga pebbb5 pebbbx
liga peax pela1
liga pela1 pela2
liga pela2 pela3
liga pela3 pebx
liga peaax pelaa1
liga pelaa1 pelaa2
liga pelaa2 peabx
liga peabx pelab1
liga pelab1 pelab2
liga pelab2 pebax
liga pebax pelba1
liga pelba1 pelba2
liga pelba2 pebbx
liga peaaax pelaaa1
liga pelaaa1 peaabx
liga peaabx pelaab1
liga pelaab1 peabax
liga peabax pelaba1
liga pelaba1 peabbx
liga peabbx pelabb1
liga pelabb1 pebaax
liga pebaax pelbaa1
liga pelbaa1 pebabx
liga pebabx pelbab1
liga pelbab1 pebbax
liga pebbax pelbba1
liga pelbba1 pebbbx
liga sa0 sat1
liga sat1 sat2
liga sat2 sat3
liga sat3 sat4
liga sat4 sat5
liga sat5 satx
liga satx saa1
liga saa1 saa2
liga saa2 saa3
liga saa3 saa4
liga saa4 saa5
liga saa5 saax
liga saax saaa1
liga saaa1 saaa2
liga saaa2 saaa3
liga saaa3 saaa4
liga saaa4 saaa5
liga saaa5 saaax
liga saaax saaaa1
liga saaaa1 saaaa2
liga saaaa2 saaaa3
liga saaaa3 saaaa4
liga saaaa4 saaaa5
liga saaaa5 saaaax
liga saaax saaab1
liga saaab1 saaab2
liga saaab2 saaab3
liga saaab3 saaab4
liga saaab4 saaab5
liga saaab5 saaabx
liga saax saab1
liga saab1 saab2
liga saab2 saab3
liga saab3 saab4
liga saab4 saab5
liga saab5 saabx
liga saabx saaba1
liga saaba1 saaba2
liga saaba2 saaba3
liga saaba3 saaba4
liga saaba4 saaba5
liga saaba5 saabax
liga saabx saabb1
liga saabb1 saabb2
liga saabb2 saabb3
liga saabb3 saabb4
liga saabb4 saabb5
liga saabb5 saabbx
liga satx sab1
liga sab1 sab2
liga sab2 sab3
liga sab3 sab4
liga sab4 sab5
liga sab5 sabx
liga sabx saba1
liga saba1 saba2
liga saba2 saba3
liga saba3 saba4
liga saba4 saba5
liga saba5 sabax
liga sabax sabaa1
liga sabaa1 sabaa2
liga sabaa2 sabaa3
liga sabaa3 sabaa4
liga sabaa4 sabaa5
liga sabaa5 sabaax
liga sabax sabab1
liga sabab1 sabab2
liga sabab2 sabab3
liga sabab3 sabab4
liga sabab4 sabab5
liga sabab5 sababx
liga sabx sabb1
liga sabb1 sabb2
liga sabb2 sabb3
liga sabb3 sabb4
liga sabb4 sabb5
liga sabb5 sabbx
liga sabbx sabba1
liga sabba1 sabba2
liga sabba2 sabba3
liga sabba3 sabba4
liga sabba4 sabba5
liga sabba5 sabbax
liga sabbx sabbb1
liga sabbb1 sabbb2
liga sabbb2 sabbb3
liga sabbb3 sabbb4
liga sabbb4 sabbb5
liga sabbb5 sabbbx
liga saax sala1
liga sala1 sala2
liga sala2 sala3
liga sala3 sabx
liga saaax salaa1
liga salaa1 salaa2
liga salaa2 saabx
liga saabx salab1
liga salab1 salab2
liga salab2 sabax
liga sabax salba1
liga salba1 salba2
liga salba2 sabbx
liga saaaax salaaa1
liga salaaa1 saaabx
liga saaabx salaab1
liga salaab1 saabax
liga saabax salaba1
liga salaba1 saabbx
liga saabbx salabb1
liga salabb1 sabaax
liga sabaax salbaa1
liga salbaa1 sababx
liga sababx salbab1
liga salbab1 sabbax
liga sabbax salbba1
liga salbba1 sabbbx
liga es0 c1
liga c1 fu0
liga fu0 c2
liga c2 pe0
liga pe0 c3
liga c3 sa0
liga sa0 c4
liga c4 es0
liga esbbbx r1a
liga r1a r1b
liga r1b fuaaax
liga fubbbx r2a
liga r2a r2b
liga r2b peaaax
liga pebbbx r3a
liga r3a r3b
liga r3b saaaax
liga sabbbx r4a
liga r4a r4b
liga r4b esaaax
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
            int8_t ativa = -1; // habilidade ativa que o nó libera (índice em kHabilidades), -1 nenhuma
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
                            if (k == "ativa") // habilidade ativa (L3/R3): o número em kHabilidades, contado de 1
                            {
                                const long h = eq == std::string::npos ? 0 : std::strtol(kv.c_str() + eq + 1, &end, 10);
                                if (*end || h < 1 || h > kHabCount) return falha("habilidade desconhecida: " + kv);
                                n.ativa = static_cast<int8_t>(h - 1);
                                continue;
                            }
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
            aplicaHabilidades(e, p);
            return e;
        }
