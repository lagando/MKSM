#pragma once
#include <string>

// Idioma das telas do runtime (janela R3, árvore e HUD do RPG, painel da dificuldade). O texto do código é o português;
// as traduções são tabelas "<português> = <tradução>": a inglesa vem embutida e outras podem ficar em
// idioma_<código>.txt ao lado do mksm.ini (modelo em idioma_modelo.txt). Escolha: MKSM_IDIOMA no mksm.ini, senão o
// idioma do sistema. Só o runtime: os textos do próprio jogo estão nos dados do jogo.
namespace mksm_idioma
{
    const char *tr(const char *pt); // a tradução no idioma atual, ou o próprio texto
    const char *tr(const std::string &pt);
    int atual();
    int quantos();
    const char *nome(int idioma);   // "Português", "English"...
    const char *codigo(int idioma); // "pt", "en"... (o valor de MKSM_IDIOMA)
    void escolhe(int idioma);
}
