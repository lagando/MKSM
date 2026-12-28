// Ponto de encontro do Ko-op online (PLANO_WINDOWS_ONLINE.md M7): leva os endereços do convidado até o anfitrião sem ninguém
// copiar e colar o código de resposta. Os dois jogos entram em serviços públicos de mensagens (MQTT 3.1.1, TCP 1883, sem
// conta), num assunto tirado da chave que vai dentro do código de convite; a mensagem vai cifrada (AES-128-CTR) e assinada
// (HMAC-SHA256) com essa chave, então só quem tem o convite lê ou escreve. Só serve para os dois se acharem: os botões do jogo
// vão direto de um PC ao outro. Sem internet ou com os serviços fora do ar, sobra o código de resposta na mão, como antes.
#pragma once
#include <array>
#include <cstdint>
#include <string>

namespace mksm_encontro
{
    using Chave = std::array<uint8_t, 16>; // zerada = sem ponto de encontro
    Chave sorteia();
    void comeca(const Chave &chave, bool anfitriao); // em segundo plano: não bloqueia, e tenta de novo até para()
    void publica(const std::string &texto);          // o que o outro lado deve receber (repetido até para())
    std::string recebe();                            // o último texto novo do outro lado ("" = nada de novo)
    int noAr();                                      // quantos serviços estão prontos agora
    void para();
    bool autoteste();
}
