// Ko-op online por lockstep (PLANO_ONLINE.md, O3): os dois PCs rodam o jogo inteiro, do boot, e trocam só os botões de
// cada quadro (quadro = leitura do controle 1). Só o runtime inclui este arquivo (fora do ps2_runtime.h, para não recompilar
// o código gerado).
#pragma once
#include <cstdint>
#include <functional>
#include <string>

namespace mksm_online
{
    // Lê MKSM_ONLINE (hospedar[:porta] ou entrar:<endereço>[:porta]); ligado, conecta antes de o jogo começar (bloqueia até
    // conectar), liga o modo determinístico (MKSM_DETERMINISTICO) e combina a hora fixa com o outro PC. Chamado antes de o jogo
    // ler as configurações, a árvore do RPG e os lutadores extras: no convidado, todos são os do anfitrião.
    // elf e cartao: o arquivo do jogo (o hash vai no aperto de mão) e a pasta do cartão de memória (o do anfitrião vai para o
    // convidado). espera: desenha o aviso na janela enquanto espera o outro PC (~30 vezes por segundo), põe `copiar` na área
    // de transferência (o código de convite ou de resposta) e devolve o texto colado com Ctrl+V ("" se nada), ou kTeclaSim
    // (Enter, X do controle) e kTeclaNao (Backspace, bola do controle).
    constexpr char kTeclaSim[] = "\x01", kTeclaNao[] = "\x02";
    using Espera = std::function<std::string(const char *aviso, const char *copiar)>;
    // spr e iop: o scratchpad e a RAM do IOP (entram na correção de dessincronia, com a RAM do EE e o estado do RPG).
    void iniciar(uint8_t *ee, uint8_t *spr, uint8_t *iop, const std::string &elf, const std::string &cartao, const Espera &espera);
    bool ativo();     // este jogo começou online (continua verdadeiro depois que a sessão acaba: o modo determinístico fica)
    bool emSessao();  // e o outro PC ainda está lá
    bool consertoMusica(); // o conserto do chiado (game_overrides_mksm.cpp) vale: sempre offline; online, se o outro PC também o tem
    void encerrar();  // ao fechar o jogo: solta a GameThread, avisa o outro PC e para a rede (PS2Runtime::run)
    // Modo determinístico (MKSM_DETERMINISTICO=1; o online liga sozinho): o que grava na RAM do jogo por fora tem de cair
    // num ponto fixo. Os textos traduzidos (mksm_idioma::aplicaJogo) saem da thread da janela e vêm para cá, chamado na
    // leitura do controle 1.
    bool deterministico();
    // Na leitura do controle 1, com os botões finais do jogador 1 (b1): textos traduzidos, tela de dificuldade, lutadores
    // liberados, widescreen e "em partida" (ps2_runtime.cpp, mksmQuadroDeterministico), num ponto fixo do jogo.
    void quadroFixo(uint16_t b1);
    bool anfitriao();
    // Na leitura do controle (ps2_pad.cpp), com data[2..7] = botões e analógicos do controle local: devolve em data[2..7] os
    // do jogador daquela porta neste quadro (controle 1 = anfitrião, controle 2 = convidado). A porta 0 avança o quadro:
    // manda o local para o outro PC e espera o dele.
    void controle(int port, uint8_t *data);
    // Ações da janela do RPG no online (pegar nó, refazer, trocar atalho): mudam o estado do RPG, que o jogo usa, então vão
    // na fila do lockstep junto com os botões e valem no mesmo quadro nos dois PCs. Sempre do jogador local.
    enum Acao : uint8_t { kAcaoNada = 0, kAcaoNo = 1, kAcaoRefazer = 2, kAcaoAtalho = 3 };
    void acao(Acao tipo, int a = 0, int b = 0);
    int jogadorLocal(); // 0 no anfitrião, 1 no convidado
    // Linha curta para a tela: ping, atraso, dessincronias ("" desligado).
    std::string status();
    std::string alerta(); // para o meio da tela: o outro saiu, a conexão caiu ou está sem resposta ("" se está tudo bem)
    // Aba Online da janela do F1 (O6): reinicia o jogo já no modo online, porque a sessão começa do boot nos dois PCs.
    // valor = "hospedar" ou "entrar" (o jogo reiniciado pede o código do anfitrião na tela de espera). Só volta se não
    // conseguir reiniciar (ou se estiver numa sessão). Depois que a sessão acaba, abre outra sem fechar o jogo.
    void reiniciar(const char *valor);
    // Ritmo do lockstep (O5), no VBlankStart do modo determinístico: quanto o próximo vblank espera a mais (este PC à frente
    // do outro) e se o jogo esperou os botões do outro desde o último (aí o relógio recomeça de agora, sem correr). atrasoNs:
    // quanto este vblank chegou atrasado (0 numa carga); atrasado sem ter esperado o outro, os dois pulam um quadro.
    int64_t ritmo(bool &esperou, int64_t atrasoNs);
    // Pulo de quadro combinado (O5): ainda há vblanks a passar de uma vez neste quadro? Com gasta, conta um que passou.
    bool pulo(bool gasta);
    bool autoteste();
}
