// Firewall do Windows no Ko-op online (PLANO_WINDOWS_ONLINE.md M6). Quem clica em "Cancelar" na pergunta do Windows ganha uma
// regra de bloqueio para este programa, e o Windows não pergunta de novo. O jogo confere as regras (sem precisar de
// administrador) e pede a liberação até ela valer. Fora do Windows, sempre liberado.
#pragma once

namespace mksm_firewall
{
    bool liberado();      // o UDP de fora chega neste programa, na rede em que o PC está? (sem como saber: true)
    void pedeLiberacao(); // a pergunta de administrador do Windows: troca as regras deste programa. Espera a resposta
    bool autoteste();
}
