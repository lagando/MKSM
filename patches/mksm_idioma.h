#pragma once
#include <cstdint>
#include <string>

// Idioma das telas do runtime e dos textos do próprio jogo. Na pasta idiomas/ ao lado do mksm.ini, um arquivo por
// língua (<código>.txt) com linhas "<português> = <tradução>" (telas do runtime: menu R3, árvore e HUD do RPG) e
// "0x<número> = <texto>" (tabela de textos do jogo: falas, avisos, menus de texto). Embutidos: as telas em inglês, os
// textos do jogo em português e tudo em espanhol; os arquivos completam ou corrigem. Escolha: menu Gráfico ou MKSM_IDIOMA; sem ela,
// inglês. ARQUITETURA.md, "Idioma".
namespace mksm_idioma
{
    const char *tr(const char *pt); // a tradução no idioma atual, ou o próprio texto
    const char *tr(const std::string &pt);
    int atual();
    int quantos();
    const char *nome(int idioma);   // "English", "Português"...
    const char *codigo(int idioma); // "en", "pt"... (o valor de MKSM_IDIOMA)
    void escolhe(int idioma);
    // Textos do jogo (tabela [0x5E3768]) no idioma atual: as entradas traduzidas apontam para cópias em
    // 0x3F00000–0x4000000; o original fica e volta ao trocar. A cada quadro, na thread da janela.
    void aplicaJogo(uint8_t *rdram);
    // Troca o texto <num> do jogo por cima do idioma (nullptr volta ao do idioma). Ex.: o nome do lutador novo no HUD,
    // texto 0x67C + vaga emprestada (PLANO_LUTADORES_NOVOS.md L5).
    void sobrepoe(uint32_t num, const char *texto);
    // UTF-8 ("\n" escrito quebra a linha) -> bytes da fonte do jogo (Latin-1; ã e õ saem sem o til).
    std::string paraJogo(const std::string &utf8);
}
