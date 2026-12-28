// Árvore de passivas do RPG (PLANO_ARVORE.md): incluído no namespace anônimo de mksm_rpg.cpp, depois de Player e State.
// A árvore vem de arvore_rpg.txt ao lado do mksm.ini, ou da pasta da sessão online (fronteira de confiança: validada; com erro, volta à padrão) ou da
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
// ativa n (1 a 8, kHabilidades em mksm_rpg.cpp), usada com o L3.

        const char *const kArvorePadrao = R"ARV(
no es0 0 -160 entrada espirito - | Entrada: Espírito
entrada espirito es0
no est1 52 -247 pequeno espirito regen=0.08 | Respiração
no est2 90 -333 pequeno espirito regen=0.08 | Respiração
no est3 104 -420 pequeno espirito regen=0.08 | Respiração
no est4 90 -507 pequeno espirito regen=0.08 | Respiração
no est5 52 -593 pequeno espirito regen=0.08 | Respiração
no estd1 -52 -247 pequeno espirito xp=2 | Estudo
no estd2 -90 -333 pequeno espirito xp=2 | Estudo
no estd3 -104 -420 pequeno espirito xp=2 | Estudo
no estd4 -90 -507 pequeno espirito xp=2 | Estudo
no estd5 -52 -593 pequeno espirito xp=2 | Estudo
no estx 0 -680 notavel espirito regen=0.2 | Fôlego
no esa1 -34 -785 pequeno espirito xp=2 | Estudo
no esa2 -77 -880 pequeno espirito xp=2 | Estudo
no esa3 -138 -955 pequeno espirito xp=2 | Estudo
no esa4 -219 -1009 pequeno espirito xp=2 | Estudo
no esa5 -317 -1044 pequeno espirito xp=2 | Estudo
no esad1 -108 -704 pequeno espirito regen=0.08 | Respiração
no esad2 -206 -739 pequeno espirito regen=0.08 | Respiração
no esad3 -287 -793 pequeno espirito regen=0.08 | Respiração
no esad4 -348 -868 pequeno espirito regen=0.08 | Respiração
no esad5 -391 -963 pequeno espirito regen=0.08 | Respiração
no esax -425 -1068 notavel espirito xp=6 | Estudo Profundo
no esaa1 -476 -1160 pequeno espirito xp=2 | Estudo
no esaa2 -533 -1242 pequeno espirito xp=2 | Estudo
no esaa3 -603 -1305 pequeno espirito xp=2 | Estudo
no esaa4 -688 -1349 pequeno espirito xp=2 | Estudo
no esaa5 -784 -1375 pequeno espirito xp=2 | Estudo
no esaad1 -529 -1083 pequeno espirito regen=0.08 | Respiração
no esaad2 -625 -1109 pequeno espirito regen=0.08 | Respiração
no esaad3 -710 -1153 pequeno espirito regen=0.08 | Respiração
no esaad4 -780 -1216 pequeno espirito regen=0.08 | Respiração
no esaad5 -837 -1298 pequeno espirito regen=0.08 | Respiração
no esaax -888 -1390 notavel espirito sabio=1 | Sábio | +1 ponto da árvore a cada 10 níveis
no esaaa1 -943 -1466 pequeno espirito xp=2 | Estudo
no esaaa2 -1003 -1535 pequeno espirito xp=2 | Estudo
no esaaa3 -1071 -1592 pequeno espirito xp=2 | Estudo
no esaaa4 -1148 -1636 pequeno espirito xp=2 | Estudo
no esaaa5 -1234 -1668 pequeno espirito xp=2 | Estudo
no esaaad1 -978 -1416 pequeno espirito regen=0.08 | Respiração
no esaaad2 -1064 -1448 pequeno espirito regen=0.08 | Respiração
no esaaad3 -1141 -1492 pequeno espirito regen=0.08 | Respiração
no esaaad4 -1209 -1549 pequeno espirito regen=0.08 | Respiração
no esaaad5 -1269 -1618 pequeno espirito regen=0.08 | Respiração
no esaaax -1324 -1694 chave espirito xp_mais=50,regen_mais=100,vida_mais=-20 | Monge Iluminado | 50% mais XP para o nível e regeneração 2×; 20% menos vida máxima
no esaab1 -873 -1483 pequeno espirito xp=2 | Estudo
no esaab2 -867 -1574 pequeno espirito xp=2 | Estudo
no esaab3 -874 -1662 pequeno espirito xp=2 | Estudo
no esaab4 -898 -1748 pequeno espirito xp=2 | Estudo
no esaab5 -935 -1831 pequeno espirito xp=2 | Estudo
no esaabd1 -934 -1472 pequeno espirito regen=0.08 | Respiração
no esaabd2 -971 -1555 pequeno espirito regen=0.08 | Respiração
no esaabd3 -995 -1641 pequeno espirito regen=0.08 | Respiração
no esaabd4 -1002 -1729 pequeno espirito regen=0.08 | Respiração
no esaabd5 -996 -1820 pequeno espirito regen=0.08 | Respiração
no esaabx -981 -1913 notavel espirito ativa=5 | Meditação | Ativa (L3): 8 s regenerando 3% da vida por segundo; recarga 50 s
no esab1 -360 -1151 pequeno espirito xp=2 | Estudo
no esab2 -308 -1236 pequeno espirito xp=2 | Estudo
no esab3 -277 -1325 pequeno espirito xp=2 | Estudo
no esab4 -270 -1420 pequeno espirito xp=2 | Estudo
no esab5 -284 -1519 pequeno espirito xp=2 | Estudo
no esabd1 -452 -1169 pequeno espirito regen=0.08 | Respiração
no esabd2 -466 -1268 pequeno espirito regen=0.08 | Respiração
no esabd3 -459 -1363 pequeno espirito regen=0.08 | Respiração
no esabd4 -428 -1452 pequeno espirito regen=0.08 | Respiração
no esabd5 -376 -1537 pequeno espirito regen=0.08 | Respiração
no esabx -311 -1620 notavel espirito xp=15 | Ladrão de Almas
no esaba1 -334 -1711 pequeno espirito xp=2 | Estudo
no esaba2 -364 -1797 pequeno espirito xp=2 | Estudo
no esaba3 -406 -1876 pequeno espirito xp=2 | Estudo
no esaba4 -461 -1945 pequeno espirito xp=2 | Estudo
no esaba5 -529 -2007 pequeno espirito xp=2 | Estudo
no esabad1 -385 -1677 pequeno espirito regen=0.08 | Respiração
no esabad2 -453 -1739 pequeno espirito regen=0.08 | Respiração
no esabad3 -508 -1808 pequeno espirito regen=0.08 | Respiração
no esabad4 -550 -1887 pequeno espirito regen=0.08 | Respiração
no esabad5 -580 -1973 pequeno espirito regen=0.08 | Respiração
no esabax -603 -2064 notavel espirito xp=10,sede=3 | Colecionador de Almas
no esabb1 -263 -1700 pequeno espirito xp=2 | Estudo
no esabb2 -223 -1783 pequeno espirito xp=2 | Estudo
no esabb3 -197 -1868 pequeno espirito xp=2 | Estudo
no esabb4 -187 -1956 pequeno espirito xp=2 | Estudo
no esabb5 -191 -2047 pequeno espirito xp=2 | Estudo
no esabbd1 -323 -1713 pequeno espirito regen=0.08 | Respiração
no esabbd2 -327 -1804 pequeno espirito regen=0.08 | Respiração
no esabbd3 -317 -1892 pequeno espirito regen=0.08 | Respiração
no esabbd4 -291 -1977 pequeno espirito regen=0.08 | Respiração
no esabbd5 -251 -2060 pequeno espirito regen=0.08 | Respiração
no esabbx -203 -2140 chave espirito xp_mais=40,vida_mais=-15 | Mente Aberta | 40% mais XP para o nível; 15% menos vida máxima
no esb1 108 -704 pequeno espirito xp=2 | Estudo
no esb2 206 -739 pequeno espirito xp=2 | Estudo
no esb3 287 -793 pequeno espirito xp=2 | Estudo
no esb4 348 -868 pequeno espirito xp=2 | Estudo
no esb5 391 -963 pequeno espirito xp=2 | Estudo
no esbd1 34 -785 pequeno espirito regen=0.08 | Respiração
no esbd2 77 -880 pequeno espirito regen=0.08 | Respiração
no esbd3 138 -955 pequeno espirito regen=0.08 | Respiração
no esbd4 219 -1009 pequeno espirito regen=0.08 | Respiração
no esbd5 317 -1044 pequeno espirito regen=0.08 | Respiração
no esbx 425 -1068 notavel espirito regen=0.3 | Respiração do Monge
no esba1 452 -1169 pequeno espirito xp=2 | Estudo
no esba2 466 -1268 pequeno espirito xp=2 | Estudo
no esba3 459 -1363 pequeno espirito xp=2 | Estudo
no esba4 428 -1452 pequeno espirito xp=2 | Estudo
no esba5 376 -1537 pequeno espirito xp=2 | Estudo
no esbad1 360 -1151 pequeno espirito regen=0.08 | Respiração
no esbad2 308 -1236 pequeno espirito regen=0.08 | Respiração
no esbad3 277 -1325 pequeno espirito regen=0.08 | Respiração
no esbad4 270 -1420 pequeno espirito regen=0.08 | Respiração
no esbad5 284 -1519 pequeno espirito regen=0.08 | Respiração
no esbax 311 -1620 notavel espirito regen=0.4 | Contemplação
no esbaa1 323 -1713 pequeno espirito xp=2 | Estudo
no esbaa2 327 -1804 pequeno espirito xp=2 | Estudo
no esbaa3 317 -1892 pequeno espirito xp=2 | Estudo
no esbaa4 291 -1977 pequeno espirito xp=2 | Estudo
no esbaa5 251 -2060 pequeno espirito xp=2 | Estudo
no esbaad1 263 -1700 pequeno espirito regen=0.08 | Respiração
no esbaad2 223 -1783 pequeno espirito regen=0.08 | Respiração
no esbaad3 197 -1868 pequeno espirito regen=0.08 | Respiração
no esbaad4 187 -1956 pequeno espirito regen=0.08 | Respiração
no esbaad5 191 -2047 pequeno espirito regen=0.08 | Respiração
no esbaax 203 -2140 chave espirito elo_irmaos=1,vida_mais=-10 | Elo de Irmãos | No Ko-op, metade da sua cura vai para o parceiro; 10% menos vida própria
no esbab1 385 -1677 pequeno espirito xp=2 | Estudo
no esbab2 453 -1739 pequeno espirito xp=2 | Estudo
no esbab3 508 -1808 pequeno espirito xp=2 | Estudo
no esbab4 550 -1887 pequeno espirito xp=2 | Estudo
no esbab5 580 -1973 pequeno espirito xp=2 | Estudo
no esbabd1 334 -1711 pequeno espirito regen=0.08 | Respiração
no esbabd2 364 -1797 pequeno espirito regen=0.08 | Respiração
no esbabd3 406 -1876 pequeno espirito regen=0.08 | Respiração
no esbabd4 461 -1945 pequeno espirito regen=0.08 | Respiração
no esbabd5 529 -2007 pequeno espirito regen=0.08 | Respiração
no esbabx 603 -2064 notavel espirito regen=0.6 | Fonte
no esbb1 529 -1083 pequeno espirito xp=2 | Estudo
no esbb2 625 -1109 pequeno espirito xp=2 | Estudo
no esbb3 710 -1153 pequeno espirito xp=2 | Estudo
no esbb4 780 -1216 pequeno espirito xp=2 | Estudo
no esbb5 837 -1298 pequeno espirito xp=2 | Estudo
no esbbd1 476 -1160 pequeno espirito regen=0.08 | Respiração
no esbbd2 533 -1242 pequeno espirito regen=0.08 | Respiração
no esbbd3 603 -1305 pequeno espirito regen=0.08 | Respiração
no esbbd4 688 -1349 pequeno espirito regen=0.08 | Respiração
no esbbd5 784 -1375 pequeno espirito regen=0.08 | Respiração
no esbbx 888 -1390 notavel espirito defesa=4,regen=0.2 | Calma
no esbba1 934 -1472 pequeno espirito xp=2 | Estudo
no esbba2 971 -1555 pequeno espirito xp=2 | Estudo
no esbba3 995 -1641 pequeno espirito xp=2 | Estudo
no esbba4 1002 -1729 pequeno espirito xp=2 | Estudo
no esbba5 996 -1820 pequeno espirito xp=2 | Estudo
no esbbad1 873 -1483 pequeno espirito regen=0.08 | Respiração
no esbbad2 867 -1574 pequeno espirito regen=0.08 | Respiração
no esbbad3 874 -1662 pequeno espirito regen=0.08 | Respiração
no esbbad4 898 -1748 pequeno espirito regen=0.08 | Respiração
no esbbad5 935 -1831 pequeno espirito regen=0.08 | Respiração
no esbbax 981 -1913 notavel espirito ativa=6 | Exibir-se | Ativa (L3): o dobro de XP por 15 s; recarga 60 s
no esbbb1 978 -1416 pequeno espirito xp=2 | Estudo
no esbbb2 1064 -1448 pequeno espirito xp=2 | Estudo
no esbbb3 1141 -1492 pequeno espirito xp=2 | Estudo
no esbbb4 1209 -1549 pequeno espirito xp=2 | Estudo
no esbbb5 1269 -1618 pequeno espirito xp=2 | Estudo
no esbbbd1 943 -1466 pequeno espirito regen=0.08 | Respiração
no esbbbd2 1003 -1535 pequeno espirito regen=0.08 | Respiração
no esbbbd3 1071 -1592 pequeno espirito regen=0.08 | Respiração
no esbbbd4 1148 -1636 pequeno espirito regen=0.08 | Respiração
no esbbbd5 1234 -1668 pequeno espirito regen=0.08 | Respiração
no esbbbx 1324 -1694 chave espirito regen_mais=150,dano_mais=-20 | Ascese | Regeneração 2,5×; 20% menos dano causado
no esla1 -259 -1120 pequeno espirito regen=0.08 | Respiração
no esla2 -87 -1147 pequeno espirito xp=2 | Estudo
no esla3 87 -1147 pequeno espirito regen=0.08 | Respiração
no esla4 259 -1120 pequeno espirito xp=2 | Estudo
no eslaa1 -706 -1491 pequeno espirito regen=0.08 | Respiração
no eslaa2 -512 -1568 pequeno espirito xp=2 | Estudo
no eslab1 -104 -1647 pequeno espirito regen=0.08 | Respiração
no eslab2 104 -1647 pequeno espirito xp=2 | Estudo
no eslba1 512 -1568 pequeno espirito regen=0.08 | Respiração
no eslba2 706 -1491 pequeno espirito xp=2 | Estudo
no eslaaa1 -1157 -1812 pequeno espirito regen=0.08 | Respiração
no eslaab1 -795 -1997 pequeno espirito regen=0.08 | Respiração
no eslaba1 -405 -2112 pequeno espirito regen=0.08 | Respiração
no eslabb1 0 -2150 pequeno espirito regen=0.08 | Respiração
no eslbaa1 405 -2112 pequeno espirito regen=0.08 | Respiração
no eslbab1 795 -1997 pequeno espirito regen=0.08 | Respiração
no eslbba1 1157 -1812 pequeno espirito regen=0.08 | Respiração
no fu0 160 0 entrada furia - | Entrada: Fúria
entrada furia fu0
no fut1 247 52 pequeno furia dano=3 | Força
no fut2 333 90 pequeno furia dano=3 | Força
no fut3 420 104 pequeno furia dano=3 | Força
no fut4 507 90 pequeno furia dano=3 | Força
no fut5 593 52 pequeno furia dano=3 | Força
no futd1 247 -52 pequeno furia dano_combo=4 | Ritmo
no futd2 333 -90 pequeno furia dano_combo=4 | Ritmo
no futd3 420 -104 pequeno furia dano_combo=4 | Ritmo
no futd4 507 -90 pequeno furia dano_combo=4 | Ritmo
no futd5 593 -52 pequeno furia dano_combo=4 | Ritmo
no futx 680 0 notavel furia dano=6 | Ímpeto
no fua1 785 -34 pequeno furia dano_combo=4 | Ritmo
no fua2 880 -77 pequeno furia dano_combo=4 | Ritmo
no fua3 955 -138 pequeno furia dano_combo=4 | Ritmo
no fua4 1009 -219 pequeno furia dano_combo=4 | Ritmo
no fua5 1044 -317 pequeno furia dano_combo=4 | Ritmo
no fuad1 704 -108 pequeno furia dano_especial=4 | Técnica
no fuad2 739 -206 pequeno furia dano_especial=4 | Técnica
no fuad3 793 -287 pequeno furia dano_especial=4 | Técnica
no fuad4 868 -348 pequeno furia dano_especial=4 | Técnica
no fuad5 963 -391 pequeno furia dano_especial=4 | Técnica
no fuax 1068 -425 notavel furia dano_combo=10 | Ritmo de Batalha
no fuaa1 1160 -476 pequeno furia dano_combo=4 | Ritmo
no fuaa2 1242 -533 pequeno furia dano_combo=4 | Ritmo
no fuaa3 1305 -603 pequeno furia dano_combo=4 | Ritmo
no fuaa4 1349 -688 pequeno furia dano_combo=4 | Ritmo
no fuaa5 1375 -784 pequeno furia dano_combo=4 | Ritmo
no fuaad1 1083 -529 pequeno furia dano_especial=4 | Técnica
no fuaad2 1109 -625 pequeno furia dano_especial=4 | Técnica
no fuaad3 1153 -710 pequeno furia dano_especial=4 | Técnica
no fuaad4 1216 -780 pequeno furia dano_especial=4 | Técnica
no fuaad5 1298 -837 pequeno furia dano_especial=4 | Técnica
no fuaax 1390 -888 notavel furia adrenalina=20 | Adrenalina | Depois de apanhar, +20% de dano por 3 s
no fuaaa1 1466 -943 pequeno furia dano_combo=4 | Ritmo
no fuaaa2 1535 -1003 pequeno furia dano_combo=4 | Ritmo
no fuaaa3 1592 -1071 pequeno furia dano_combo=4 | Ritmo
no fuaaa4 1636 -1148 pequeno furia dano_combo=4 | Ritmo
no fuaaa5 1668 -1234 pequeno furia dano_combo=4 | Ritmo
no fuaaad1 1416 -978 pequeno furia dano_especial=4 | Técnica
no fuaaad2 1448 -1064 pequeno furia dano_especial=4 | Técnica
no fuaaad3 1492 -1141 pequeno furia dano_especial=4 | Técnica
no fuaaad4 1549 -1209 pequeno furia dano_especial=4 | Técnica
no fuaaad5 1618 -1269 pequeno furia dano_especial=4 | Técnica
no fuaaax 1694 -1324 chave furia furia_sem_fim=1,recebido_mais=15 | Fúria Sem Fim | Cada acerto do combo +2% de dano (até +40%), zera ao apanhar; 15% mais dano recebido
no fuaab1 1483 -873 pequeno furia dano_combo=4 | Ritmo
no fuaab2 1574 -867 pequeno furia dano_combo=4 | Ritmo
no fuaab3 1662 -874 pequeno furia dano_combo=4 | Ritmo
no fuaab4 1748 -898 pequeno furia dano_combo=4 | Ritmo
no fuaab5 1831 -935 pequeno furia dano_combo=4 | Ritmo
no fuaabd1 1472 -934 pequeno furia dano_especial=4 | Técnica
no fuaabd2 1555 -971 pequeno furia dano_especial=4 | Técnica
no fuaabd3 1641 -995 pequeno furia dano_especial=4 | Técnica
no fuaabd4 1729 -1002 pequeno furia dano_especial=4 | Técnica
no fuaabd5 1820 -996 pequeno furia dano_especial=4 | Técnica
no fuaabx 1913 -981 notavel furia ativa=7 | Fúria Desperta | Ativa (L3): 8 s com 50% mais dano; recarga 45 s
no fuab1 1151 -360 pequeno furia dano_combo=4 | Ritmo
no fuab2 1236 -308 pequeno furia dano_combo=4 | Ritmo
no fuab3 1325 -277 pequeno furia dano_combo=4 | Ritmo
no fuab4 1420 -270 pequeno furia dano_combo=4 | Ritmo
no fuab5 1519 -284 pequeno furia dano_combo=4 | Ritmo
no fuabd1 1169 -452 pequeno furia dano_especial=4 | Técnica
no fuabd2 1268 -466 pequeno furia dano_especial=4 | Técnica
no fuabd3 1363 -459 pequeno furia dano_especial=4 | Técnica
no fuabd4 1452 -428 pequeno furia dano_especial=4 | Técnica
no fuabd5 1537 -376 pequeno furia dano_especial=4 | Técnica
no fuabx 1620 -311 notavel furia dano_combo=12 | Encadear
no fuaba1 1711 -334 pequeno furia dano_combo=4 | Ritmo
no fuaba2 1797 -364 pequeno furia dano_combo=4 | Ritmo
no fuaba3 1876 -406 pequeno furia dano_combo=4 | Ritmo
no fuaba4 1945 -461 pequeno furia dano_combo=4 | Ritmo
no fuaba5 2007 -529 pequeno furia dano_combo=4 | Ritmo
no fuabad1 1677 -385 pequeno furia dano_especial=4 | Técnica
no fuabad2 1739 -453 pequeno furia dano_especial=4 | Técnica
no fuabad3 1808 -508 pequeno furia dano_especial=4 | Técnica
no fuabad4 1887 -550 pequeno furia dano_especial=4 | Técnica
no fuabad5 1973 -580 pequeno furia dano_especial=4 | Técnica
no fuabax 2064 -603 notavel furia dano_combo=20 | Avalanche
no fuabb1 1700 -263 pequeno furia dano_combo=4 | Ritmo
no fuabb2 1783 -223 pequeno furia dano_combo=4 | Ritmo
no fuabb3 1868 -197 pequeno furia dano_combo=4 | Ritmo
no fuabb4 1956 -187 pequeno furia dano_combo=4 | Ritmo
no fuabb5 2047 -191 pequeno furia dano_combo=4 | Ritmo
no fuabbd1 1713 -323 pequeno furia dano_especial=4 | Técnica
no fuabbd2 1804 -327 pequeno furia dano_especial=4 | Técnica
no fuabbd3 1892 -317 pequeno furia dano_especial=4 | Técnica
no fuabbd4 1977 -291 pequeno furia dano_especial=4 | Técnica
no fuabbd5 2060 -251 pequeno furia dano_especial=4 | Técnica
no fuabbx 2140 -203 chave furia dano_mais=25,recebido_mais=25 | Berserker | 25% mais dano causado; 25% mais dano recebido
no fub1 704 108 pequeno furia dano_combo=4 | Ritmo
no fub2 739 206 pequeno furia dano_combo=4 | Ritmo
no fub3 793 287 pequeno furia dano_combo=4 | Ritmo
no fub4 868 348 pequeno furia dano_combo=4 | Ritmo
no fub5 963 391 pequeno furia dano_combo=4 | Ritmo
no fubd1 785 34 pequeno furia dano_especial=4 | Técnica
no fubd2 880 77 pequeno furia dano_especial=4 | Técnica
no fubd3 955 138 pequeno furia dano_especial=4 | Técnica
no fubd4 1009 219 pequeno furia dano_especial=4 | Técnica
no fubd5 1044 317 pequeno furia dano_especial=4 | Técnica
no fubx 1068 425 notavel furia dano_especial=10 | Técnica Apurada
no fuba1 1169 452 pequeno furia dano_combo=4 | Ritmo
no fuba2 1268 466 pequeno furia dano_combo=4 | Ritmo
no fuba3 1363 459 pequeno furia dano_combo=4 | Ritmo
no fuba4 1452 428 pequeno furia dano_combo=4 | Ritmo
no fuba5 1537 376 pequeno furia dano_combo=4 | Ritmo
no fubad1 1151 360 pequeno furia dano_especial=4 | Técnica
no fubad2 1236 308 pequeno furia dano_especial=4 | Técnica
no fubad3 1325 277 pequeno furia dano_especial=4 | Técnica
no fubad4 1420 270 pequeno furia dano_especial=4 | Técnica
no fubad5 1519 284 pequeno furia dano_especial=4 | Técnica
no fubax 1620 311 notavel furia cacador=25 | Caçador de Demônios | +25% de dano em Onis, Tarkatas e demônios
no fubaa1 1713 323 pequeno furia dano_combo=4 | Ritmo
no fubaa2 1804 327 pequeno furia dano_combo=4 | Ritmo
no fubaa3 1892 317 pequeno furia dano_combo=4 | Ritmo
no fubaa4 1977 291 pequeno furia dano_combo=4 | Ritmo
no fubaa5 2060 251 pequeno furia dano_combo=4 | Ritmo
no fubaad1 1700 263 pequeno furia dano_especial=4 | Técnica
no fubaad2 1783 223 pequeno furia dano_especial=4 | Técnica
no fubaad3 1868 197 pequeno furia dano_especial=4 | Técnica
no fubaad4 1956 187 pequeno furia dano_especial=4 | Técnica
no fubaad5 2047 191 pequeno furia dano_especial=4 | Técnica
no fubaax 2140 203 chave furia carniceiro=1,roubo_mais=-100 | Carniceiro | A barra de fatality enche 2× e a fatality cura 30%; sem roubo de vida
no fubab1 1677 385 pequeno furia dano_combo=4 | Ritmo
no fubab2 1739 453 pequeno furia dano_combo=4 | Ritmo
no fubab3 1808 508 pequeno furia dano_combo=4 | Ritmo
no fubab4 1887 550 pequeno furia dano_combo=4 | Ritmo
no fubab5 1973 580 pequeno furia dano_combo=4 | Ritmo
no fubabd1 1711 334 pequeno furia dano_especial=4 | Técnica
no fubabd2 1797 364 pequeno furia dano_especial=4 | Técnica
no fubabd3 1876 406 pequeno furia dano_especial=4 | Técnica
no fubabd4 1945 461 pequeno furia dano_especial=4 | Técnica
no fubabd5 2007 529 pequeno furia dano_especial=4 | Técnica
no fubabx 2064 603 notavel furia cacador=35 | Exorcista
no fubb1 1083 529 pequeno furia dano_combo=4 | Ritmo
no fubb2 1109 625 pequeno furia dano_combo=4 | Ritmo
no fubb3 1153 710 pequeno furia dano_combo=4 | Ritmo
no fubb4 1216 780 pequeno furia dano_combo=4 | Ritmo
no fubb5 1298 837 pequeno furia dano_combo=4 | Ritmo
no fubbd1 1160 476 pequeno furia dano_especial=4 | Técnica
no fubbd2 1242 533 pequeno furia dano_especial=4 | Técnica
no fubbd3 1305 603 pequeno furia dano_especial=4 | Técnica
no fubbd4 1349 688 pequeno furia dano_especial=4 | Técnica
no fubbd5 1375 784 pequeno furia dano_especial=4 | Técnica
no fubbx 1390 888 notavel furia dano_especial=15 | Mestre dos Especiais
no fubba1 1472 934 pequeno furia dano_combo=4 | Ritmo
no fubba2 1555 971 pequeno furia dano_combo=4 | Ritmo
no fubba3 1641 995 pequeno furia dano_combo=4 | Ritmo
no fubba4 1729 1002 pequeno furia dano_combo=4 | Ritmo
no fubba5 1820 996 pequeno furia dano_combo=4 | Ritmo
no fubbad1 1483 873 pequeno furia dano_especial=4 | Técnica
no fubbad2 1574 867 pequeno furia dano_especial=4 | Técnica
no fubbad3 1662 874 pequeno furia dano_especial=4 | Técnica
no fubbad4 1748 898 pequeno furia dano_especial=4 | Técnica
no fubbad5 1831 935 pequeno furia dano_especial=4 | Técnica
no fubbax 1913 981 notavel furia ativa=8 | Grito de Guerra | Ativa (L3): 10 s com +25% de dano e 20% menos dano recebido, nos dois jogadores no Ko-op; recarga 60 s
no fubbb1 1416 978 pequeno furia dano_combo=4 | Ritmo
no fubbb2 1448 1064 pequeno furia dano_combo=4 | Ritmo
no fubbb3 1492 1141 pequeno furia dano_combo=4 | Ritmo
no fubbb4 1549 1209 pequeno furia dano_combo=4 | Ritmo
no fubbb5 1618 1269 pequeno furia dano_combo=4 | Ritmo
no fubbbd1 1466 943 pequeno furia dano_especial=4 | Técnica
no fubbbd2 1535 1003 pequeno furia dano_especial=4 | Técnica
no fubbbd3 1592 1071 pequeno furia dano_especial=4 | Técnica
no fubbbd4 1636 1148 pequeno furia dano_especial=4 | Técnica
no fubbbd5 1668 1234 pequeno furia dano_especial=4 | Técnica
no fubbbx 1694 1324 chave furia dano_especial=50,dano_combo=-20 | Arte Perfeita | +50% de dano dos especiais; -20% de dano de combo
no fula1 1120 -259 pequeno furia dano_especial=4 | Técnica
no fula2 1147 -87 pequeno furia dano_combo=4 | Ritmo
no fula3 1147 87 pequeno furia dano_especial=4 | Técnica
no fula4 1120 259 pequeno furia dano_combo=4 | Ritmo
no fulaa1 1491 -706 pequeno furia dano_especial=4 | Técnica
no fulaa2 1568 -512 pequeno furia dano_combo=4 | Ritmo
no fulab1 1647 -104 pequeno furia dano_especial=4 | Técnica
no fulab2 1647 104 pequeno furia dano_combo=4 | Ritmo
no fulba1 1568 512 pequeno furia dano_especial=4 | Técnica
no fulba2 1491 706 pequeno furia dano_combo=4 | Ritmo
no fulaaa1 1812 -1157 pequeno furia dano_especial=4 | Técnica
no fulaab1 1997 -795 pequeno furia dano_especial=4 | Técnica
no fulaba1 2112 -405 pequeno furia dano_especial=4 | Técnica
no fulabb1 2150 0 pequeno furia dano_especial=4 | Técnica
no fulbaa1 2112 405 pequeno furia dano_especial=4 | Técnica
no fulbab1 1997 795 pequeno furia dano_especial=4 | Técnica
no fulbba1 1812 1157 pequeno furia dano_especial=4 | Técnica
no pe0 0 160 entrada pedra - | Entrada: Pedra
entrada pedra pe0
no pet1 -52 247 pequeno pedra vida=4 | Vigor
no pet2 -90 333 pequeno pedra vida=4 | Vigor
no pet3 -104 420 pequeno pedra vida=4 | Vigor
no pet4 -90 507 pequeno pedra vida=4 | Vigor
no pet5 -52 593 pequeno pedra vida=4 | Vigor
no petd1 52 247 pequeno pedra defesa=2 | Couraça
no petd2 90 333 pequeno pedra defesa=2 | Couraça
no petd3 104 420 pequeno pedra defesa=2 | Couraça
no petd4 90 507 pequeno pedra defesa=2 | Couraça
no petd5 52 593 pequeno pedra defesa=2 | Couraça
no petx 0 680 notavel pedra vida=8,defesa=3 | Rocha
no pea1 34 785 pequeno pedra vida=4 | Vigor
no pea2 77 880 pequeno pedra vida=4 | Vigor
no pea3 138 955 pequeno pedra vida=4 | Vigor
no pea4 219 1009 pequeno pedra vida=4 | Vigor
no pea5 317 1044 pequeno pedra vida=4 | Vigor
no pead1 108 704 pequeno pedra defesa=2 | Couraça
no pead2 206 739 pequeno pedra defesa=2 | Couraça
no pead3 287 793 pequeno pedra defesa=2 | Couraça
no pead4 348 868 pequeno pedra defesa=2 | Couraça
no pead5 391 963 pequeno pedra defesa=2 | Couraça
no peax 425 1068 notavel pedra muralha=50 | Muralha | 50% menos dano dos chefes
no peaa1 476 1160 pequeno pedra vida=4 | Vigor
no peaa2 533 1242 pequeno pedra vida=4 | Vigor
no peaa3 603 1305 pequeno pedra vida=4 | Vigor
no peaa4 688 1349 pequeno pedra vida=4 | Vigor
no peaa5 784 1375 pequeno pedra vida=4 | Vigor
no peaad1 529 1083 pequeno pedra defesa=2 | Couraça
no peaad2 625 1109 pequeno pedra defesa=2 | Couraça
no peaad3 710 1153 pequeno pedra defesa=2 | Couraça
no peaad4 780 1216 pequeno pedra defesa=2 | Couraça
no peaad5 837 1298 pequeno pedra defesa=2 | Couraça
no peaax 888 1390 notavel pedra vida=10 | Bastião
no peaaa1 943 1466 pequeno pedra vida=4 | Vigor
no peaaa2 1003 1535 pequeno pedra vida=4 | Vigor
no peaaa3 1071 1592 pequeno pedra vida=4 | Vigor
no peaaa4 1148 1636 pequeno pedra vida=4 | Vigor
no peaaa5 1234 1668 pequeno pedra vida=4 | Vigor
no peaaad1 978 1416 pequeno pedra defesa=2 | Couraça
no peaaad2 1064 1448 pequeno pedra defesa=2 | Couraça
no peaaad3 1141 1492 pequeno pedra defesa=2 | Couraça
no peaaad4 1209 1549 pequeno pedra defesa=2 | Couraça
no peaaad5 1269 1618 pequeno pedra defesa=2 | Couraça
no peaaax 1324 1694 chave pedra imortal=1 | Imortal | Um golpe que mataria deixa com 1 de vida; volta a cada sala
no peaab1 873 1483 pequeno pedra vida=4 | Vigor
no peaab2 867 1574 pequeno pedra vida=4 | Vigor
no peaab3 874 1662 pequeno pedra vida=4 | Vigor
no peaab4 898 1748 pequeno pedra vida=4 | Vigor
no peaab5 935 1831 pequeno pedra vida=4 | Vigor
no peaabd1 934 1472 pequeno pedra defesa=2 | Couraça
no peaabd2 971 1555 pequeno pedra defesa=2 | Couraça
no peaabd3 995 1641 pequeno pedra defesa=2 | Couraça
no peaabd4 1002 1729 pequeno pedra defesa=2 | Couraça
no peaabd5 996 1820 pequeno pedra defesa=2 | Couraça
no peaabx 981 1913 notavel pedra ativa=3 | Pele de Ferro | Ativa (L3): 6 s com 70% menos dano recebido; recarga 45 s
no peab1 360 1151 pequeno pedra vida=4 | Vigor
no peab2 308 1236 pequeno pedra vida=4 | Vigor
no peab3 277 1325 pequeno pedra vida=4 | Vigor
no peab4 270 1420 pequeno pedra vida=4 | Vigor
no peab5 284 1519 pequeno pedra vida=4 | Vigor
no peabd1 452 1169 pequeno pedra defesa=2 | Couraça
no peabd2 466 1268 pequeno pedra defesa=2 | Couraça
no peabd3 459 1363 pequeno pedra defesa=2 | Couraça
no peabd4 428 1452 pequeno pedra defesa=2 | Couraça
no peabd5 376 1537 pequeno pedra defesa=2 | Couraça
no peabx 311 1620 notavel pedra regen=0.3,pele_fechada=200 | Pele Fechada | Regenera 0,3% da vida por segundo; +200% depois de 5 s sem apanhar
no peaba1 334 1711 pequeno pedra vida=4 | Vigor
no peaba2 364 1797 pequeno pedra vida=4 | Vigor
no peaba3 406 1876 pequeno pedra vida=4 | Vigor
no peaba4 461 1945 pequeno pedra vida=4 | Vigor
no peaba5 529 2007 pequeno pedra vida=4 | Vigor
no peabad1 385 1677 pequeno pedra defesa=2 | Couraça
no peabad2 453 1739 pequeno pedra defesa=2 | Couraça
no peabad3 508 1808 pequeno pedra defesa=2 | Couraça
no peabad4 550 1887 pequeno pedra defesa=2 | Couraça
no peabad5 580 1973 pequeno pedra defesa=2 | Couraça
no peabax 603 2064 notavel pedra regen=0.3,vida=6 | Pedra Viva
no peabb1 263 1700 pequeno pedra vida=4 | Vigor
no peabb2 223 1783 pequeno pedra vida=4 | Vigor
no peabb3 197 1868 pequeno pedra vida=4 | Vigor
no peabb4 187 1956 pequeno pedra vida=4 | Vigor
no peabb5 191 2047 pequeno pedra vida=4 | Vigor
no peabbd1 323 1713 pequeno pedra defesa=2 | Couraça
no peabbd2 327 1804 pequeno pedra defesa=2 | Couraça
no peabbd3 317 1892 pequeno pedra defesa=2 | Couraça
no peabbd4 291 1977 pequeno pedra defesa=2 | Couraça
no peabbd5 251 2060 pequeno pedra defesa=2 | Couraça
no peabbx 203 2140 chave pedra vida_mais=30,dano_mais=-15 | Coração de Pedra | 30% mais vida máxima; 15% menos dano causado
no peb1 -108 704 pequeno pedra vida=4 | Vigor
no peb2 -206 739 pequeno pedra vida=4 | Vigor
no peb3 -287 793 pequeno pedra vida=4 | Vigor
no peb4 -348 868 pequeno pedra vida=4 | Vigor
no peb5 -391 963 pequeno pedra vida=4 | Vigor
no pebd1 -34 785 pequeno pedra defesa=2 | Couraça
no pebd2 -77 880 pequeno pedra defesa=2 | Couraça
no pebd3 -138 955 pequeno pedra defesa=2 | Couraça
no pebd4 -219 1009 pequeno pedra defesa=2 | Couraça
no pebd5 -317 1044 pequeno pedra defesa=2 | Couraça
no pebx -425 1068 notavel pedra defesa=6 | Couraça Grossa
no peba1 -452 1169 pequeno pedra vida=4 | Vigor
no peba2 -466 1268 pequeno pedra vida=4 | Vigor
no peba3 -459 1363 pequeno pedra vida=4 | Vigor
no peba4 -428 1452 pequeno pedra vida=4 | Vigor
no peba5 -376 1537 pequeno pedra vida=4 | Vigor
no pebad1 -360 1151 pequeno pedra defesa=2 | Couraça
no pebad2 -308 1236 pequeno pedra defesa=2 | Couraça
no pebad3 -277 1325 pequeno pedra defesa=2 | Couraça
no pebad4 -270 1420 pequeno pedra defesa=2 | Couraça
no pebad5 -284 1519 pequeno pedra defesa=2 | Couraça
no pebax -311 1620 notavel pedra defesa=8 | Escudo de Ferro
no pebaa1 -323 1713 pequeno pedra vida=4 | Vigor
no pebaa2 -327 1804 pequeno pedra vida=4 | Vigor
no pebaa3 -317 1892 pequeno pedra vida=4 | Vigor
no pebaa4 -291 1977 pequeno pedra vida=4 | Vigor
no pebaa5 -251 2060 pequeno pedra vida=4 | Vigor
no pebaad1 -263 1700 pequeno pedra defesa=2 | Couraça
no pebaad2 -223 1783 pequeno pedra defesa=2 | Couraça
no pebaad3 -197 1868 pequeno pedra defesa=2 | Couraça
no pebaad4 -187 1956 pequeno pedra defesa=2 | Couraça
no pebaad5 -191 2047 pequeno pedra defesa=2 | Couraça
no pebaax -203 2140 chave pedra recebido_mais=-40,dano_mais=-25 | Pele de Pedra | 40% menos dano recebido; 25% menos dano causado
no pebab1 -385 1677 pequeno pedra vida=4 | Vigor
no pebab2 -453 1739 pequeno pedra vida=4 | Vigor
no pebab3 -508 1808 pequeno pedra vida=4 | Vigor
no pebab4 -550 1887 pequeno pedra vida=4 | Vigor
no pebab5 -580 1973 pequeno pedra vida=4 | Vigor
no pebabd1 -334 1711 pequeno pedra defesa=2 | Couraça
no pebabd2 -364 1797 pequeno pedra defesa=2 | Couraça
no pebabd3 -406 1876 pequeno pedra defesa=2 | Couraça
no pebabd4 -461 1945 pequeno pedra defesa=2 | Couraça
no pebabd5 -529 2007 pequeno pedra defesa=2 | Couraça
no pebabx -603 2064 notavel pedra defesa=10 | Inabalável
no pebb1 -529 1083 pequeno pedra vida=4 | Vigor
no pebb2 -625 1109 pequeno pedra vida=4 | Vigor
no pebb3 -710 1153 pequeno pedra vida=4 | Vigor
no pebb4 -780 1216 pequeno pedra vida=4 | Vigor
no pebb5 -837 1298 pequeno pedra vida=4 | Vigor
no pebbd1 -476 1160 pequeno pedra defesa=2 | Couraça
no pebbd2 -533 1242 pequeno pedra defesa=2 | Couraça
no pebbd3 -603 1305 pequeno pedra defesa=2 | Couraça
no pebbd4 -688 1349 pequeno pedra defesa=2 | Couraça
no pebbd5 -784 1375 pequeno pedra defesa=2 | Couraça
no pebbx -888 1390 notavel pedra vida=8,regen=0.1 | Raízes
no pebba1 -934 1472 pequeno pedra vida=4 | Vigor
no pebba2 -971 1555 pequeno pedra vida=4 | Vigor
no pebba3 -995 1641 pequeno pedra vida=4 | Vigor
no pebba4 -1002 1729 pequeno pedra vida=4 | Vigor
no pebba5 -996 1820 pequeno pedra vida=4 | Vigor
no pebbad1 -873 1483 pequeno pedra defesa=2 | Couraça
no pebbad2 -867 1574 pequeno pedra defesa=2 | Couraça
no pebbad3 -874 1662 pequeno pedra defesa=2 | Couraça
no pebbad4 -898 1748 pequeno pedra defesa=2 | Couraça
no pebbad5 -935 1831 pequeno pedra defesa=2 | Couraça
no pebbax -981 1913 notavel pedra ativa=4 | Segundo Fôlego | Ativa (L3): cura 30% da vida na hora; recarga 60 s
no pebbb1 -978 1416 pequeno pedra vida=4 | Vigor
no pebbb2 -1064 1448 pequeno pedra vida=4 | Vigor
no pebbb3 -1141 1492 pequeno pedra vida=4 | Vigor
no pebbb4 -1209 1549 pequeno pedra vida=4 | Vigor
no pebbb5 -1269 1618 pequeno pedra vida=4 | Vigor
no pebbbd1 -943 1466 pequeno pedra defesa=2 | Couraça
no pebbbd2 -1003 1535 pequeno pedra defesa=2 | Couraça
no pebbbd3 -1071 1592 pequeno pedra defesa=2 | Couraça
no pebbbd4 -1148 1636 pequeno pedra defesa=2 | Couraça
no pebbbd5 -1234 1668 pequeno pedra defesa=2 | Couraça
no pebbbx -1324 1694 chave pedra recebido_mais=-25,regen_mais=-50 | Fortaleza | 25% menos dano recebido; regeneração pela metade
no pela1 259 1120 pequeno pedra defesa=2 | Couraça
no pela2 87 1147 pequeno pedra vida=4 | Vigor
no pela3 -87 1147 pequeno pedra defesa=2 | Couraça
no pela4 -259 1120 pequeno pedra vida=4 | Vigor
no pelaa1 706 1491 pequeno pedra defesa=2 | Couraça
no pelaa2 512 1568 pequeno pedra vida=4 | Vigor
no pelab1 104 1647 pequeno pedra defesa=2 | Couraça
no pelab2 -104 1647 pequeno pedra vida=4 | Vigor
no pelba1 -512 1568 pequeno pedra defesa=2 | Couraça
no pelba2 -706 1491 pequeno pedra vida=4 | Vigor
no pelaaa1 1157 1812 pequeno pedra defesa=2 | Couraça
no pelaab1 795 1997 pequeno pedra defesa=2 | Couraça
no pelaba1 405 2112 pequeno pedra defesa=2 | Couraça
no pelabb1 0 2150 pequeno pedra defesa=2 | Couraça
no pelbaa1 -405 2112 pequeno pedra defesa=2 | Couraça
no pelbab1 -795 1997 pequeno pedra defesa=2 | Couraça
no pelbba1 -1157 1812 pequeno pedra defesa=2 | Couraça
no sa0 -160 0 entrada sangue - | Entrada: Sangue
entrada sangue sa0
no sat1 -247 -52 pequeno sangue dano=3 | Força
no sat2 -333 -90 pequeno sangue dano=3 | Força
no sat3 -420 -104 pequeno sangue dano=3 | Força
no sat4 -507 -90 pequeno sangue dano=3 | Força
no sat5 -593 -52 pequeno sangue dano=3 | Força
no satd1 -247 52 pequeno sangue roubo=0.3 | Sanguessuga
no satd2 -333 90 pequeno sangue roubo=0.3 | Sanguessuga
no satd3 -420 104 pequeno sangue roubo=0.3 | Sanguessuga
no satd4 -507 90 pequeno sangue roubo=0.3 | Sanguessuga
no satd5 -593 52 pequeno sangue roubo=0.3 | Sanguessuga
no satx -680 0 notavel sangue dano=8 | Sede de Sangue
no saa1 -785 34 pequeno sangue dano=3 | Força
no saa2 -880 77 pequeno sangue dano=3 | Força
no saa3 -955 138 pequeno sangue dano=3 | Força
no saa4 -1009 219 pequeno sangue dano=3 | Força
no saa5 -1044 317 pequeno sangue dano=3 | Força
no saad1 -704 108 pequeno sangue roubo=0.3 | Sanguessuga
no saad2 -739 206 pequeno sangue roubo=0.3 | Sanguessuga
no saad3 -793 287 pequeno sangue roubo=0.3 | Sanguessuga
no saad4 -868 348 pequeno sangue roubo=0.3 | Sanguessuga
no saad5 -963 391 pequeno sangue roubo=0.3 | Sanguessuga
no saax -1068 425 notavel sangue dano=6,golpe_final=20 | Lâmina Rubra
no saaa1 -1160 476 pequeno sangue dano=3 | Força
no saaa2 -1242 533 pequeno sangue dano=3 | Força
no saaa3 -1305 603 pequeno sangue dano=3 | Força
no saaa4 -1349 688 pequeno sangue dano=3 | Força
no saaa5 -1375 784 pequeno sangue dano=3 | Força
no saaad1 -1083 529 pequeno sangue roubo=0.3 | Sanguessuga
no saaad2 -1109 625 pequeno sangue roubo=0.3 | Sanguessuga
no saaad3 -1153 710 pequeno sangue roubo=0.3 | Sanguessuga
no saaad4 -1216 780 pequeno sangue roubo=0.3 | Sanguessuga
no saaad5 -1298 837 pequeno sangue roubo=0.3 | Sanguessuga
no saaax -1390 888 notavel sangue golpe_final=40 | Carrasco
no saaaa1 -1466 943 pequeno sangue dano=3 | Força
no saaaa2 -1535 1003 pequeno sangue dano=3 | Força
no saaaa3 -1592 1071 pequeno sangue dano=3 | Força
no saaaa4 -1636 1148 pequeno sangue dano=3 | Força
no saaaa5 -1668 1234 pequeno sangue dano=3 | Força
no saaaad1 -1416 978 pequeno sangue roubo=0.3 | Sanguessuga
no saaaad2 -1448 1064 pequeno sangue roubo=0.3 | Sanguessuga
no saaaad3 -1492 1141 pequeno sangue roubo=0.3 | Sanguessuga
no saaaad4 -1549 1209 pequeno sangue roubo=0.3 | Sanguessuga
no saaaad5 -1618 1269 pequeno sangue roubo=0.3 | Sanguessuga
no saaaax -1694 1324 chave sangue ultimo_suspiro=1 | Último Suspiro | Abaixo de 25% de vida, 60% mais dano; acima de 75%, 20% menos dano
no saaab1 -1483 873 pequeno sangue dano=3 | Força
no saaab2 -1574 867 pequeno sangue dano=3 | Força
no saaab3 -1662 874 pequeno sangue dano=3 | Força
no saaab4 -1748 898 pequeno sangue dano=3 | Força
no saaab5 -1831 935 pequeno sangue dano=3 | Força
no saaabd1 -1472 934 pequeno sangue roubo=0.3 | Sanguessuga
no saaabd2 -1555 971 pequeno sangue roubo=0.3 | Sanguessuga
no saaabd3 -1641 995 pequeno sangue roubo=0.3 | Sanguessuga
no saaabd4 -1729 1002 pequeno sangue roubo=0.3 | Sanguessuga
no saaabd5 -1820 996 pequeno sangue roubo=0.3 | Sanguessuga
no saaabx -1913 981 notavel sangue ativa=1 | Frenesi de Sangue | Ativa (L3): 8 s com +25% de dano e cura 10% do dano causado; recarga 40 s
no saab1 -1151 360 pequeno sangue dano=3 | Força
no saab2 -1236 308 pequeno sangue dano=3 | Força
no saab3 -1325 277 pequeno sangue dano=3 | Força
no saab4 -1420 270 pequeno sangue dano=3 | Força
no saab5 -1519 284 pequeno sangue dano=3 | Força
no saabd1 -1169 452 pequeno sangue roubo=0.3 | Sanguessuga
no saabd2 -1268 466 pequeno sangue roubo=0.3 | Sanguessuga
no saabd3 -1363 459 pequeno sangue roubo=0.3 | Sanguessuga
no saabd4 -1452 428 pequeno sangue roubo=0.3 | Sanguessuga
no saabd5 -1537 376 pequeno sangue roubo=0.3 | Sanguessuga
no saabx -1620 311 notavel sangue dano=10 | Fúria Vermelha
no saaba1 -1711 334 pequeno sangue dano=3 | Força
no saaba2 -1797 364 pequeno sangue dano=3 | Força
no saaba3 -1876 406 pequeno sangue dano=3 | Força
no saaba4 -1945 461 pequeno sangue dano=3 | Força
no saaba5 -2007 529 pequeno sangue dano=3 | Força
no saabad1 -1677 385 pequeno sangue roubo=0.3 | Sanguessuga
no saabad2 -1739 453 pequeno sangue roubo=0.3 | Sanguessuga
no saabad3 -1808 508 pequeno sangue roubo=0.3 | Sanguessuga
no saabad4 -1887 550 pequeno sangue roubo=0.3 | Sanguessuga
no saabad5 -1973 580 pequeno sangue roubo=0.3 | Sanguessuga
no saabax -2064 603 notavel sangue dano=15 | Massacre
no saabb1 -1700 263 pequeno sangue dano=3 | Força
no saabb2 -1783 223 pequeno sangue dano=3 | Força
no saabb3 -1868 197 pequeno sangue dano=3 | Força
no saabb4 -1956 187 pequeno sangue dano=3 | Força
no saabb5 -2047 191 pequeno sangue dano=3 | Força
no saabbd1 -1713 323 pequeno sangue roubo=0.3 | Sanguessuga
no saabbd2 -1804 327 pequeno sangue roubo=0.3 | Sanguessuga
no saabbd3 -1892 317 pequeno sangue roubo=0.3 | Sanguessuga
no saabbd4 -1977 291 pequeno sangue roubo=0.3 | Sanguessuga
no saabbd5 -2060 251 pequeno sangue roubo=0.3 | Sanguessuga
no saabbx -2140 203 chave sangue dano_mais=30,recebido_mais=20 | Fio da Navalha | 30% mais dano causado; 20% mais dano recebido
no sab1 -704 -108 pequeno sangue dano=3 | Força
no sab2 -739 -206 pequeno sangue dano=3 | Força
no sab3 -793 -287 pequeno sangue dano=3 | Força
no sab4 -868 -348 pequeno sangue dano=3 | Força
no sab5 -963 -391 pequeno sangue dano=3 | Força
no sabd1 -785 -34 pequeno sangue roubo=0.3 | Sanguessuga
no sabd2 -880 -77 pequeno sangue roubo=0.3 | Sanguessuga
no sabd3 -955 -138 pequeno sangue roubo=0.3 | Sanguessuga
no sabd4 -1009 -219 pequeno sangue roubo=0.3 | Sanguessuga
no sabd5 -1044 -317 pequeno sangue roubo=0.3 | Sanguessuga
no sabx -1068 -425 notavel sangue roubo=1.5 | Veias Abertas
no saba1 -1169 -452 pequeno sangue dano=3 | Força
no saba2 -1268 -466 pequeno sangue dano=3 | Força
no saba3 -1363 -459 pequeno sangue dano=3 | Força
no saba4 -1452 -428 pequeno sangue dano=3 | Força
no saba5 -1537 -376 pequeno sangue dano=3 | Força
no sabad1 -1151 -360 pequeno sangue roubo=0.3 | Sanguessuga
no sabad2 -1236 -308 pequeno sangue roubo=0.3 | Sanguessuga
no sabad3 -1325 -277 pequeno sangue roubo=0.3 | Sanguessuga
no sabad4 -1420 -270 pequeno sangue roubo=0.3 | Sanguessuga
no sabad5 -1519 -284 pequeno sangue roubo=0.3 | Sanguessuga
no sabax -1620 -311 notavel sangue roubo=2 | Vampiro
no sabaa1 -1713 -323 pequeno sangue dano=3 | Força
no sabaa2 -1804 -327 pequeno sangue dano=3 | Força
no sabaa3 -1892 -317 pequeno sangue dano=3 | Força
no sabaa4 -1977 -291 pequeno sangue dano=3 | Força
no sabaa5 -2060 -251 pequeno sangue dano=3 | Força
no sabaad1 -1700 -263 pequeno sangue roubo=0.3 | Sanguessuga
no sabaad2 -1783 -223 pequeno sangue roubo=0.3 | Sanguessuga
no sabaad3 -1868 -197 pequeno sangue roubo=0.3 | Sanguessuga
no sabaad4 -1956 -187 pequeno sangue roubo=0.3 | Sanguessuga
no sabaad5 -2047 -191 pequeno sangue roubo=0.3 | Sanguessuga
no sabaax -2140 -203 chave sangue roubo_mais=200,regen_mais=-100 | Pacto de Sangue | Roubo de vida 3×; a regeneração não funciona
no sabab1 -1677 -385 pequeno sangue dano=3 | Força
no sabab2 -1739 -453 pequeno sangue dano=3 | Força
no sabab3 -1808 -508 pequeno sangue dano=3 | Força
no sabab4 -1887 -550 pequeno sangue dano=3 | Força
no sabab5 -1973 -580 pequeno sangue dano=3 | Força
no sababd1 -1711 -334 pequeno sangue roubo=0.3 | Sanguessuga
no sababd2 -1797 -364 pequeno sangue roubo=0.3 | Sanguessuga
no sababd3 -1876 -406 pequeno sangue roubo=0.3 | Sanguessuga
no sababd4 -1945 -461 pequeno sangue roubo=0.3 | Sanguessuga
no sababd5 -2007 -529 pequeno sangue roubo=0.3 | Sanguessuga
no sababx -2064 -603 notavel sangue roubo=3 | Sanguessuga Maior
no sabb1 -1083 -529 pequeno sangue dano=3 | Força
no sabb2 -1109 -625 pequeno sangue dano=3 | Força
no sabb3 -1153 -710 pequeno sangue dano=3 | Força
no sabb4 -1216 -780 pequeno sangue dano=3 | Força
no sabb5 -1298 -837 pequeno sangue dano=3 | Força
no sabbd1 -1160 -476 pequeno sangue roubo=0.3 | Sanguessuga
no sabbd2 -1242 -533 pequeno sangue roubo=0.3 | Sanguessuga
no sabbd3 -1305 -603 pequeno sangue roubo=0.3 | Sanguessuga
no sabbd4 -1349 -688 pequeno sangue roubo=0.3 | Sanguessuga
no sabbd5 -1375 -784 pequeno sangue roubo=0.3 | Sanguessuga
no sabbx -1390 -888 notavel sangue sede=4 | Banquete
no sabba1 -1472 -934 pequeno sangue dano=3 | Força
no sabba2 -1555 -971 pequeno sangue dano=3 | Força
no sabba3 -1641 -995 pequeno sangue dano=3 | Força
no sabba4 -1729 -1002 pequeno sangue dano=3 | Força
no sabba5 -1820 -996 pequeno sangue dano=3 | Força
no sabbad1 -1483 -873 pequeno sangue roubo=0.3 | Sanguessuga
no sabbad2 -1574 -867 pequeno sangue roubo=0.3 | Sanguessuga
no sabbad3 -1662 -874 pequeno sangue roubo=0.3 | Sanguessuga
no sabbad4 -1748 -898 pequeno sangue roubo=0.3 | Sanguessuga
no sabbad5 -1831 -935 pequeno sangue roubo=0.3 | Sanguessuga
no sabbax -1913 -981 notavel sangue ativa=2 | Lâmina Faminta | Ativa (L3): 10 s em que inimigo fraco toma o dobro e matar cura 5%; recarga 45 s
no sabbb1 -1416 -978 pequeno sangue dano=3 | Força
no sabbb2 -1448 -1064 pequeno sangue dano=3 | Força
no sabbb3 -1492 -1141 pequeno sangue dano=3 | Força
no sabbb4 -1549 -1209 pequeno sangue dano=3 | Força
no sabbb5 -1618 -1269 pequeno sangue dano=3 | Força
no sabbbd1 -1466 -943 pequeno sangue roubo=0.3 | Sanguessuga
no sabbbd2 -1535 -1003 pequeno sangue roubo=0.3 | Sanguessuga
no sabbbd3 -1592 -1071 pequeno sangue roubo=0.3 | Sanguessuga
no sabbbd4 -1636 -1148 pequeno sangue roubo=0.3 | Sanguessuga
no sabbbd5 -1668 -1234 pequeno sangue roubo=0.3 | Sanguessuga
no sabbbx -1694 -1324 chave sangue roubo_mais=60,vida_mais=-15 | Sede Eterna | 60% mais roubo de vida; 15% menos vida máxima
no sala1 -1120 259 pequeno sangue roubo=0.3 | Sanguessuga
no sala2 -1147 87 pequeno sangue dano=3 | Força
no sala3 -1147 -87 pequeno sangue roubo=0.3 | Sanguessuga
no sala4 -1120 -259 pequeno sangue dano=3 | Força
no salaa1 -1491 706 pequeno sangue roubo=0.3 | Sanguessuga
no salaa2 -1568 512 pequeno sangue dano=3 | Força
no salab1 -1647 104 pequeno sangue roubo=0.3 | Sanguessuga
no salab2 -1647 -104 pequeno sangue dano=3 | Força
no salba1 -1568 -512 pequeno sangue roubo=0.3 | Sanguessuga
no salba2 -1491 -706 pequeno sangue dano=3 | Força
no salaaa1 -1812 1157 pequeno sangue roubo=0.3 | Sanguessuga
no salaab1 -1997 795 pequeno sangue roubo=0.3 | Sanguessuga
no salaba1 -2112 405 pequeno sangue roubo=0.3 | Sanguessuga
no salabb1 -2150 0 pequeno sangue roubo=0.3 | Sanguessuga
no salbaa1 -2112 -405 pequeno sangue roubo=0.3 | Sanguessuga
no salbab1 -1997 -795 pequeno sangue roubo=0.3 | Sanguessuga
no salbba1 -1812 -1157 pequeno sangue roubo=0.3 | Sanguessuga
no c1 163 -163 pequeno centro vida=3 | Caminho
no c2 163 163 pequeno centro vida=3 | Caminho
no c3 -163 163 pequeno centro vida=3 | Caminho
no c4 -163 -163 pequeno centro vida=3 | Caminho
no r1a 1457 -1581 pequeno espirito xp=2 | Estudo
no r1b 1581 -1457 pequeno furia dano_especial=4 | Técnica
no r2a 1581 1457 pequeno furia dano_combo=4 | Ritmo
no r2b 1457 1581 pequeno pedra defesa=2 | Couraça
no r3a -1457 1581 pequeno pedra vida=4 | Vigor
no r3b -1581 1457 pequeno sangue roubo=0.3 | Sanguessuga
no r4a -1581 -1457 pequeno sangue dano=3 | Força
no r4b -1457 -1581 pequeno espirito regen=0.08 | Respiração
liga es0 est1
liga est1 est2
liga est2 est3
liga est3 est4
liga est4 est5
liga est5 estx
liga es0 estd1
liga estd1 estd2
liga estd2 estd3
liga estd3 estd4
liga estd4 estd5
liga estd5 estx
liga estx esa1
liga esa1 esa2
liga esa2 esa3
liga esa3 esa4
liga esa4 esa5
liga esa5 esax
liga estx esad1
liga esad1 esad2
liga esad2 esad3
liga esad3 esad4
liga esad4 esad5
liga esad5 esax
liga esax esaa1
liga esaa1 esaa2
liga esaa2 esaa3
liga esaa3 esaa4
liga esaa4 esaa5
liga esaa5 esaax
liga esax esaad1
liga esaad1 esaad2
liga esaad2 esaad3
liga esaad3 esaad4
liga esaad4 esaad5
liga esaad5 esaax
liga esaax esaaa1
liga esaaa1 esaaa2
liga esaaa2 esaaa3
liga esaaa3 esaaa4
liga esaaa4 esaaa5
liga esaaa5 esaaax
liga esaax esaaad1
liga esaaad1 esaaad2
liga esaaad2 esaaad3
liga esaaad3 esaaad4
liga esaaad4 esaaad5
liga esaaad5 esaaax
liga esaax esaab1
liga esaab1 esaab2
liga esaab2 esaab3
liga esaab3 esaab4
liga esaab4 esaab5
liga esaab5 esaabx
liga esaax esaabd1
liga esaabd1 esaabd2
liga esaabd2 esaabd3
liga esaabd3 esaabd4
liga esaabd4 esaabd5
liga esaabd5 esaabx
liga esax esab1
liga esab1 esab2
liga esab2 esab3
liga esab3 esab4
liga esab4 esab5
liga esab5 esabx
liga esax esabd1
liga esabd1 esabd2
liga esabd2 esabd3
liga esabd3 esabd4
liga esabd4 esabd5
liga esabd5 esabx
liga esabx esaba1
liga esaba1 esaba2
liga esaba2 esaba3
liga esaba3 esaba4
liga esaba4 esaba5
liga esaba5 esabax
liga esabx esabad1
liga esabad1 esabad2
liga esabad2 esabad3
liga esabad3 esabad4
liga esabad4 esabad5
liga esabad5 esabax
liga esabx esabb1
liga esabb1 esabb2
liga esabb2 esabb3
liga esabb3 esabb4
liga esabb4 esabb5
liga esabb5 esabbx
liga esabx esabbd1
liga esabbd1 esabbd2
liga esabbd2 esabbd3
liga esabbd3 esabbd4
liga esabbd4 esabbd5
liga esabbd5 esabbx
liga estx esb1
liga esb1 esb2
liga esb2 esb3
liga esb3 esb4
liga esb4 esb5
liga esb5 esbx
liga estx esbd1
liga esbd1 esbd2
liga esbd2 esbd3
liga esbd3 esbd4
liga esbd4 esbd5
liga esbd5 esbx
liga esbx esba1
liga esba1 esba2
liga esba2 esba3
liga esba3 esba4
liga esba4 esba5
liga esba5 esbax
liga esbx esbad1
liga esbad1 esbad2
liga esbad2 esbad3
liga esbad3 esbad4
liga esbad4 esbad5
liga esbad5 esbax
liga esbax esbaa1
liga esbaa1 esbaa2
liga esbaa2 esbaa3
liga esbaa3 esbaa4
liga esbaa4 esbaa5
liga esbaa5 esbaax
liga esbax esbaad1
liga esbaad1 esbaad2
liga esbaad2 esbaad3
liga esbaad3 esbaad4
liga esbaad4 esbaad5
liga esbaad5 esbaax
liga esbax esbab1
liga esbab1 esbab2
liga esbab2 esbab3
liga esbab3 esbab4
liga esbab4 esbab5
liga esbab5 esbabx
liga esbax esbabd1
liga esbabd1 esbabd2
liga esbabd2 esbabd3
liga esbabd3 esbabd4
liga esbabd4 esbabd5
liga esbabd5 esbabx
liga esbx esbb1
liga esbb1 esbb2
liga esbb2 esbb3
liga esbb3 esbb4
liga esbb4 esbb5
liga esbb5 esbbx
liga esbx esbbd1
liga esbbd1 esbbd2
liga esbbd2 esbbd3
liga esbbd3 esbbd4
liga esbbd4 esbbd5
liga esbbd5 esbbx
liga esbbx esbba1
liga esbba1 esbba2
liga esbba2 esbba3
liga esbba3 esbba4
liga esbba4 esbba5
liga esbba5 esbbax
liga esbbx esbbad1
liga esbbad1 esbbad2
liga esbbad2 esbbad3
liga esbbad3 esbbad4
liga esbbad4 esbbad5
liga esbbad5 esbbax
liga esbbx esbbb1
liga esbbb1 esbbb2
liga esbbb2 esbbb3
liga esbbb3 esbbb4
liga esbbb4 esbbb5
liga esbbb5 esbbbx
liga esbbx esbbbd1
liga esbbbd1 esbbbd2
liga esbbbd2 esbbbd3
liga esbbbd3 esbbbd4
liga esbbbd4 esbbbd5
liga esbbbd5 esbbbx
liga esax esla1
liga esla1 esla2
liga esla2 esla3
liga esla3 esla4
liga esla4 esbx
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
liga fu0 futd1
liga futd1 futd2
liga futd2 futd3
liga futd3 futd4
liga futd4 futd5
liga futd5 futx
liga futx fua1
liga fua1 fua2
liga fua2 fua3
liga fua3 fua4
liga fua4 fua5
liga fua5 fuax
liga futx fuad1
liga fuad1 fuad2
liga fuad2 fuad3
liga fuad3 fuad4
liga fuad4 fuad5
liga fuad5 fuax
liga fuax fuaa1
liga fuaa1 fuaa2
liga fuaa2 fuaa3
liga fuaa3 fuaa4
liga fuaa4 fuaa5
liga fuaa5 fuaax
liga fuax fuaad1
liga fuaad1 fuaad2
liga fuaad2 fuaad3
liga fuaad3 fuaad4
liga fuaad4 fuaad5
liga fuaad5 fuaax
liga fuaax fuaaa1
liga fuaaa1 fuaaa2
liga fuaaa2 fuaaa3
liga fuaaa3 fuaaa4
liga fuaaa4 fuaaa5
liga fuaaa5 fuaaax
liga fuaax fuaaad1
liga fuaaad1 fuaaad2
liga fuaaad2 fuaaad3
liga fuaaad3 fuaaad4
liga fuaaad4 fuaaad5
liga fuaaad5 fuaaax
liga fuaax fuaab1
liga fuaab1 fuaab2
liga fuaab2 fuaab3
liga fuaab3 fuaab4
liga fuaab4 fuaab5
liga fuaab5 fuaabx
liga fuaax fuaabd1
liga fuaabd1 fuaabd2
liga fuaabd2 fuaabd3
liga fuaabd3 fuaabd4
liga fuaabd4 fuaabd5
liga fuaabd5 fuaabx
liga fuax fuab1
liga fuab1 fuab2
liga fuab2 fuab3
liga fuab3 fuab4
liga fuab4 fuab5
liga fuab5 fuabx
liga fuax fuabd1
liga fuabd1 fuabd2
liga fuabd2 fuabd3
liga fuabd3 fuabd4
liga fuabd4 fuabd5
liga fuabd5 fuabx
liga fuabx fuaba1
liga fuaba1 fuaba2
liga fuaba2 fuaba3
liga fuaba3 fuaba4
liga fuaba4 fuaba5
liga fuaba5 fuabax
liga fuabx fuabad1
liga fuabad1 fuabad2
liga fuabad2 fuabad3
liga fuabad3 fuabad4
liga fuabad4 fuabad5
liga fuabad5 fuabax
liga fuabx fuabb1
liga fuabb1 fuabb2
liga fuabb2 fuabb3
liga fuabb3 fuabb4
liga fuabb4 fuabb5
liga fuabb5 fuabbx
liga fuabx fuabbd1
liga fuabbd1 fuabbd2
liga fuabbd2 fuabbd3
liga fuabbd3 fuabbd4
liga fuabbd4 fuabbd5
liga fuabbd5 fuabbx
liga futx fub1
liga fub1 fub2
liga fub2 fub3
liga fub3 fub4
liga fub4 fub5
liga fub5 fubx
liga futx fubd1
liga fubd1 fubd2
liga fubd2 fubd3
liga fubd3 fubd4
liga fubd4 fubd5
liga fubd5 fubx
liga fubx fuba1
liga fuba1 fuba2
liga fuba2 fuba3
liga fuba3 fuba4
liga fuba4 fuba5
liga fuba5 fubax
liga fubx fubad1
liga fubad1 fubad2
liga fubad2 fubad3
liga fubad3 fubad4
liga fubad4 fubad5
liga fubad5 fubax
liga fubax fubaa1
liga fubaa1 fubaa2
liga fubaa2 fubaa3
liga fubaa3 fubaa4
liga fubaa4 fubaa5
liga fubaa5 fubaax
liga fubax fubaad1
liga fubaad1 fubaad2
liga fubaad2 fubaad3
liga fubaad3 fubaad4
liga fubaad4 fubaad5
liga fubaad5 fubaax
liga fubax fubab1
liga fubab1 fubab2
liga fubab2 fubab3
liga fubab3 fubab4
liga fubab4 fubab5
liga fubab5 fubabx
liga fubax fubabd1
liga fubabd1 fubabd2
liga fubabd2 fubabd3
liga fubabd3 fubabd4
liga fubabd4 fubabd5
liga fubabd5 fubabx
liga fubx fubb1
liga fubb1 fubb2
liga fubb2 fubb3
liga fubb3 fubb4
liga fubb4 fubb5
liga fubb5 fubbx
liga fubx fubbd1
liga fubbd1 fubbd2
liga fubbd2 fubbd3
liga fubbd3 fubbd4
liga fubbd4 fubbd5
liga fubbd5 fubbx
liga fubbx fubba1
liga fubba1 fubba2
liga fubba2 fubba3
liga fubba3 fubba4
liga fubba4 fubba5
liga fubba5 fubbax
liga fubbx fubbad1
liga fubbad1 fubbad2
liga fubbad2 fubbad3
liga fubbad3 fubbad4
liga fubbad4 fubbad5
liga fubbad5 fubbax
liga fubbx fubbb1
liga fubbb1 fubbb2
liga fubbb2 fubbb3
liga fubbb3 fubbb4
liga fubbb4 fubbb5
liga fubbb5 fubbbx
liga fubbx fubbbd1
liga fubbbd1 fubbbd2
liga fubbbd2 fubbbd3
liga fubbbd3 fubbbd4
liga fubbbd4 fubbbd5
liga fubbbd5 fubbbx
liga fuax fula1
liga fula1 fula2
liga fula2 fula3
liga fula3 fula4
liga fula4 fubx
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
liga pe0 petd1
liga petd1 petd2
liga petd2 petd3
liga petd3 petd4
liga petd4 petd5
liga petd5 petx
liga petx pea1
liga pea1 pea2
liga pea2 pea3
liga pea3 pea4
liga pea4 pea5
liga pea5 peax
liga petx pead1
liga pead1 pead2
liga pead2 pead3
liga pead3 pead4
liga pead4 pead5
liga pead5 peax
liga peax peaa1
liga peaa1 peaa2
liga peaa2 peaa3
liga peaa3 peaa4
liga peaa4 peaa5
liga peaa5 peaax
liga peax peaad1
liga peaad1 peaad2
liga peaad2 peaad3
liga peaad3 peaad4
liga peaad4 peaad5
liga peaad5 peaax
liga peaax peaaa1
liga peaaa1 peaaa2
liga peaaa2 peaaa3
liga peaaa3 peaaa4
liga peaaa4 peaaa5
liga peaaa5 peaaax
liga peaax peaaad1
liga peaaad1 peaaad2
liga peaaad2 peaaad3
liga peaaad3 peaaad4
liga peaaad4 peaaad5
liga peaaad5 peaaax
liga peaax peaab1
liga peaab1 peaab2
liga peaab2 peaab3
liga peaab3 peaab4
liga peaab4 peaab5
liga peaab5 peaabx
liga peaax peaabd1
liga peaabd1 peaabd2
liga peaabd2 peaabd3
liga peaabd3 peaabd4
liga peaabd4 peaabd5
liga peaabd5 peaabx
liga peax peab1
liga peab1 peab2
liga peab2 peab3
liga peab3 peab4
liga peab4 peab5
liga peab5 peabx
liga peax peabd1
liga peabd1 peabd2
liga peabd2 peabd3
liga peabd3 peabd4
liga peabd4 peabd5
liga peabd5 peabx
liga peabx peaba1
liga peaba1 peaba2
liga peaba2 peaba3
liga peaba3 peaba4
liga peaba4 peaba5
liga peaba5 peabax
liga peabx peabad1
liga peabad1 peabad2
liga peabad2 peabad3
liga peabad3 peabad4
liga peabad4 peabad5
liga peabad5 peabax
liga peabx peabb1
liga peabb1 peabb2
liga peabb2 peabb3
liga peabb3 peabb4
liga peabb4 peabb5
liga peabb5 peabbx
liga peabx peabbd1
liga peabbd1 peabbd2
liga peabbd2 peabbd3
liga peabbd3 peabbd4
liga peabbd4 peabbd5
liga peabbd5 peabbx
liga petx peb1
liga peb1 peb2
liga peb2 peb3
liga peb3 peb4
liga peb4 peb5
liga peb5 pebx
liga petx pebd1
liga pebd1 pebd2
liga pebd2 pebd3
liga pebd3 pebd4
liga pebd4 pebd5
liga pebd5 pebx
liga pebx peba1
liga peba1 peba2
liga peba2 peba3
liga peba3 peba4
liga peba4 peba5
liga peba5 pebax
liga pebx pebad1
liga pebad1 pebad2
liga pebad2 pebad3
liga pebad3 pebad4
liga pebad4 pebad5
liga pebad5 pebax
liga pebax pebaa1
liga pebaa1 pebaa2
liga pebaa2 pebaa3
liga pebaa3 pebaa4
liga pebaa4 pebaa5
liga pebaa5 pebaax
liga pebax pebaad1
liga pebaad1 pebaad2
liga pebaad2 pebaad3
liga pebaad3 pebaad4
liga pebaad4 pebaad5
liga pebaad5 pebaax
liga pebax pebab1
liga pebab1 pebab2
liga pebab2 pebab3
liga pebab3 pebab4
liga pebab4 pebab5
liga pebab5 pebabx
liga pebax pebabd1
liga pebabd1 pebabd2
liga pebabd2 pebabd3
liga pebabd3 pebabd4
liga pebabd4 pebabd5
liga pebabd5 pebabx
liga pebx pebb1
liga pebb1 pebb2
liga pebb2 pebb3
liga pebb3 pebb4
liga pebb4 pebb5
liga pebb5 pebbx
liga pebx pebbd1
liga pebbd1 pebbd2
liga pebbd2 pebbd3
liga pebbd3 pebbd4
liga pebbd4 pebbd5
liga pebbd5 pebbx
liga pebbx pebba1
liga pebba1 pebba2
liga pebba2 pebba3
liga pebba3 pebba4
liga pebba4 pebba5
liga pebba5 pebbax
liga pebbx pebbad1
liga pebbad1 pebbad2
liga pebbad2 pebbad3
liga pebbad3 pebbad4
liga pebbad4 pebbad5
liga pebbad5 pebbax
liga pebbx pebbb1
liga pebbb1 pebbb2
liga pebbb2 pebbb3
liga pebbb3 pebbb4
liga pebbb4 pebbb5
liga pebbb5 pebbbx
liga pebbx pebbbd1
liga pebbbd1 pebbbd2
liga pebbbd2 pebbbd3
liga pebbbd3 pebbbd4
liga pebbbd4 pebbbd5
liga pebbbd5 pebbbx
liga peax pela1
liga pela1 pela2
liga pela2 pela3
liga pela3 pela4
liga pela4 pebx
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
liga sa0 satd1
liga satd1 satd2
liga satd2 satd3
liga satd3 satd4
liga satd4 satd5
liga satd5 satx
liga satx saa1
liga saa1 saa2
liga saa2 saa3
liga saa3 saa4
liga saa4 saa5
liga saa5 saax
liga satx saad1
liga saad1 saad2
liga saad2 saad3
liga saad3 saad4
liga saad4 saad5
liga saad5 saax
liga saax saaa1
liga saaa1 saaa2
liga saaa2 saaa3
liga saaa3 saaa4
liga saaa4 saaa5
liga saaa5 saaax
liga saax saaad1
liga saaad1 saaad2
liga saaad2 saaad3
liga saaad3 saaad4
liga saaad4 saaad5
liga saaad5 saaax
liga saaax saaaa1
liga saaaa1 saaaa2
liga saaaa2 saaaa3
liga saaaa3 saaaa4
liga saaaa4 saaaa5
liga saaaa5 saaaax
liga saaax saaaad1
liga saaaad1 saaaad2
liga saaaad2 saaaad3
liga saaaad3 saaaad4
liga saaaad4 saaaad5
liga saaaad5 saaaax
liga saaax saaab1
liga saaab1 saaab2
liga saaab2 saaab3
liga saaab3 saaab4
liga saaab4 saaab5
liga saaab5 saaabx
liga saaax saaabd1
liga saaabd1 saaabd2
liga saaabd2 saaabd3
liga saaabd3 saaabd4
liga saaabd4 saaabd5
liga saaabd5 saaabx
liga saax saab1
liga saab1 saab2
liga saab2 saab3
liga saab3 saab4
liga saab4 saab5
liga saab5 saabx
liga saax saabd1
liga saabd1 saabd2
liga saabd2 saabd3
liga saabd3 saabd4
liga saabd4 saabd5
liga saabd5 saabx
liga saabx saaba1
liga saaba1 saaba2
liga saaba2 saaba3
liga saaba3 saaba4
liga saaba4 saaba5
liga saaba5 saabax
liga saabx saabad1
liga saabad1 saabad2
liga saabad2 saabad3
liga saabad3 saabad4
liga saabad4 saabad5
liga saabad5 saabax
liga saabx saabb1
liga saabb1 saabb2
liga saabb2 saabb3
liga saabb3 saabb4
liga saabb4 saabb5
liga saabb5 saabbx
liga saabx saabbd1
liga saabbd1 saabbd2
liga saabbd2 saabbd3
liga saabbd3 saabbd4
liga saabbd4 saabbd5
liga saabbd5 saabbx
liga satx sab1
liga sab1 sab2
liga sab2 sab3
liga sab3 sab4
liga sab4 sab5
liga sab5 sabx
liga satx sabd1
liga sabd1 sabd2
liga sabd2 sabd3
liga sabd3 sabd4
liga sabd4 sabd5
liga sabd5 sabx
liga sabx saba1
liga saba1 saba2
liga saba2 saba3
liga saba3 saba4
liga saba4 saba5
liga saba5 sabax
liga sabx sabad1
liga sabad1 sabad2
liga sabad2 sabad3
liga sabad3 sabad4
liga sabad4 sabad5
liga sabad5 sabax
liga sabax sabaa1
liga sabaa1 sabaa2
liga sabaa2 sabaa3
liga sabaa3 sabaa4
liga sabaa4 sabaa5
liga sabaa5 sabaax
liga sabax sabaad1
liga sabaad1 sabaad2
liga sabaad2 sabaad3
liga sabaad3 sabaad4
liga sabaad4 sabaad5
liga sabaad5 sabaax
liga sabax sabab1
liga sabab1 sabab2
liga sabab2 sabab3
liga sabab3 sabab4
liga sabab4 sabab5
liga sabab5 sababx
liga sabax sababd1
liga sababd1 sababd2
liga sababd2 sababd3
liga sababd3 sababd4
liga sababd4 sababd5
liga sababd5 sababx
liga sabx sabb1
liga sabb1 sabb2
liga sabb2 sabb3
liga sabb3 sabb4
liga sabb4 sabb5
liga sabb5 sabbx
liga sabx sabbd1
liga sabbd1 sabbd2
liga sabbd2 sabbd3
liga sabbd3 sabbd4
liga sabbd4 sabbd5
liga sabbd5 sabbx
liga sabbx sabba1
liga sabba1 sabba2
liga sabba2 sabba3
liga sabba3 sabba4
liga sabba4 sabba5
liga sabba5 sabbax
liga sabbx sabbad1
liga sabbad1 sabbad2
liga sabbad2 sabbad3
liga sabbad3 sabbad4
liga sabbad4 sabbad5
liga sabbad5 sabbax
liga sabbx sabbb1
liga sabbb1 sabbb2
liga sabbb2 sabbb3
liga sabbb3 sabbb4
liga sabbb4 sabbb5
liga sabbb5 sabbbx
liga sabbx sabbbd1
liga sabbbd1 sabbbd2
liga sabbbd2 sabbbd3
liga sabbbd3 sabbbd4
liga sabbbd4 sabbbd5
liga sabbbd5 sabbbx
liga saax sala1
liga sala1 sala2
liga sala2 sala3
liga sala3 sala4
liga sala4 sabx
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
lutador 0 82 83 66 14 28 56 52 55 54 8 9 16 10 44 38 sangue
lutador 74 47 57 81 58 64 15 36 33 37 31 30 86 43 42 5 26 19 11 25 pedra
lutador 1 72 68 85 53 70 88 69 62 63 27 2 76 77 17 20 18 29 23 41 espirito
lutador 89 67 90 75 84 65 59 71 73 7 24 34 12 13 6 35 87 furia
)ARV";

        enum TipoNo : uint8_t { NoPequeno, NoNotavel, NoChave, NoEntrada };
        enum : int8_t { RegSangue, RegPedra, RegEspirito, RegFuria, RegCentro, RegCount = 4 };
        const char *const kRegioes[] = {"sangue", "pedra", "espirito", "furia", "centro"};
        const char *const kRegiaoNome[] = {"Sangue", "Pedra", "Espírito", "Fúria", "Centro"};
        struct No
        {
            std::string id, nome, texto; // texto: a descrição do arquivo (vazia: os efeitos por extenso, textoEf)
            std::vector<std::pair<const char *, double>> textoEf; // formato de kChavesEf e valor; traduzido ao mostrar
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
                    if (t[6] != "-")
                    {
                        std::istringstream es(t[6]);
                        for (std::string kv; std::getline(es, kv, ',');)
                        {
                            const size_t eq = kv.find('=');
                            const std::string k = kv.substr(0, eq);
                            if (k == "ativa") // habilidade ativa (L3): o número em kHabilidades, contado de 1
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
                                n.textoEf.push_back({c->texto, v});
                        }
                    }
                    const size_t bar2 = resto.find('|');
                    const auto apara = [](std::string s) { s.erase(0, s.find_first_not_of(" \t")); s.erase(s.find_last_not_of(" \t\r") + 1); return s; };
                    n.nome = apara(resto.substr(0, bar2));
                    n.texto = bar2 != std::string::npos ? apara(resto.substr(bar2 + 1)) : std::string();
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
                const char *sessao = std::getenv("MKSM_RPG_DIR"); // online: a árvore do anfitrião, ou a padrão (mksm_online.cpp)
                if (std::ifstream f((sessao && *sessao ? std::filesystem::path(sessao) : dir) / "arvore_rpg.txt"); f)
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
