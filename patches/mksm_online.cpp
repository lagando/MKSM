// Ko-op online por lockstep (PLANO_ONLINE.md, O3). Os dois PCs rodam o jogo do boot no modo determinístico
// (MKSM_DETERMINISTICO: vozes do SPU2 pelos ciclos do IOP, pulo de quadro só combinado, hora fixa) e trocam só os botões: o
// apertado no quadro k vale no quadro k + atraso nos dois PCs. Quadro = leitura do controle 1 (a mesma em qualquer
// velocidade). A cada 60 quadros os dois comparam um hash dos 32 MB do PS2 (uma fatia por quadro): diferente = dessincronia.
//
// MKSM_ONLINE=hospedar[:porta]          espera o convidado (UDP, porta padrão 47800)
// MKSM_ONLINE=entrar:<endereço>[:porta]  conecta no anfitrião (IPv4, IPv6 entre colchetes ou nome)
// MKSM_ONLINE_ATRASO=<quadros>           atraso de entrada mínimo (1 a 8; padrão 2), quem manda é o anfitrião; cada PC
//                                        sobe o seu sozinho com a ida e volta (O5)
//
// Quem entra por código não precisa devolver nada: os endereços do convidado chegam ao anfitrião pelo ponto de encontro
// (mksm_encontro.h). O registro do que aconteceu fica em online.log, ao lado do mksm.ini.
//
// Rede numa thread própria (manda de novo o que o outro não confirmou e responde mesmo durante uma carga, quando o jogo
// não lê o controle); o jogo espera na leitura do controle 1 até ter os botões do outro para aquele quadro.
#include "mksm_online.h"
#include "mksm_encontro.h"
#include "mksm_firewall.h"
#include "ps2x/iop/savestate_io.h"
#include "../mksm_idioma.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cerrno>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdarg>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <mutex>
#include <optional>
#include <random>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
using Sock = SOCKET;
static const Sock kSemSock = INVALID_SOCKET;
static void fechaSock(Sock s) { closesocket(s); }
#else
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <netdb.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
using Sock = int;
static const Sock kSemSock = -1;
static void fechaSock(Sock s) { close(s); }
#endif

namespace mksm_rpg { void useAbility(int player, int slot); bool takeNode(int player, int node); bool respec(int player); void setAbilitySlot(int player, int slot, int ability);
                     void saveState(ps2x::savestate::Writer &); void loadState(ps2x::savestate::Reader &); }
// ps2_runtime.cpp e ps2_pad.cpp
void mksmQuadroDeterministico(uint8_t *rdram, uint16_t b1, uint16_t b2, uint64_t quadro);
bool mksmWidescreen();
void mksmSetWidescreen(bool on);
extern std::atomic<uint16_t> g_padButtons[2];

namespace mksm_online
{
    namespace
    {
        using Relogio = std::chrono::steady_clock;
        constexpr uint32_t kProto = 8u; // 2: ações do RPG; 3: sessão e perfuração (convite); 4: ping e atraso; 5: correção de dessincronia; 6: pulo de quadro; 7: golpes emprestados (eventos e dano, 23/12); 8: nó da árvore com 2 bytes, árvore e lutadores do anfitrião, sala fechada (27/12)
        constexpr char kMagic[4] = {'M', 'K', 'O', 'N'};
        constexpr uint8_t kHello = 1u, kWelcome = 2u, kQuadros = 3u, kTchau = 4u, kMsgPede = 5u, kMsgParte = 6u, kMsgPronto = 7u, kFuro = 8u, kPing = 9u, kPong = 10u,
                          kPedeHashes = 11u, kHashesPag = 12u, kPagina = 13u, kPaginaOk = 14u, kResyncFim = 15u, kResyncPronto = 16u, kSalaFechada = 17u;
        constexpr size_t kTamParte = 1100u; // pedaço do pacote da sessão (cabe num pacote UDP sem fragmentar)
        constexpr uint32_t kAnel = 1024u;     // quadros guardados de cada lado
        constexpr uint32_t kPorPacote = 32u;  // botões não confirmados por pacote (pacote perdido não trava)
        constexpr uint32_t kHashCada = 60u;
        constexpr size_t kRamJogo = 32u * 1024u * 1024u;

        // Botões (2), analógicos dir. e esq. (4), ação do RPG (tipo, a, b; 0 = nenhuma) e marcas (bits 0-1: quantos vblanks
        // este PC quer passar de uma vez, porque está atrasado; os dois passam o maior dos dois pedidos: O5).
        constexpr size_t kEntrada = 10u;
        struct Entrada { uint8_t b[kEntrada] = {0xFF, 0xFF, 0x80, 0x80, 0x80, 0x80, 0, 0, 0, 0}; };

        // Palavras fora do hash: 0x771684 (contador que, no boot, uma rodada incrementa umas leituras antes da outra e que
        // depois volta a bater; nada mais muda com ele: medido em 22/12, PLANO_ONLINE.md O2).
        constexpr uint32_t kForaDoHash[] = {0x771684u};

        // Mesmo hash do medidor (mksm_determinismo.cpp): quatro faixas, ~1,5 ms nos 32 MB. No jogo, ele anda uma fatia por
        // quadro (1/60 da RAM, ~25 µs): os dois PCs passam pela mesma fatia no mesmo quadro, então o valor do fim confere do
        // mesmo jeito, sem um tranco de 1,5 ms a cada segundo na thread do jogo.
        struct HashRam
        {
            uint64_t h[4] = {0x9E3779B97F4A7C15ull, 0xC2B2AE3D27D4EB4Full, 0x165667B19E3779F9ull, 0x27D4EB2F165667C5ull};
            void fatia(const uint8_t *p, size_t de, size_t ate) // de e ate múltiplos de 32
            {
                uint8_t bloco[32];
                for (size_t i = de; i + 32 <= ate; i += 32)
                {
                    const uint8_t *b = p + i;
                    for (uint32_t fora : kForaDoHash)
                        if (fora >= i && fora < i + 32)
                        {
                            std::memcpy(bloco, p + i, 32), std::memset(bloco + (fora - i), 0, 4);
                            b = bloco;
                        }
                    for (int k = 0; k < 4; ++k)
                    {
                        uint64_t w;
                        std::memcpy(&w, b + k * 8, 8);
                        h[k] = (h[k] ^ w) * 0x100000001B3ull;
                        h[k] ^= h[k] >> 31;
                    }
                }
            }
            uint64_t fim() const { return h[0] ^ (h[1] * 3) ^ (h[2] * 5) ^ (h[3] * 7); }
        };
        // Anel de entradas por quadro: tem(k) só se o quadro k chegou (o número guardado confere).
        struct Anel
        {
            std::array<Entrada, kAnel> e{};
            std::array<uint32_t, kAnel> quadro{};
            bool tem(uint32_t k) const { return k != 0u && quadro[k % kAnel] == k; }
            void poe(uint32_t k, const Entrada &x) { e[k % kAnel] = x, quadro[k % kAnel] = k; }
            const Entrada &de(uint32_t k) const { return e[k % kAnel]; }
        };

        struct Estado
        {
            bool ativo = false, anfitriao = false;
            Sock sock = kSemSock;
            sockaddr_storage outro{};
            socklen_t outroLen = 0;
            uint32_t atraso = 2u;      // o nosso (O5: muda sozinho com a ida e volta; cada PC cuida do seu)
            uint32_t atrasoMin = 2u;   // o do anfitrião (MKSM_ONLINE_ATRASO): nenhum dos dois desce dele
            uint32_t atrasoDele = 2u;  // o do outro (1º byte dos pacotes de quadros)
            double voltaPior[2] = {0.0, 0.0}; // as duas piores idas e voltas desde o último ajuste do atraso
            uint32_t janelasCalmas = 0u;  // ajustes seguidos em que daria para baixar o atraso
            uint8_t *ee = nullptr;

            std::mutex m;
            std::condition_variable cv;
            Anel local, remoto;
            uint32_t quadro = 0u;      // última leitura do controle 1 (o quadro atual)
            uint32_t ultimoLocal = 0u; // maior quadro com entrada local
            uint32_t ackRemoto = 0u;   // o outro já tem todos os nossos até este
            uint32_t contiguoRemoto = 0u; // temos todos os do outro até este
            Entrada p1, p2;            // deste quadro
            HashRam hashAndando;       // o hash da janela de kHashCada quadros em curso (uma fatia por quadro)
            uint32_t hashQuadro = 0u;  // o nosso último hash e o do outro (quadro, valor)
            uint64_t hashValor = 0u;
            std::array<uint64_t, 64> meusHashes{};
            std::array<uint32_t, 64> meusHashesQuadro{};
            uint32_t dessinc = 0u, primeiraDessinc = 0u, hashesConferidos = 0u;
            Relogio::time_point ultimoPacote{}, inicio{};
            uint32_t ecoTs = 0u;
            Relogio::time_point ecoChegou{};
            double pingMs = 0.0;
            // Espera pelos botões do outro (O5): quadros que esperaram, a soma e a pior, na janela do relato de 10 s.
            uint32_t esperas = 0u;
            double esperaMs = 0.0, esperaPiorMs = 0.0;
            // Ritmo (O5): a folga do outro no último pacote (botões nossos que ele tinha além do quadro dele), quanto esticar
            // os próximos vblanks (este PC à frente) e se o jogo esperou o outro desde o último vblank.
            int folgaDele = 0;
            std::atomic<int64_t> esticaNs{0};
            std::atomic<bool> esperouVblank{false};
            std::atomic<uint32_t> esticados{0}; // vblanks esticados e o total, na janela do relato de 10 s
            std::atomic<int64_t> esticadoNs{0};
            // Pulo de quadro combinado (O5): o atraso deste PC no último vblank (0 se esperou o outro ou numa carga; vai no
            // próximo botão nosso), os vblanks que os dois ainda passam de uma vez neste quadro e quantos houve no relato.
            std::atomic<int64_t> atrasoNs{0};
            uint32_t pulos = 0u, pulados = 0u;
            bool caiu = false, saiu = false; // a sessão acabou; saiu = o outro fechou o jogo (senão, a conexão caiu)
            Relogio::time_point caiuEm{};
            std::atomic<bool> sair{false};
            std::thread rede;
            uint16_t btnsAntes[2] = {0xFFFFu, 0xFFFFu};
            std::deque<std::array<uint8_t, 3>> acoes; // ações locais do RPG à espera de um quadro
            uint64_t quadroFixo = 0u; // leituras do controle 1 no modo determinístico (relógio da tela de dificuldade)
            uint32_t sessao = 0u;     // número da sessão (código de convite)
            // Correção de dessincronia (O6): os dois param no quadro resyncEm, comparam a memória em páginas de 4 KB e o
            // anfitrião manda as diferentes.
            uint8_t *spr = nullptr, *iop = nullptr;
            uint32_t resyncEm = 0u, ultimoResync = 0u, correcoes = 0u;
            uint32_t resyncsSeguidos = 0u; // correções uma atrás da outra: os dois jogos não são iguais, e corrigir não resolve
            bool semCorrecao = false;
            bool soAnfitriao = false; // primeiras telas: o convidado não aperta nada
            bool dessincAberta = false;
            bool isoDiferente = false; // ELF do anfitrião diferente: avisa no canto (vai dessincronizar)
            bool consertoMusica = false; // os dois têm o conserto da música (a 2.2 não tem): ele muda a RAM do jogo, então vale nos dois ou em nenhum
            bool emResync = false;
            std::vector<uint64_t> hashesPag;      // deste PC, no quadro da correção
            std::vector<uint64_t> hashesOutro;    // (anfitrião) os do convidado
            std::vector<bool> temHashOutro;
            std::vector<uint32_t> paginasPendentes; // (anfitrião) as diferentes, ainda sem confirmação
            std::vector<bool> paginaConfirmada;   // por página global (anfitrião)
            std::vector<std::vector<uint8_t>> paginaChegando; // (convidado) dados por página global
            std::vector<uint8_t> pedacosChegados; // (convidado) bits dos 4 pedaços de cada página
            uint32_t totalFim = 0u;               // (convidado) quantas páginas o anfitrião mandou (0 = ainda não)
            bool prontoOutro = false;             // (anfitrião) o convidado aplicou
        };
        Estado g;
        // MKSM_ONLINE liga o modo determinístico já na carga do programa: os getenv dele ficam guardados em estáticos na
        // primeira chamada, e o IOP pode rodar antes do iniciar().
        [[maybe_unused]] const bool g_cedo = []
        {
            if (const char *v = std::getenv("MKSM_ONLINE"); v && *v)
            {
#if defined(_WIN32)
                _putenv_s("MKSM_DETERMINISTICO", "1");
#else
                setenv("MKSM_DETERMINISTICO", "1", 1);
#endif
            }
            return true;
        }();

        std::filesystem::path pastaIni()
        {
            const char *ini = std::getenv("MKSM_INI");
            return ini && *ini ? std::filesystem::path(ini).parent_path() : std::filesystem::path(".");
        }
        // Registro do online: na saída de erro, como o resto do runtime, e em online.log ao lado do mksm.ini (no Windows o jogo
        // não tem console, e é esse arquivo que o jogador manda quando não conecta). Cada sessão começa um arquivo novo.
        void loga(const char *fmt, ...)
        {
            char linha[1024];
            va_list a;
            va_start(a, fmt);
            std::vsnprintf(linha, sizeof(linha), fmt, a);
            va_end(a);
            std::fputs(linha, stderr);
            static std::mutex m;
            std::lock_guard<std::mutex> lock(m);
            static std::ofstream f(pastaIni() / "online.log", std::ios::trunc);
            const std::time_t agora = std::time(nullptr);
            char hora[16] = {};
            std::strftime(hora, sizeof(hora), "%H:%M:%S ", std::localtime(&agora));
            f << hora << linha << std::flush;
        }
        // Fim da sessão (sob g.m): o jogo segue só com o jogador deste PC.
        void encerraSessao(bool saiu)
        {
            if (!g.caiu)
                g.caiu = true, g.saiu = saiu, g.caiuEm = Relogio::now();
            g.cv.notify_all();
        }

        uint32_t agoraMs() { return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(Relogio::now() - g.inicio).count()); }

        uint64_t hashRam(const uint8_t *p, size_t n)
        {
            HashRam h;
            h.fatia(p, 0, n);
            return h.fim();
        }
        size_t inicioFatia(uint32_t i) { return kRamJogo / 32u * i / kHashCada * 32u; } // fatia i de kHashCada (i = kHashCada: o fim)

        // Pacotes: "MKON", tipo, campos em little-endian (o x86 e o ARM de hoje; o PS2 também).
        struct Escreve
        {
            uint8_t b[1400];
            size_t n = 0;
            template <typename T> void v(const T &x) { std::memcpy(b + n, &x, sizeof(T)), n += sizeof(T); }
            void raw(const void *p, size_t k) { std::memcpy(b + n, p, k), n += k; }
        };
        struct Le
        {
            const uint8_t *b;
            size_t n, at = 0;
            bool ok = true;
            template <typename T> T v()
            {
                T x{};
                if (at + sizeof(T) > n) return ok = false, x;
                std::memcpy(&x, b + at, sizeof(T)), at += sizeof(T);
                return x;
            }
            void raw(void *p, size_t k)
            {
                if (at + k > n) { ok = false, std::memset(p, 0, k); return; }
                std::memcpy(p, b + at, k), at += k;
            }
        };
        Escreve cabecalho(uint8_t tipo)
        {
            Escreve w;
            w.raw(kMagic, 4), w.v(tipo);
            return w;
        }

        bool mesmoEndereco(const sockaddr_storage &x, const sockaddr_storage &y) // e a mesma porta
        {
            if (x.ss_family != y.ss_family)
                return false;
            if (x.ss_family == AF_INET)
            {
                const auto &a = reinterpret_cast<const sockaddr_in &>(x), &b = reinterpret_cast<const sockaddr_in &>(y);
                return a.sin_port == b.sin_port && a.sin_addr.s_addr == b.sin_addr.s_addr;
            }
            const auto &a = reinterpret_cast<const sockaddr_in6 &>(x), &b = reinterpret_cast<const sockaddr_in6 &>(y);
            return a.sin6_port == b.sin6_port && std::memcmp(&a.sin6_addr, &b.sin6_addr, sizeof(a.sin6_addr)) == 0;
        }
        // Teste do ponto de encontro num PC só: MKSM_ONLINE_TESTE_NAT=1 joga fora o que vem de um endereço para onde este jogo
        // ainda não mandou nada, como fazem o roteador e o firewall de casa.
        const bool g_testeNat = std::getenv("MKSM_ONLINE_TESTE_NAT") != nullptr;
        std::vector<sockaddr_storage> g_jaMandei;
        bool jaMandei(const sockaddr_storage &a)
        {
            return std::any_of(g_jaMandei.begin(), g_jaMandei.end(), [&a](const sockaddr_storage &b) { return mesmoEndereco(a, b); });
        }
        void mandaPara(const Escreve &w, const sockaddr_storage &a, socklen_t len)
        {
            sendto(g.sock, reinterpret_cast<const char *>(w.b), static_cast<int>(w.n), 0, reinterpret_cast<const sockaddr *>(&a), len);
            if (g_testeNat && !jaMandei(a))
                g_jaMandei.push_back(a);
        }
        void manda(const Escreve &w)
        {
            if (g.sock != kSemSock && g.outroLen)
                mandaPara(w, g.outro, g.outroLen);
        }

        // Pacote de quadros (sob g.m): os nossos que o outro ainda não confirmou (até kPorPacote), o que já temos dele, o
        // último hash e o eco do relógio (ping).
        Escreve pacoteQuadros()
        {
            Escreve w = cabecalho(kQuadros);
            w.v(static_cast<uint8_t>(g.atraso)); // o nosso atraso (O5; no aperto de mão, o anfitrião usa o do convidado se o pronto se perder)
            w.v(g.resyncEm);                      // quadro marcado para corrigir dessincronia (O6; 0 = nenhum)
            const uint32_t ultimo = g.ultimoLocal;
            uint32_t primeiro = std::max(g.ackRemoto + 1u, ultimo >= kPorPacote ? ultimo - kPorPacote + 1u : 1u);
            if (primeiro > ultimo) primeiro = ultimo + 1u;
            const uint8_t n = static_cast<uint8_t>(ultimo + 1u - primeiro);
            w.v(primeiro), w.v(n);
            for (uint32_t k = primeiro; k < primeiro + n; ++k)
                w.raw(g.local.de(k).b, kEntrada);
            w.v(g.contiguoRemoto), w.v(g.hashQuadro), w.v(g.hashValor);
            const uint32_t idade = g.ecoTs ? static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(Relogio::now() - g.ecoChegou).count()) : 0u;
            w.v(agoraMs()), w.v(g.ecoTs), w.v(idade);
            return w;
        }

        // Um pacote de quadros do outro (sob g.m).
        void recebeQuadros(Le &r)
        {
            const uint8_t atrasoDele = r.v<uint8_t>(); // o atraso dele (O5: cada PC muda o seu)
            if (atrasoDele >= 1u && atrasoDele <= 8u)
                g.atrasoDele = atrasoDele;
            const uint32_t resync = r.v<uint32_t>();
            if (!g.anfitriao && resync != 0u && resync > g.quadro && resync != g.ultimoResync)
                g.resyncEm = resync; // o anfitrião marcou uma correção
            const uint32_t primeiro = r.v<uint32_t>();
            const uint8_t n = r.v<uint8_t>();
            Entrada e[256];
            for (uint32_t i = 0; i < n; ++i)
                r.raw(e[i].b, kEntrada);
            const uint32_t ack = r.v<uint32_t>(), hq = r.v<uint32_t>();
            const uint64_t hv = r.v<uint64_t>();
            const uint32_t ts = r.v<uint32_t>(), eco = r.v<uint32_t>(), idade = r.v<uint32_t>();
            if (!r.ok)
                return;
            for (uint32_t i = 0; i < n; ++i)
                if (primeiro + i > g.contiguoRemoto && primeiro + i <= g.contiguoRemoto + kAnel / 2u)
                    g.remoto.poe(primeiro + i, e[i]);
            while (g.remoto.tem(g.contiguoRemoto + 1u))
                ++g.contiguoRemoto;
            g.ackRemoto = std::max(g.ackRemoto, ack);
            // O último botão dele é o do quadro dele mais o atraso (o controle manda o pacote logo depois de cada leitura).
            g.folgaDele = static_cast<int>(static_cast<int64_t>(ack) - (static_cast<int64_t>(primeiro) + n - 1 - g.atrasoDele));
            if (hq != 0u)
            {
                const uint32_t slot = (hq / kHashCada) % 64u;
                if (g.meusHashesQuadro[slot] == hq)
                {
                    ++g.hashesConferidos;
                    if (g.meusHashes[slot] != hv && hq + 1u >= g.ultimoResync + kHashCada) // janela inteira depois da última correção
                    {
                        if (g.dessinc++ == 0u)
                            g.primeiraDessinc = hq;
                        if (!g.dessincAberta)
                            loga("[online] DESSINCRONIA no quadro %u (hash local %016llx, do outro %016llx)\n", hq,
                                         static_cast<unsigned long long>(g.meusHashes[slot]), static_cast<unsigned long long>(hv));
                        g.dessincAberta = true;
                        // o anfitrião marca a correção um segundo à frente (o convidado nunca está mais que o atraso adiante)
                        if (g.anfitriao && g.resyncEm == 0u && !g.semCorrecao && !std::getenv("MKSM_ONLINE_SEM_CORRECAO"))
                            g.resyncEm = g.quadro + std::max(g.atraso, g.atrasoDele) + 60u;
                    }
                    g.meusHashesQuadro[slot] = 0u; // conferido
                }
            }
            g.ecoTs = ts, g.ecoChegou = Relogio::now();
            if (eco != 0u)
            {
                const double rtt = static_cast<double>(agoraMs()) - eco - idade;
                if (rtt >= 0.0 && rtt < 5000.0)
                {
                    g.pingMs = g.pingMs == 0.0 ? rtt : g.pingMs * 0.9 + rtt * 0.1;
                    if (rtt > g.voltaPior[0])
                        g.voltaPior[1] = g.voltaPior[0], g.voltaPior[0] = rtt;
                    else if (rtt > g.voltaPior[1])
                        g.voltaPior[1] = rtt;
                }
            }
        }

        bool recebeSoquete(uint8_t *buf, size_t cap, size_t &n, sockaddr_storage &de, socklen_t &deLen, int esperaMs)
        {
#if defined(_WIN32)
            WSAPOLLFD p{g.sock, POLLRDNORM, 0};
            if (WSAPoll(&p, 1, esperaMs) <= 0)
                return false;
#else
            pollfd p{g.sock, POLLIN, 0};
            if (poll(&p, 1, esperaMs) <= 0)
                return false;
#endif
            deLen = sizeof(de);
            const auto k = recvfrom(g.sock, reinterpret_cast<char *>(buf), static_cast<int>(cap), 0, reinterpret_cast<sockaddr *>(&de), &deLen);
            if (k < 5 || std::memcmp(buf, kMagic, 4) != 0)
                return false;
            if (g_testeNat && !jaMandei(de))
                return false;
            n = static_cast<size_t>(k);
            return true;
        }

        // Teste da rede sem sudo (O5): MKSM_ONLINE_TESTE_REDE=<ida e volta ms>[,<variação ms>[,<perda %>]] nos dois jogos
        // segura cada pacote recebido por metade da ida e volta, mais um sorteio de até a variação, e descarta a perda pedida.
        // Com ";<ida e volta>[,<variação>[,<perda>]]@<s>", a rede muda para os valores de depois do ";" aos <s> segundos (a
        // internet que piora ou melhora no meio da partida: o atraso automático).
        struct FaseRede { double meia = 0.0, variacao = 0.0, perda = 0.0; };
        struct RedeTeste
        {
            FaseRede a, b;
            double trocaS = -1.0;
            bool ligado = false;
            Relogio::time_point inicio = Relogio::now();
            const FaseRede &agora() const { return trocaS >= 0.0 && Relogio::now() - inicio >= std::chrono::duration<double>(trocaS) ? b : a; }
        };
        bool leFaseRede(const char *v, FaseRede &f)
        {
            double volta = 0.0, var = 0.0, perda = 0.0;
            if (std::sscanf(v, "%lf,%lf,%lf", &volta, &var, &perda) < 1)
                return false;
            f.meia = std::max(0.0, volta / 2.0), f.variacao = std::max(0.0, var), f.perda = std::clamp(perda, 0.0, 100.0) / 100.0;
            loga("[online] teste de rede: ida e volta %.0f ms, variação %.0f ms, perda %.0f%%\n", volta, var, perda);
            return true;
        }
        const RedeTeste &redeTeste()
        {
            static const RedeTeste t = []
            {
                RedeTeste r;
                if (const char *v = std::getenv("MKSM_ONLINE_TESTE_REDE"); v && *v && leFaseRede(v, r.a))
                {
                    r.ligado = true;
                    if (const char *depois = std::strchr(v, ';'), *em = depois ? std::strchr(depois, '@') : nullptr; em && leFaseRede(depois + 1, r.b))
                        r.trocaS = std::atof(em + 1), loga("[online] teste de rede: a segunda a partir de %.0f s\n", r.trocaS);
                }
                return r;
            }();
            return t;
        }
        struct Retido { Relogio::time_point solta; std::vector<uint8_t> b; sockaddr_storage de{}; socklen_t deLen = 0; };
        std::vector<Retido> g_retidos; // uma thread recebe de cada vez (o aperto de mão termina antes da thread de rede)
        double sorteio() // 0..1; só o teste de rede usa (nada do jogo)
        {
            static uint64_t x = static_cast<uint64_t>(Relogio::now().time_since_epoch().count()) | 1u;
            x ^= x << 13, x ^= x >> 7, x ^= x << 17;
            return static_cast<double>(x >> 11) / 9007199254740992.0;
        }
        bool recebe(uint8_t *buf, size_t cap, size_t &n, sockaddr_storage &de, socklen_t &deLen, int esperaMs)
        {
            const RedeTeste &t = redeTeste();
            if (!t.ligado)
                return recebeSoquete(buf, cap, n, de, deLen, esperaMs);
            const auto fim = Relogio::now() + std::chrono::milliseconds(esperaMs);
            for (;;)
            {
                const auto agora = Relogio::now();
                auto it = std::min_element(g_retidos.begin(), g_retidos.end(), [](const Retido &a, const Retido &b) { return a.solta < b.solta; });
                if (it != g_retidos.end() && it->solta <= agora)
                {
                    n = std::min(cap, it->b.size());
                    std::memcpy(buf, it->b.data(), n);
                    de = it->de, deLen = it->deLen;
                    g_retidos.erase(it);
                    return true;
                }
                if (agora >= fim)
                    return false;
                const auto ate = it != g_retidos.end() && it->solta < fim ? it->solta : fim;
                Retido r;
                r.b.resize(2048);
                size_t k = 0;
                if (!recebeSoquete(r.b.data(), r.b.size(), k, r.de, r.deLen, static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(ate - agora).count()) + 1))
                    continue;
                const FaseRede &f = t.agora();
                if (sorteio() < f.perda)
                    continue; // perdido
                r.b.resize(k);
                r.solta = Relogio::now() + std::chrono::microseconds(static_cast<int64_t>((f.meia + sorteio() * f.variacao) * 1000.0));
                g_retidos.push_back(std::move(r));
            }
        }

        uint64_t hashBytes(const void *p, size_t n); // abaixo

        // ---- O6: correção de dessincronia ----
        // Memória comparada em páginas de 4 KB, numeradas em sequência: RAM do EE (32 MB), RAM do IOP (2 MB), scratchpad
        // (16 KB) e o estado do RPG (C++, serializado pelo mksm_rpg::saveState, em páginas no fim).
        constexpr size_t kPag = 4096u, kPedaco = 1024u;
        struct Regiao { uint8_t *p; size_t tam; };
        std::vector<uint8_t> g_rpgBuf; // estado do RPG serializado (só a GameThread mexe)
        std::vector<Regiao> regioes()
        {
            std::vector<Regiao> v;
            if (g.ee) v.push_back({g.ee, 32u * 1024u * 1024u});
            if (g.iop) v.push_back({g.iop, 2u * 1024u * 1024u});
            if (g.spr) v.push_back({g.spr, 16u * 1024u});
            v.push_back({g_rpgBuf.data(), g_rpgBuf.size()});
            return v;
        }
        // Página global -> ponteiro (e quanto dela existe)
        uint8_t *pagina(uint32_t pg, size_t &tam)
        {
            for (const Regiao &r : regioes())
            {
                const size_t n = (r.tam + kPag - 1u) / kPag;
                if (pg < n)
                    return tam = std::min(kPag, r.tam - pg * kPag), r.p + pg * kPag;
                pg -= static_cast<uint32_t>(n);
            }
            return tam = 0u, nullptr;
        }
        uint32_t totalPaginas()
        {
            uint32_t t = 0;
            for (const Regiao &r : regioes()) t += static_cast<uint32_t>((r.tam + kPag - 1u) / kPag);
            return t;
        }

        // Pacotes da correção, na thread de rede (sob g.m).
        void recebeResync(uint8_t tipo, Le &r)
        {
            if (tipo == kPedeHashes && !g.anfitriao && g.emResync) // anfitrião pediu um trecho dos nossos hashes
            {
                const uint32_t primeiro = r.v<uint32_t>();
                const uint16_t n = r.v<uint16_t>();
                if (!r.ok || primeiro >= g.hashesPag.size()) return;
                Escreve w = cabecalho(kHashesPag);
                const uint16_t k = static_cast<uint16_t>(std::min<size_t>({n, 160u, g.hashesPag.size() - primeiro}));
                w.v(primeiro), w.v(k);
                for (uint16_t i = 0; i < k; ++i) w.v(g.hashesPag[primeiro + i]);
                manda(w);
            }
            else if (tipo == kHashesPag && g.anfitriao && g.emResync)
            {
                const uint32_t primeiro = r.v<uint32_t>();
                const uint16_t n = r.v<uint16_t>();
                for (uint16_t i = 0; i < n && r.ok; ++i)
                {
                    const uint64_t h = r.v<uint64_t>();
                    if (r.ok && primeiro + i < g.hashesOutro.size())
                        g.hashesOutro[primeiro + i] = h, g.temHashOutro[primeiro + i] = true;
                }
            }
            else if (tipo == kPagina && !g.anfitriao && g.emResync)
            {
                const uint32_t pg = r.v<uint32_t>();
                const uint16_t off = r.v<uint16_t>(), tam = r.v<uint16_t>();
                if (!r.ok || pg >= g.paginaChegando.size() || off + tam > kPag || r.at + tam > r.n || off % kPedaco) return;
                std::vector<uint8_t> &d = g.paginaChegando[pg];
                if (d.empty()) d.assign(kPag, 0);
                std::memcpy(d.data() + off, r.b + r.at, tam);
                g.pedacosChegados[pg] |= static_cast<uint8_t>(1u << (off / kPedaco));
                if (g.pedacosChegados[pg] == 0x0Fu)
                {
                    Escreve w = cabecalho(kPaginaOk);
                    w.v(pg);
                    manda(w);
                }
            }
            else if (tipo == kPaginaOk && g.anfitriao && g.emResync)
            {
                const uint32_t pg = r.v<uint32_t>();
                if (r.ok && pg < g.paginaConfirmada.size()) g.paginaConfirmada[pg] = true;
            }
            else if (tipo == kResyncFim && !g.anfitriao && g.emResync)
            {
                const uint32_t total = r.v<uint32_t>();
                if (r.ok) g.totalFim = total == 0u ? 0xFFFFFFFFu : total;
            }
            else if (tipo == kResyncPronto && g.anfitriao)
                g.prontoOutro = true;
            g.cv.notify_all();
        }

        // Na leitura do controle 1 do quadro marcado, nos dois PCs (GameThread; lock = g.m já preso). Até 15 s.
        void resincroniza(std::unique_lock<std::mutex> &lock)
        {
            const uint32_t R = g.resyncEm;
            const auto inicio = Relogio::now(), limite = inicio + std::chrono::seconds(15);
            const auto umaVolta = std::chrono::milliseconds(std::clamp(static_cast<int>(g.pingMs * 1.5) + 20, 30, 400)); // espera pela resposta
            // Com os dois jogos iguais, uma correção resolve. A quarta seguida, com menos de 20 s entre uma e outra, mostra que
            // não são (outra ISO, outra versão): cada uma para o jogo, então deixa de corrigir e avisa na tela.
            g.resyncsSeguidos = g.ultimoResync != 0u && R - g.ultimoResync < 1200u ? g.resyncsSeguidos + 1u : 1u;
            if (g.resyncsSeguidos >= 4u)
            {
                g.semCorrecao = true, g.ultimoResync = R, g.resyncEm = 0u;
                loga("[online] quarta dessincronia seguida: os dois jogos não são iguais, sem mais correções\n");
                return;
            }
            // estado do RPG como memória (páginas no fim)
            {
                lock.unlock();
                ps2x::savestate::Writer w;
                mksm_rpg::saveState(w);
                lock.lock();
                g_rpgBuf = w.data;
                g_rpgBuf.resize((g_rpgBuf.size() + kPag - 1u) / kPag * kPag);
            }
            const uint32_t total = totalPaginas();
            g.hashesPag.assign(total, 0u);
            for (uint32_t pg = 0; pg < total; ++pg)
            {
                size_t tam = 0;
                const uint8_t *p = pagina(pg, tam);
                g.hashesPag[pg] = hashBytes(p, tam);
            }
            g.hashesOutro.assign(total, 0u), g.temHashOutro.assign(total, false);
            g.paginaConfirmada.assign(total, false), g.paginasPendentes.clear();
            g.paginaChegando.assign(total, {}), g.pedacosChegados.assign(total, 0u);
            g.totalFim = 0u, g.prontoOutro = false;
            g.emResync = true;
            bool ok = false;
            uint32_t enviadas = 0u;
            if (g.anfitriao)
            {
                // 1. os hashes do convidado (pedidos em trechos de 160)
                while (!g.caiu && Relogio::now() < limite)
                {
                    uint32_t faltam = 0;
                    for (uint32_t pg = 0; pg < total; pg += 160u)
                    {
                        bool falta = false;
                        for (uint32_t i = pg; i < std::min(total, pg + 160u) && !falta; ++i) falta = !g.temHashOutro[i];
                        if (!falta) continue;
                        ++faltam;
                        Escreve w = cabecalho(kPedeHashes);
                        w.v(pg), w.v(static_cast<uint16_t>(160u));
                        manda(w);
                    }
                    if (faltam == 0u) break;
                    g.cv.wait_for(lock, umaVolta);
                }
                for (uint32_t pg = 0; pg < total; ++pg)
                    if (g.temHashOutro[pg] && g.hashesOutro[pg] != g.hashesPag[pg]) g.paginasPendentes.push_back(pg);
                enviadas = static_cast<uint32_t>(g.paginasPendentes.size());
                // 2. as páginas diferentes, em pedaços de 1 KB, até cada uma ser confirmada. Vão por uma janela: dobra quando
                // todas chegam e cai pela metade quando mais de um quarto se perde (a subida de uma internet de casa é curta;
                // mandando tudo de uma vez, a fila estourava e a correção não terminava nem no mesmo PC).
                size_t janela = 16u;
                while (!g.caiu && Relogio::now() < limite)
                {
                    std::vector<uint32_t> indo;
                    for (uint32_t pg : g.paginasPendentes)
                        if (!g.paginaConfirmada[pg] && indo.size() < janela)
                            indo.push_back(pg);
                    if (indo.empty()) break;
                    for (uint32_t pg : indo)
                    {
                        size_t tam = 0;
                        const uint8_t *p = pagina(pg, tam);
                        for (size_t off = 0; off < kPag; off += kPedaco)
                        {
                            Escreve w = cabecalho(kPagina);
                            uint8_t pedaco[kPedaco] = {};
                            if (off < tam) std::memcpy(pedaco, p + off, std::min(kPedaco, tam - off));
                            w.v(pg), w.v(static_cast<uint16_t>(off)), w.v(static_cast<uint16_t>(kPedaco)), w.raw(pedaco, kPedaco);
                            manda(w);
                        }
                    }
                    size_t chegaram = 0u;
                    for (const auto ate = Relogio::now() + umaVolta; !g.caiu && chegaram < indo.size() && Relogio::now() < ate;)
                    {
                        g.cv.wait_for(lock, std::chrono::milliseconds(5));
                        chegaram = static_cast<size_t>(std::count_if(indo.begin(), indo.end(), [](uint32_t pg) { return g.paginaConfirmada[pg]; }));
                    }
                    janela = chegaram == indo.size() ? std::min<size_t>(janela * 2u, 128u) : chegaram * 4u < indo.size() * 3u ? std::max<size_t>(janela / 2u, 4u) : janela;
                }
                // 3. o fim, até o convidado dizer que aplicou
                while (!g.caiu && !g.prontoOutro && Relogio::now() < limite)
                {
                    Escreve w = cabecalho(kResyncFim);
                    w.v(enviadas);
                    manda(w);
                    g.cv.wait_for(lock, std::chrono::milliseconds(30));
                }
                ok = g.prontoOutro;
            }
            else
            {
                // o convidado espera o fim e todas as páginas, aplica e avisa
                while (!g.caiu && Relogio::now() < limite)
                {
                    if (g.totalFim != 0u)
                    {
                        const uint32_t esperadas = g.totalFim == 0xFFFFFFFFu ? 0u : g.totalFim;
                        uint32_t completas = 0;
                        for (uint32_t pg = 0; pg < total; ++pg) completas += g.pedacosChegados[pg] == 0x0Fu;
                        if (completas >= esperadas) break;
                    }
                    g.cv.wait_for(lock, std::chrono::milliseconds(30));
                }
                if (g.totalFim != 0u)
                {
                    for (uint32_t pg = 0; pg < total; ++pg)
                        if (g.pedacosChegados[pg] == 0x0Fu)
                        {
                            size_t tam = 0;
                            uint8_t *p = pagina(pg, tam);
                            std::memcpy(p, g.paginaChegando[pg].data(), tam), ++enviadas;
                        }
                    // o estado do RPG volta da cópia (mesmo tamanho nos dois: o mesmo executável)
                    lock.unlock();
                    ps2x::savestate::Reader rd(g_rpgBuf.data(), g_rpgBuf.size());
                    mksm_rpg::loadState(rd);
                    lock.lock();
                    for (int i = 0; i < 3; ++i) manda(cabecalho(kResyncPronto));
                    ok = true;
                }
            }
            g.emResync = false;
            g.ultimoResync = R, g.resyncEm = 0u;
            if (ok)
            {
                ++g.correcoes;
                g.dessincAberta = false;
            }
            loga(ok ? "[online] dessincronia corrigida no quadro %u: %u página(s) de 4 KB, %.0f ms\n"
                                    : "[online] a correção do quadro %u não terminou (%u página(s), %.0f ms): o jogo segue\n",
                         R, enviadas, std::chrono::duration<double, std::milli>(Relogio::now() - inicio).count());
        }

        // O pacote veio do outro PC (mesmo endereço e porta do aperto de mão)?
        bool doOutro(const sockaddr_storage &de) { return mesmoEndereco(de, g.outro); }

        void lacoRede()
        {
#if defined(_WIN32)
            // quase não usa o processador, mas num PC de 2 núcleos cheios o botão do outro esperava a vez dela para chegar ao jogo
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
#endif
            uint8_t buf[2048];
            auto ultimoEnvio = Relogio::now();
            while (!g.sair.load(std::memory_order_relaxed))
            {
                size_t n = 0;
                sockaddr_storage de{};
                socklen_t deLen = 0;
                if (recebe(buf, sizeof(buf), n, de, deLen, 4) && doOutro(de))
                {
                    Le r{buf, n, 5};
                    std::lock_guard<std::mutex> lock(g.m);
                    g.ultimoPacote = Relogio::now();
                    if (buf[4] == kQuadros)
                        recebeQuadros(r);
                    else if (buf[4] >= kPedeHashes && buf[4] <= kResyncPronto)
                        recebeResync(buf[4], r);
                    else if (buf[4] == kTchau)
                    {
                        if (!g.caiu) // vem repetido
                            loga("[online] o outro PC saiu\n");
                        encerraSessao(true);
                    }
                    g.cv.notify_all();
                }
                const auto agora = Relogio::now();
                if (agora - ultimoEnvio >= std::chrono::milliseconds(8)) // reenvio e sinal de vida (também nas cargas)
                {
                    std::lock_guard<std::mutex> lock(g.m);
                    manda(pacoteQuadros());
                    ultimoEnvio = agora;
                    static auto ultimoRelato = agora;
                    if (agora - ultimoRelato >= std::chrono::seconds(10))
                    {
                        ultimoRelato = agora;
                        loga("[online] quadro %u, ping %.1f ms, hashes conferidos %u, dessincronias %u, correções %u, esperas %u (%.0f ms, pior %.1f ms), ritmo %u vblanks (+%.0f ms), pulos %u, atraso %u (dele %u)\n",
                                     g.quadro, g.pingMs, g.hashesConferidos, g.dessinc, g.correcoes, g.esperas, g.esperaMs, g.esperaPiorMs,
                                     g.esticados.exchange(0u), static_cast<double>(g.esticadoNs.exchange(0)) / 1e6, g.pulados, g.atraso, g.atrasoDele);
                        g.esperas = 0u, g.esperaMs = g.esperaPiorMs = 0.0, g.pulados = 0u;
                    }
                    if (!g.caiu && agora - g.ultimoPacote > std::chrono::seconds(30))
                    {
                        encerraSessao(false);
                        loga("[online] 30 s sem notícia do outro PC: sessão encerrada, o jogo segue sozinho\n");
                    }
                }
            }
        }

        std::map<std::string, std::optional<std::string>> g_envAntes; // como estava antes de a sessão mexer (reiniciar)
        void poeEnv(const char *k, const std::string &v) // "" apaga
        {
#if defined(_WIN32)
            _putenv_s(k, v.c_str());
#else
            v.empty() ? unsetenv(k) : setenv(k, v.c_str(), 1);
#endif
        }
        void defineEnv(const char *k, const std::string &v)
        {
            const char *antes = std::getenv(k);
            g_envAntes.try_emplace(k, antes ? std::optional<std::string>(antes) : std::nullopt);
            poeEnv(k, v);
        }

        uint64_t hashBytes(const void *p, size_t n)
        {
            uint64_t h = 1469598103934665603ull; // FNV-1a
            for (size_t i = 0; i < n; ++i)
                h = (h ^ static_cast<const uint8_t *>(p)[i]) * 1099511628211ull;
            return h;
        }
        std::string leArquivo(const std::filesystem::path &f)
        {
            std::ifstream in(f, std::ios::binary);
            return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        }
        uint64_t hashArquivo(const std::string &f)
        {
            if (f.empty())
                return 0u;
            const std::string d = leArquivo(f);
            return hashBytes(d.data(), d.size());
        }
        // Pasta dos perfis do RPG por slot do cartão (rpg_mc*_slot*.ini, lutadores_mc*_slot*.ini): a do mksm_rpg::cardFile.
        std::filesystem::path dirRpg()
        {
            if (const char *d = std::getenv("MKSM_RPG_DIR"); d && *d)
                return d;
            return pastaIni();
        }
        std::filesystem::path dirMods() // como o mksm_mods.cpp
        {
            const char *d = std::getenv("MKSM_MODS");
            return d && *d ? d : "mods";
        }
        // Os arquivos de uma pasta e das de dentro, com o caminho relativo em '/' e em ordem: igual no Linux e no Windows.
        std::vector<std::pair<std::string, std::filesystem::path>> arquivosDe(const std::filesystem::path &pasta)
        {
            std::vector<std::pair<std::string, std::filesystem::path>> v;
            std::error_code ec;
            for (auto it = std::filesystem::recursive_directory_iterator(pasta, ec); !ec && it != std::filesystem::recursive_directory_iterator(); it.increment(ec))
                if (it->is_regular_file(ec))
                    v.push_back({std::filesystem::relative(it->path(), pasta, ec).generic_string(), it->path()});
            std::sort(v.begin(), v.end());
            return v;
        }
        uint64_t hashPasta(const std::filesystem::path &pasta)
        {
            uint64_t h = 1469598103934665603ull;
            for (const auto &[rel, f] : arquivosDe(pasta))
            {
                const std::string d = leArquivo(f);
                for (const uint64_t x : {hashBytes(rel.data(), rel.size()), hashBytes(d.data(), d.size())})
                    h = (h ^ x) * 1099511628211ull;
            }
            return h;
        }
        // Configurações que mudam o jogo (o mksm.ini vira variáveis de ambiente no jogar.sh / Jogar.bat): no online valem as do
        // anfitrião nos dois PCs.
        bool chaveDoJogo(const std::string &k)
        {
            static const char *prefixos[] = {"RPG_", "GOLPE_", "FRASE_", "SHIVA_"};
            static const char *exatas[] = {"MKSM_VERSUS_TODOS", "MKSM_LUTADOR", "MKSM_SALA", "MKSM_TEST_LUTADOR", "MKSM_RPG_AUTO_ARM",
                                           "MKSM_SKIP_INTRO", "MKSM_NO_IDLE_SKIP", "PS2X_GS_CSR_LAG", "MKSM_MOVIE", "PS2X_VU1_THREAD"};
            for (const char *p : prefixos)
                if (k.rfind(p, 0) == 0)
                    return true;
            for (const char *e : exatas)
                if (k == e)
                    return true;
            return false;
        }
        std::vector<std::string> ambienteDoJogo()
        {
            std::vector<std::string> v;
#if defined(_WIN32)
            char **env = _environ;
#else
            char **env = ::environ; // unistd.h (o g++ liga _GNU_SOURCE)
#endif
            for (char **e = env; e && *e; ++e)
            {
                const std::string kv = *e;
                const size_t eq = kv.find('=');
                if (eq != std::string::npos && eq > 0 && chaveDoJogo(kv.substr(0, eq)))
                    v.push_back(kv);
            }
            std::sort(v.begin(), v.end());
            return v;
        }
        // Pacote da sessão: "MKSS", configurações do jogo (chave=valor), se os lutadores extras vão junto (0 = os do convidado já
        // são iguais) e arquivos (0: do cartão, caminho relativo à pasta dele; 1: perfil e árvore do RPG; 2: dos lutadores extras).
        // Do anfitrião para o convidado, no aperto de mão. Árvore ou lutadores diferentes = jogos diferentes.
        std::string montaSessao(const std::string &cartao, const std::filesystem::path &rpg, const std::filesystem::path *mods)
        {
            std::string out = "MKSS";
            const auto u32 = [&out](uint32_t x) { out.append(reinterpret_cast<const char *>(&x), 4); };
            const auto u16 = [&out](uint16_t x) { out.append(reinterpret_cast<const char *>(&x), 2); };
            const std::vector<std::string> env = ambienteDoJogo();
            u32(static_cast<uint32_t>(env.size()));
            for (const std::string &kv : env)
                u16(static_cast<uint16_t>(std::min<size_t>(kv.size(), 0xFFFF))), out.append(kv.substr(0, 0xFFFF));
            out.push_back(mods ? '\1' : '\0');
            std::vector<std::pair<std::pair<uint8_t, std::string>, std::filesystem::path>> arquivos;
            std::error_code ec;
            if (!cartao.empty())
                for (const auto &[rel, f] : arquivosDe(cartao))
                    arquivos.push_back({{0u, rel}, f});
            if (mods)
                for (const auto &[rel, f] : arquivosDe(*mods))
                    arquivos.push_back({{2u, rel}, f});
            for (const auto &e : std::filesystem::directory_iterator(rpg, ec))
            {
                const std::string nome = e.path().filename().string();
                if (e.is_regular_file(ec) && (nome == "arvore_rpg.txt" ||
                                              ((nome.rfind("rpg_mc", 0) == 0 || nome.rfind("lutadores_mc", 0) == 0) && nome.find("_slot") != std::string::npos)))
                    arquivos.push_back({{1u, nome}, e.path()});
            }
            std::sort(arquivos.begin(), arquivos.end());
            u32(static_cast<uint32_t>(arquivos.size()));
            for (const auto &[chave, caminho] : arquivos)
            {
                const std::string dados = leArquivo(caminho);
                out.push_back(static_cast<char>(chave.first));
                u16(static_cast<uint16_t>(chave.second.size())), out.append(chave.second);
                u32(static_cast<uint32_t>(dados.size())), out.append(dados);
            }
            return out;
        }
        // Caminho relativo seguro (vem da rede): sem raiz, sem "..", sem vazio.
        bool caminhoSeguro(const std::string &rel)
        {
            const std::filesystem::path p(rel);
            if (rel.empty() || p.is_absolute() || p.has_root_name() || p.has_root_directory())
                return false;
            for (const auto &parte : p)
                if (parte == ".." || parte.empty())
                    return false;
            return true;
        }
        // No convidado: grava a sessão numa pasta própria (online_sessao, ao lado do mksm.ini), aponta o cartão, os perfis e a
        // árvore do RPG e os lutadores extras para ela (MKSM_CARTAO, MKSM_RPG_DIR, MKSM_MODS) e troca as configurações do jogo
        // pelas do anfitrião. Antes de o jogo ler qualquer uma delas (PS2Runtime::loadELF).
        bool aplicaSessao(const std::string &d)
        {
            size_t at = 0;
            bool ok = d.size() >= 8 && d.compare(0, 4, "MKSS") == 0;
            at = 4;
            const auto u32 = [&]() -> uint32_t { uint32_t x = 0; if (at + 4 > d.size()) return ok = false, 0u; std::memcpy(&x, d.data() + at, 4); at += 4; return x; };
            const auto u16 = [&]() -> uint16_t { uint16_t x = 0; if (at + 2 > d.size()) return ok = false, 0u; std::memcpy(&x, d.data() + at, 2); at += 2; return x; };
            const auto str = [&](size_t n) -> std::string { if (at + n > d.size()) return ok = false, std::string(); std::string r = d.substr(at, n); at += n; return r; };
            std::vector<std::pair<std::string, std::string>> env;
            for (uint32_t i = 0, n = ok ? u32() : 0u; ok && i < n; ++i)
            {
                const std::string kv = str(u16());
                const size_t eq = kv.find('=');
                if (eq == std::string::npos || !chaveDoJogo(kv.substr(0, eq)))
                    return false;
                env.push_back({kv.substr(0, eq), kv.substr(eq + 1)});
            }
            const bool comMods = str(1) == std::string(1, '\1');
            struct Arq { uint8_t tipo; std::string rel, dados; };
            std::vector<Arq> arqs;
            for (uint32_t i = 0, n = ok ? u32() : 0u; ok && i < n; ++i)
            {
                Arq a;
                a.tipo = static_cast<uint8_t>(str(1)[0]);
                a.rel = str(u16());
                a.dados = str(u32());
                if (!ok || a.tipo > 2u || !caminhoSeguro(a.rel) || (a.tipo == 1u && a.rel.find('/') != std::string::npos))
                    return false;
                arqs.push_back(std::move(a));
            }
            if (!ok || at != d.size())
                return false;
            const std::filesystem::path base = dirRpg() / "online_sessao";
            std::error_code ec;
            std::filesystem::remove_all(base, ec); // a sessão anterior (só esta pasta, criada aqui)
            std::filesystem::create_directories(base / "mc0", ec);
            std::filesystem::create_directories(base / "mods", ec);
            for (const Arq &a : arqs)
            {
                const std::filesystem::path f = a.tipo == 0u ? base / "mc0" / a.rel : a.tipo == 2u ? base / "mods" / a.rel : base / a.rel;
                std::filesystem::create_directories(f.parent_path(), ec);
                std::ofstream out(f, std::ios::binary | std::ios::trunc);
                out.write(a.dados.data(), static_cast<std::streamsize>(a.dados.size()));
                if (!out)
                    return false;
            }
            for (const std::string &kv : ambienteDoJogo()) // as do convidado que o anfitrião não tem saem
            {
                const std::string k = kv.substr(0, kv.find('='));
                if (std::none_of(env.begin(), env.end(), [&k](const auto &e) { return e.first == k; }))
                    defineEnv(k.c_str(), "");
            }
            for (const auto &[k, val] : env)
                defineEnv(k.c_str(), val);
            defineEnv("MKSM_CARTAO", (base / "mc0").string());
            defineEnv("MKSM_RPG_DIR", base.string());
            if (comMods)
                defineEnv("MKSM_MODS", (base / "mods").string());
            loga("[online] sessão do anfitrião: %zu configurações, %zu arquivos (cartão, RPG e %s) em %s\n", env.size(), arqs.size(),
                         comMods ? "lutadores extras, que aqui eram outros" : "os lutadores extras já eram os mesmos", base.string().c_str());
            return true;
        }

        // Endereço deste PC na rede (IPv4 da rede de casa e IPv6 público, se houver), para o anfitrião passar ao amigo. O connect
        // de UDP só escolhe a rota: não manda nada.
        std::string meuEndereco(int familia)
        {
            Sock s = socket(familia, SOCK_DGRAM, IPPROTO_UDP);
            if (s == kSemSock)
                return "";
            sockaddr_storage alvo{};
            socklen_t len = 0;
            if (familia == AF_INET)
            {
                auto *a = reinterpret_cast<sockaddr_in *>(&alvo);
                a->sin_family = AF_INET, a->sin_port = htons(53), len = sizeof(sockaddr_in);
                inet_pton(AF_INET, "8.8.8.8", &a->sin_addr);
            }
            else
            {
                auto *a = reinterpret_cast<sockaddr_in6 *>(&alvo);
                a->sin6_family = AF_INET6, a->sin6_port = htons(53), len = sizeof(sockaddr_in6);
                inet_pton(AF_INET6, "2001:4860:4860::8888", &a->sin6_addr);
            }
            std::string r;
            sockaddr_storage eu{};
            socklen_t euLen = sizeof(eu);
            char txt[64] = {};
            if (connect(s, reinterpret_cast<sockaddr *>(&alvo), len) == 0 && getsockname(s, reinterpret_cast<sockaddr *>(&eu), &euLen) == 0)
            {
                const void *addr = familia == AF_INET ? static_cast<const void *>(&reinterpret_cast<sockaddr_in *>(&eu)->sin_addr)
                                                      : static_cast<const void *>(&reinterpret_cast<sockaddr_in6 *>(&eu)->sin6_addr);
                if (inet_ntop(familia, addr, txt, sizeof(txt)))
                    r = txt;
            }
            fechaSock(s);
            return r;
        }

        // IPv4 deste PC em cada rede, a que sai para a internet primeiro. As de VPN (Tailscale, Radmin, Hamachi) também vão no
        // código: com os dois na mesma VPN, a ligação sai por ela sem ninguém configurar nada.
        std::vector<std::string> enderecosV4()
        {
            std::vector<std::string> v;
            const auto poe = [&v](const std::string &ip) {
                if (!ip.empty() && ip.rfind("127.", 0) != 0 && ip.rfind("169.254.", 0) != 0 && v.size() < 4u && std::find(v.begin(), v.end(), ip) == v.end())
                    v.push_back(ip);
            };
            const auto poeAddr = [&poe](const sockaddr *a) {
                char txt[64] = {};
                if (a && a->sa_family == AF_INET && inet_ntop(AF_INET, &reinterpret_cast<const sockaddr_in *>(a)->sin_addr, txt, sizeof(txt)))
                    poe(txt);
            };
            poe(meuEndereco(AF_INET));
#if defined(_WIN32)
            char nome[256] = {};
            addrinfo dica{}, *res = nullptr;
            dica.ai_family = AF_INET, dica.ai_socktype = SOCK_DGRAM;
            if (gethostname(nome, sizeof(nome) - 1) == 0 && getaddrinfo(nome, nullptr, &dica, &res) == 0)
            {
                for (const addrinfo *a = res; a; a = a->ai_next) poeAddr(a->ai_addr);
                freeaddrinfo(res);
            }
#else
            ifaddrs *lista = nullptr;
            if (getifaddrs(&lista) == 0)
            {
                for (const ifaddrs *i = lista; i; i = i->ifa_next) poeAddr(i->ifa_addr);
                freeifaddrs(lista);
            }
#endif
            return v;
        }

        bool resolve(const std::string &host, const std::string &porta, sockaddr_storage &out, socklen_t &len)
        {
            addrinfo dica{}, *res = nullptr;
            dica.ai_family = AF_UNSPEC, dica.ai_socktype = SOCK_DGRAM;
            if (getaddrinfo(host.c_str(), porta.c_str(), &dica, &res) != 0 || !res)
                return false;
            std::memcpy(&out, res->ai_addr, res->ai_addrlen);
            len = static_cast<socklen_t>(res->ai_addrlen);
            freeaddrinfo(res);
            return true;
        }

        Sock abre(int familia, uint16_t porta)
        {
            Sock s = socket(familia, SOCK_DGRAM, IPPROTO_UDP);
            if (s == kSemSock)
                return s;
            if (familia == AF_INET6)
            {
                int nao = 0; // IPv4 e IPv6 no mesmo socket
                setsockopt(s, IPPROTO_IPV6, IPV6_V6ONLY, reinterpret_cast<const char *>(&nao), sizeof(nao));
            }
            sockaddr_storage a{};
            socklen_t len = 0;
            if (familia == AF_INET6)
            {
                auto *a6 = reinterpret_cast<sockaddr_in6 *>(&a);
                a6->sin6_family = AF_INET6, a6->sin6_port = htons(porta), len = sizeof(sockaddr_in6); // endereço zerado = qualquer um
            }
            else
            {
                auto *a4 = reinterpret_cast<sockaddr_in *>(&a);
                a4->sin_family = AF_INET, a4->sin_port = htons(porta), a4->sin_addr.s_addr = htonl(INADDR_ANY), len = sizeof(sockaddr_in);
            }
            // o cartão do anfitrião e a correção de dessincronia chegam em rajadas; os 64 KB do Windows transbordavam
            const int fila = 1 << 20;
            setsockopt(s, SOL_SOCKET, SO_RCVBUF, reinterpret_cast<const char *>(&fila), sizeof(fila));
            setsockopt(s, SOL_SOCKET, SO_SNDBUF, reinterpret_cast<const char *>(&fila), sizeof(fila));
            if (bind(s, reinterpret_cast<sockaddr *>(&a), len) != 0)
            {
                fechaSock(s);
                return kSemSock;
            }
            return s;
        }

        // Parte "hospedar[:porta]" / "entrar:<endereço>[:porta]" (IPv6 entre colchetes).
        // O5: atraso de entrada pela ida e volta medida (o pior de algumas medidas): o botão de um PC tem de chegar ao outro antes
        // de ser usado, então o atraso cobre a ida (metade da volta) mais uma folga, em quadros de 16,7 ms; nunca menos que o
        // pedido pelo anfitrião (MKSM_ONLINE_ATRASO), entre 1 e 8.
        uint32_t atrasoPara(double piorVoltaMs, uint32_t minimo)
        {
            const uint32_t pelaRede = static_cast<uint32_t>(std::ceil((piorVoltaMs / 2.0 + 8.0) / (1000.0 / 60.0)));
            return std::clamp<uint32_t>(std::max(pelaRede, minimo), 1u, 8u);
        }

        // ---- O4: internet sem mexer no roteador (PLANO_ONLINE.md §4) ----
        // Candidato: um endereço em que este PC pode ser alcançado (IPv4 da rede de casa, IPv4 público visto por um servidor
        // STUN, IPv6). O código de convite (do anfitrião) e o de resposta (do convidado) levam os candidatos e a sessão; com
        // os dois códigos trocados (WhatsApp...), os dois PCs mandam pacotes um para o outro ao mesmo tempo, em todos os
        // candidatos, e cada roteador deixa entrar a resposta do que este PC mandou (perfuração de NAT). Sem servidor nosso.
        struct Candidato { uint8_t familia = 0; uint8_t addr[16] = {}; uint16_t porta = 0; }; // familia 4 ou 6

        bool candidatoDe(const std::string &ip, uint16_t porta, Candidato &c)
        {
            c = Candidato{};
            c.porta = porta;
            if (inet_pton(AF_INET, ip.c_str(), c.addr) == 1) return c.familia = 4, true;
            if (inet_pton(AF_INET6, ip.c_str(), c.addr) == 1) return c.familia = 6, true;
            return false;
        }

        // Endereço de socket para mandar ao candidato por um socket da família dada (IPv4 num socket IPv6 vai mapeado).
        bool paraSocket(const Candidato &c, int familia, sockaddr_storage &out, socklen_t &len)
        {
            out = sockaddr_storage{};
            if (familia == AF_INET)
            {
                if (c.familia != 4) return false;
                auto *a = reinterpret_cast<sockaddr_in *>(&out);
                a->sin_family = AF_INET, a->sin_port = htons(c.porta), std::memcpy(&a->sin_addr, c.addr, 4), len = sizeof(sockaddr_in);
                return true;
            }
            auto *a = reinterpret_cast<sockaddr_in6 *>(&out);
            a->sin6_family = AF_INET6, a->sin6_port = htons(c.porta), len = sizeof(sockaddr_in6);
            uint8_t *d = reinterpret_cast<uint8_t *>(&a->sin6_addr);
            if (c.familia == 6)
                std::memcpy(d, c.addr, 16);
            else // ::ffff:a.b.c.d
                d[10] = d[11] = 0xFF, std::memcpy(d + 12, c.addr, 4);
            return true;
        }

        uint16_t portaLocal()
        {
            sockaddr_storage eu{};
            socklen_t len = sizeof(eu);
            if (getsockname(g.sock, reinterpret_cast<sockaddr *>(&eu), &len) != 0) return 0;
            return ntohs(eu.ss_family == AF_INET6 ? reinterpret_cast<sockaddr_in6 *>(&eu)->sin6_port : reinterpret_cast<sockaddr_in *>(&eu)->sin_port);
        }

        // STUN (RFC 5389): o servidor responde de que endereço e porta públicos o pacote veio, ou seja, como o roteador deste PC
        // o mostra na internet. Pelo próprio socket do jogo (é esse mapeamento que o outro PC vai usar). Até 600 ms.
        sockaddr_storage g_stun{}; // o servidor que respondeu (seguraPorta)
        socklen_t g_stunLen = 0;
        bool stun(int familiaSocket, Candidato &publico)
        {
            static const char *servidores[][2] = {{"stun.l.google.com", "19302"}, {"stun.cloudflare.com", "3478"}};
            for (const auto &sv : servidores)
            {
                addrinfo dica{}, *res = nullptr;
                dica.ai_family = AF_INET, dica.ai_socktype = SOCK_DGRAM;
                if (getaddrinfo(sv[0], sv[1], &dica, &res) != 0 || !res)
                    continue;
                Candidato servidor;
                servidor.familia = 4, servidor.porta = ntohs(reinterpret_cast<sockaddr_in *>(res->ai_addr)->sin_port);
                std::memcpy(servidor.addr, &reinterpret_cast<sockaddr_in *>(res->ai_addr)->sin_addr, 4);
                freeaddrinfo(res);
                sockaddr_storage alvo{};
                socklen_t len = 0;
                if (!paraSocket(servidor, familiaSocket, alvo, len))
                    continue;
                uint8_t pedido[20] = {0x00, 0x01, 0x00, 0x00, 0x21, 0x12, 0xA4, 0x42};
                for (int i = 8; i < 20; ++i)
                    pedido[i] = static_cast<uint8_t>(std::rand() ^ (agoraMs() >> (i % 8)));
                const auto fim = Relogio::now() + std::chrono::milliseconds(600);
                auto ultimo = Relogio::now() - std::chrono::seconds(1);
                while (Relogio::now() < fim)
                {
                    if (Relogio::now() - ultimo > std::chrono::milliseconds(150))
                    {
                        sendto(g.sock, reinterpret_cast<const char *>(pedido), 20, 0, reinterpret_cast<const sockaddr *>(&alvo), len);
                        ultimo = Relogio::now();
                    }
#if defined(_WIN32)
                    WSAPOLLFD p{g.sock, POLLRDNORM, 0};
                    if (WSAPoll(&p, 1, 50) <= 0) continue;
#else
                    pollfd p{g.sock, POLLIN, 0};
                    if (poll(&p, 1, 50) <= 0) continue;
#endif
                    uint8_t r[512];
                    sockaddr_storage de{};
                    socklen_t deLen = sizeof(de);
                    const auto n = recvfrom(g.sock, reinterpret_cast<char *>(r), sizeof(r), 0, reinterpret_cast<sockaddr *>(&de), &deLen);
                    if (n < 20 || r[0] != 0x01 || r[1] != 0x01 || std::memcmp(r + 8, pedido + 8, 12) != 0)
                        continue;
                    for (size_t at = 20; at + 4 <= static_cast<size_t>(n);)
                    {
                        const uint16_t tipo = static_cast<uint16_t>(r[at] << 8 | r[at + 1]), tam = static_cast<uint16_t>(r[at + 2] << 8 | r[at + 3]);
                        const uint8_t *v = r + at + 4;
                        if (at + 4 + tam > static_cast<size_t>(n)) break;
                        if ((tipo == 0x0020 || tipo == 0x0001) && tam >= 8 && v[1] == 0x01)
                        {
                            const bool x = tipo == 0x0020; // XOR-MAPPED-ADDRESS: porta e endereço com o "magic cookie"
                            publico = Candidato{};
                            publico.familia = 4;
                            publico.porta = static_cast<uint16_t>((v[2] << 8 | v[3]) ^ (x ? 0x2112 : 0));
                            for (int i = 0; i < 4; ++i)
                                publico.addr[i] = static_cast<uint8_t>(v[4 + i] ^ (x ? pedido[4 + i] : 0));
                            g_stun = alvo, g_stunLen = len;
                            return true;
                        }
                        at += 4 + ((tam + 3u) & ~3u);
                    }
                }
            }
            return false;
        }

        // O roteador esquece a porta de um PC calado (de 30 s a alguns minutos), e o endereço dentro do código deixava de valer
        // enquanto o amigo não colava: na espera, um pedido ao mesmo servidor de tempos em tempos (a resposta não interessa).
        void seguraPorta()
        {
            const uint8_t pedido[20] = {0x00, 0x01, 0x00, 0x00, 0x21, 0x12, 0xA4, 0x42, 'm', 'k', 's', 'm'};
            if (g_stunLen)
                sendto(g.sock, reinterpret_cast<const char *>(pedido), 20, 0, reinterpret_cast<const sockaddr *>(&g_stun), g_stunLen);
        }

        std::vector<Candidato> meusCandidatos(int familiaSocket)
        {
            std::vector<Candidato> v;
            const uint16_t porta = portaLocal();
            Candidato c;
            for (const std::string &ip : enderecosV4())
                if (candidatoDe(ip, porta, c)) v.push_back(c);
            if (familiaSocket == AF_INET6)
                if (const std::string v6 = meuEndereco(AF_INET6); v6.rfind("fe80", 0) != 0 && candidatoDe(v6, porta, c)) v.push_back(c);
            if (stun(familiaSocket, c) && std::none_of(v.begin(), v.end(), [&c](const Candidato &o) { return o.familia == 4 && std::memcmp(o.addr, c.addr, 4) == 0 && o.porta == c.porta; }))
                v.push_back(c);
            return v;
        }

        // Código: base32 (sem I, L, O, U; maiúsculas ou minúsculas, traços e espaços ignorados) de: versão (2 = convite, com a
        // chave do ponto de encontro; 1 = resposta, sem), sessão, a chave, os candidatos e um byte de conferência (erro de
        // digitação = código recusado).
        struct Convite
        {
            uint32_t sessao = 0;
            std::vector<Candidato> cs;
            mksm_encontro::Chave chave{};
            bool temChave() const { return chave != mksm_encontro::Chave{}; }
        };
        constexpr char kBase32[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
        std::string codifica(const Convite &c)
        {
            const std::vector<Candidato> &cs = c.cs;
            std::vector<uint8_t> b = {static_cast<uint8_t>(c.temChave() ? 2u : 1u)};
            for (int i = 0; i < 4; ++i) b.push_back(static_cast<uint8_t>(c.sessao >> (8 * i)));
            if (c.temChave()) b.insert(b.end(), c.chave.begin(), c.chave.end());
            b.push_back(static_cast<uint8_t>(std::min<size_t>(cs.size(), 8)));
            for (size_t k = 0; k < cs.size() && k < 8; ++k)
            {
                b.push_back(cs[k].familia);
                b.insert(b.end(), cs[k].addr, cs[k].addr + (cs[k].familia == 4 ? 4 : 16));
                b.push_back(static_cast<uint8_t>(cs[k].porta >> 8)), b.push_back(static_cast<uint8_t>(cs[k].porta));
            }
            uint8_t soma = 0x5A;
            for (uint8_t x : b) soma = static_cast<uint8_t>(soma * 31u + x);
            b.push_back(soma);
            std::string out;
            uint32_t acc = 0;
            int bits = 0;
            for (uint8_t x : b)
            {
                acc = (acc << 8) | x, bits += 8;
                while (bits >= 5) out.push_back(kBase32[(acc >> (bits - 5)) & 31u]), bits -= 5;
            }
            if (bits > 0) out.push_back(kBase32[(acc << (5 - bits)) & 31u]);
            std::string agrupado;
            for (size_t i = 0; i < out.size(); ++i)
                agrupado += (i && i % 5 == 0 ? "-" : "") + std::string(1, out[i]);
            return agrupado;
        }
        std::string emLinhas(const std::string &codigo) // na tela, 6 grupos por linha; o que se copia é o código inteiro
        {
            std::string r;
            for (size_t i = 0; i < codigo.size(); i += 36)
                r += (i ? "\n" : "") + codigo.substr(i, 36);
            return r;
        }
        bool decodifica(const std::string &txt, Convite &out)
        {
            std::vector<uint8_t> b;
            uint32_t acc = 0;
            int bits = 0;
            for (char ch : txt)
            {
                if (ch == '-' || ch == ' ' || ch == '\n' || ch == '\r' || ch == '\t') continue;
                char u = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
                if (u == 'O') u = '0';
                if (u == 'I' || u == 'L') u = '1';
                const char *p = std::strchr(kBase32, u);
                if (!p || !*p) return false;
                acc = (acc << 5) | static_cast<uint32_t>(p - kBase32), bits += 5;
                if (bits >= 8) b.push_back(static_cast<uint8_t>(acc >> (bits - 8))), bits -= 8;
            }
            if (b.size() < 7 || (b[0] != 1u && b[0] != 2u)) return false;
            uint8_t soma = 0x5A; // os 5 bits de sobra no fim não formam byte: o último byte é a conferência
            for (size_t i = 0; i + 1 < b.size(); ++i) soma = static_cast<uint8_t>(soma * 31u + b[i]);
            if (soma != b.back()) return false;
            const size_t fim = b.size();
            out = Convite{};
            out.sessao = static_cast<uint32_t>(b[1] | b[2] << 8 | b[3] << 16 | static_cast<uint32_t>(b[4]) << 24);
            size_t at = 5;
            if (b[0] == 2u)
            {
                if (b.size() < at + out.chave.size() + 2u) return false;
                std::copy_n(b.begin() + static_cast<std::ptrdiff_t>(at), out.chave.size(), out.chave.begin()), at += out.chave.size();
            }
            const size_t n = b[at++];
            for (size_t k = 0; k < n; ++k)
            {
                if (at >= fim - 1) return false;
                Candidato c;
                c.familia = b[at++];
                const size_t tam = c.familia == 4 ? 4 : c.familia == 6 ? 16 : 0;
                if (!tam || at + tam + 2 > fim - 1) return false;
                std::memcpy(c.addr, b.data() + at, tam), at += tam;
                c.porta = static_cast<uint16_t>(b[at] << 8 | b[at + 1]), at += 2;
                out.cs.push_back(c);
            }
            return at == fim - 1 && !out.cs.empty();
        }

        bool parse(const std::string &v, bool &host, std::string &endereco, std::string &porta)
        {
            porta = "47800";
            if (v.rfind("hospedar", 0) == 0)
            {
                host = true;
                if (v.size() > 9 && v[8] == ':') porta = v.substr(9);
                return v.size() == 8 || v[8] == ':';
            }
            if (v == "entrar") // sem endereço: a tela de espera pede o código (aba Online da janela, O6)
                return host = false, endereco.clear(), true;
            if (v.rfind("entrar:", 0) != 0 || v.size() <= 7)
                return false;
            host = false;
            std::string resto = v.substr(7);
            if (resto[0] == '[')
            {
                const size_t fim = resto.find(']');
                if (fim == std::string::npos) return false;
                endereco = resto.substr(1, fim - 1);
                if (fim + 1 < resto.size() && resto[fim + 1] == ':') porta = resto.substr(fim + 2);
            }
            else if (const size_t dp = resto.find(':'); dp != std::string::npos && resto.find(':', dp + 1) == std::string::npos)
                endereco = resto.substr(0, dp), porta = resto.substr(dp + 1);
            else
                endereco = resto; // sem porta (ou IPv6 sem colchetes)
            return !endereco.empty();
        }

        // O que o convidado colou na tela de espera: tira espaços e quebras de linha (quem copia do WhatsApp leva junto) e aceita
        // um código de convite ou, com comRede, um endereço que existe.
        bool coladoValido(std::string colado, std::string &endereco, std::string &porta, bool comRede)
        {
            colado.erase(std::remove_if(colado.begin(), colado.end(), [](unsigned char c) { return std::isspace(c) != 0; }), colado.end());
            bool host = false;
            Convite c;
            sockaddr_storage a{};
            socklen_t al = 0;
            if (colado.empty() || !parse("entrar:" + colado, host, endereco, porta) || host)
                return endereco.clear(), false;
            return decodifica(endereco, c) || (comRede && resolve(endereco, porta, a, al));
        }


        // Liga a habilidade do RPG (L3) pelo lockstep: borda de descida do bit, como o boundPressed da janela.
        void habilidades(int jogador, uint16_t btns);
    }
}

// mksm_rpg.cpp: o pedido da habilidade (a janela não pode pedir no online: só o PC local veria).


namespace mksm_online
{
    namespace
    {
        int noDaAcao(const Entrada &e) { return e.b[7] | e.b[8] << 8; }
        void aplicaAcao(int jogador, const Entrada &e)
        {
            switch (e.b[6])
            {
            case kAcaoNo: mksm_rpg::takeNode(jogador, noDaAcao(e)); break;
            case kAcaoRefazer: mksm_rpg::respec(jogador); break;
            case kAcaoAtalho: mksm_rpg::setAbilitySlot(jogador, e.b[7], static_cast<int8_t>(e.b[8])); break;
            default: break;
            }
        }

        void habilidades(int jogador, uint16_t btns)
        {
            const uint16_t antes = g.btnsAntes[jogador];
            g.btnsAntes[jogador] = btns;
            if (g.ee == nullptr)
                return;
            uint32_t inPlay = 0u, selectPause = 0u, inGameMenu = 0u; // como a janela (ps2_runtime.cpp, N21)
            std::memcpy(&inPlay, g.ee + 0x4F4B68u, 4u), std::memcpy(&selectPause, g.ee + 0x6BEE2Cu, 4u), std::memcpy(&inGameMenu, g.ee + 0x4C49E8u, 4u);
            if (inPlay != 1u || selectPause != 0u || inGameMenu != 0u)
                return;
            if ((antes & 0x0002u) && !(btns & 0x0002u)) mksm_rpg::useAbility(jogador, 0); // L3
        }

        // Do boot ao menu principal (aviso do cartão, título, Load Game, opções) só o anfitrião aperta (usuário, 27/12): o jogo dá
        // o jogador 1 ao primeiro controle que mexe nessas telas, e com o convidado na frente os dois trocavam de personagem.
        // 0x5CC61C: 0 na seleção de personagem e de arena (história, Ko-op e Versus), do X no menu até o cancelar, e 2 no resto,
        // desde a primeira leitura; 0x50BC14 = 1 na partida. Lido na leitura do controle, com a mesma RAM nos dois PCs.
        bool soAnfitriao(const uint8_t *ee)
        {
            uint32_t selecao = 0u, partida = 0u;
            std::memcpy(&selecao, ee + 0x5CC61Cu, 4u), std::memcpy(&partida, ee + 0x50BC14u, 4u);
            return partida == 0u && selecao != 0u;
        }
    }

    bool ativo() { return g.ativo; }
    bool consertoMusica() { return !g.ativo || g.consertoMusica; }
    bool emSessao() { return g.ativo && !g.caiu; }
    int jogadorLocal() { return g.anfitriao ? 0 : 1; }
    void acao(Acao tipo, int a, int b)
    {
        if (tipo == kAcaoNo) // a árvore tem 744 nós: o segundo byte leva o que não cabe no primeiro
            b = a >> 8;
        std::lock_guard<std::mutex> lock(g.m);
        g.acoes.push_back({static_cast<uint8_t>(tipo), static_cast<uint8_t>(a), static_cast<uint8_t>(static_cast<int8_t>(b))});
    }
    bool anfitriao() { return g.anfitriao; }

    bool deterministico()
    {
        static const bool on = [] { const char *v = std::getenv("MKSM_DETERMINISTICO"); return v && *v == '1'; }();
        return on;
    }

    void quadroFixo(uint16_t b1)
    {
        if (!g.ee)
            return;
        uint16_t b2;
        {
            std::lock_guard<std::mutex> lock(g.m);
            b2 = g.ativo ? static_cast<uint16_t>(g.p2.b[0] | g.p2.b[1] << 8) : g_padButtons[1].load(std::memory_order_relaxed);
        }
        mksm_idioma::aplicaJogo(g.ee);
        mksmQuadroDeterministico(g.ee, b1, b2, ++g.quadroFixo);
    }

    void iniciar(uint8_t *ee, uint8_t *spr, uint8_t *iop, const std::string &elf, const std::string &cartaoPadrao, const Espera &espera)
    {
        g.ee = ee, g.spr = spr, g.iop = iop;
        const char *v = std::getenv("MKSM_ONLINE");
        if (!v || !*v)
            return;
        if (!autoteste())
        {
            loga("[online] autoteste falhou: online desligado\n");
            return;
        }
        std::string endereco, porta;
        bool host = false;
        if (!parse(v, host, endereco, porta))
        {
            loga("[online] MKSM_ONLINE=%s não entendido (hospedar[:porta] ou entrar:<endereço>[:porta])\n", v);
            return;
        }
#if defined(_WIN32)
        WSADATA wsa;
        WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
        g.anfitriao = host, g.inicio = Relogio::now();
        if (const char *a = std::getenv("MKSM_ONLINE_ATRASO"))
            g.atraso = g.atrasoMin = static_cast<uint32_t>(std::clamp(std::atoi(a), 1, 8));
        const char *cartaoEnv = std::getenv("MKSM_CARTAO");
        const std::string cartao = cartaoEnv && *cartaoEnv ? cartaoEnv : cartaoPadrao; // o que o jogo vai usar (MemoryCard.cpp)

        const auto tr = [](const char *s) { return std::string(mksm_idioma::tr(s)); };
        const auto ha = [](Relogio::time_point t) { return std::chrono::duration<double>(Relogio::now() - t).count(); };
        const std::string titulo = tr(host ? "KO-OP ONLINE: VOCÊ É O ANFITRIÃO (JOGADOR 1)" : "KO-OP ONLINE: VOCÊ É O CONVIDADO (JOGADOR 2)") + "\n\n";
        const char *roteiro = std::getenv("MKSM_ONLINE_TESTE"); // teste automático: não mexe na área de transferência nem espera a tela do firewall (a não ser com "firewall")
        const std::string naoReconheci = tr("Não reconheci o que foi colado: confira o código e cole de novo.");
        // Desenha a tela de espera e devolve o que foi colado (Enter e Backspace só interessam à do firewall).
        const auto cola = [&](const std::string &msg, const std::string &copiar) {
            const std::string c = espera ? espera(msg.c_str(), copiar.empty() || roteiro ? nullptr : copiar.c_str()) : std::string();
            return c == kTeclaSim || c == kTeclaNao ? std::string() : c;
        };
        const auto vazio = [](const std::string &s) { return s.find_first_not_of(" \t\r\n") == std::string::npos; };

        // Firewall do Windows (M6): pede até liberar, ou até o jogador escolher seguir assim mesmo (PC sem senha de administrador).
        if (espera && (!roteiro || std::strcmp(roteiro, "firewall") == 0) && !mksm_firewall::liberado())
        {
            loga("[online] o firewall do Windows não libera este jogo: pedindo\n");
            for (std::string erro;;)
            {
                const std::string tecla = espera((titulo + tr("O firewall do Windows ainda não liberou este jogo, e sem isso o online pode não conectar.\n\nAperte Enter (ou X no controle) e clique em SIM na pergunta do Windows.\n\nBackspace (ou bola no controle): seguir sem liberar") + erro).c_str(), nullptr);
                if (tecla == kTeclaNao)
                {
                    loga("[online] seguindo sem o firewall liberado\n");
                    break;
                }
                if (tecla != kTeclaSim)
                    continue;
                mksm_firewall::pedeLiberacao();
                if (mksm_firewall::liberado())
                {
                    loga("[online] firewall liberado\n");
                    break;
                }
                erro = "\n\n" + tr("Continua bloqueado: aperte Enter de novo e clique em SIM.");
            }
        }

        // Convidado: um código de convite ou um endereço que existe, do atalho ou colado na tela de espera.
        sockaddr_storage alvo{};
        socklen_t alvoLen = 0;
        Convite convite;
        if (!host)
        {
            const auto serve = [&] {
                if (decodifica(endereco, convite))
                    return true;
                convite = Convite{};
                return resolve(endereco, porta, alvo, alvoLen);
            };
            std::string erro;
            if (!endereco.empty() && !serve())
            {
                loga("[online] não achei o endereço %s (nem é um código de convite)\n", endereco.c_str());
                endereco.clear(), erro = "\n\n" + naoReconheci;
            }
            if (endereco.empty())
                loga("[online] esperando o código de convite na janela (Ctrl+V)\n");
            while (endereco.empty())
            {
                if (!espera)
                    return;
                std::string colado = cola(titulo + tr("Cole aqui (Ctrl+V) o código que o anfitrião mandou.\n\nNa mesma rede, também vale o endereço dele.") + erro, "");
                // Teste sem ninguém colar (scripts/teste_online.sh, CODIGO=2): o código de convite num arquivo.
                if (static const char *arq = std::getenv("MKSM_ONLINE_CODIGO_ARQ"); colado.empty() && arq && *arq)
                    colado = leArquivo(arq);
                if (!vazio(colado) && (!coladoValido(colado, endereco, porta, true) || !serve()))
                    endereco.clear(), erro = "\n\n" + naoReconheci;
            }
        }
        bool modoCodigo = !host && !convite.cs.empty();

        // A porta pedida; se outro programa está com ela, qualquer uma livre (o código leva o número certo).
        int familia = AF_INET6;
        for (const int f : {AF_INET6, AF_INET}) // sem IPv6 no sistema, só o IPv4
            for (const int p : {host ? std::atoi(porta.c_str()) : 0, 0})
                if (g.sock == kSemSock && (host || modoCodigo || f == alvo.ss_family))
                    familia = f, g.sock = abre(f, static_cast<uint16_t>(p));
        if (g.sock == kSemSock)
        {
            loga("[online] não consegui abrir uma porta UDP (pedida: %s)\n", porta.c_str());
            return;
        }

        // Códigos (O4): o do anfitrião é o convite, com a chave do ponto de encontro (M7). O de resposta, do convidado, vai
        // sozinho por ele; só aparece na tela se os serviços não responderem.
        std::vector<Candidato> meus;
        if (host || modoCodigo)
        {
            cola(titulo + tr("Descobrindo os endereços deste PC..."), "");
            meus = meusCandidatos(familia);
        }
        std::string meuCodigo, aviso; // aviso: outra versão, sala fechada, código errado. Vai para a tela, não só para o registro
        std::vector<std::pair<sockaddr_storage, socklen_t>> furos; // para onde mandar (candidatos do outro)
        std::optional<Relogio::time_point> achei; // desde quando cada lado sabe onde o outro está
        auto inicioEspera = Relogio::now();
        bool temWelcome = false, conectou = false;
        const auto paraFuros = [&](const std::vector<Candidato> &cs) {
            furos.clear();
            for (const Candidato &c : cs)
            {
                sockaddr_storage a{};
                socklen_t l = 0;
                if (paraSocket(c, familia, a, l)) furos.push_back({a, l});
            }
        };
        const auto entraPorCodigo = [&] { // convidado, com `convite` lido
            if (meus.empty())
                meus = meusCandidatos(familia);
            modoCodigo = true, g.sessao = convite.sessao, meuCodigo = codifica({g.sessao, meus, {}});
            paraFuros(convite.cs);
            achei.reset(), aviso.clear(), inicioEspera = Relogio::now(), temWelcome = false;
            if (convite.temChave())
                mksm_encontro::comeca(convite.chave, false), mksm_encontro::publica(meuCodigo);
            loga("[online] código de resposta: %s\n", meuCodigo.c_str());
            loga("[online] conectando pelo código de convite (%zu candidatos do anfitrião)\n", convite.cs.size());
        };
        const auto respostaDoConvidado = [&](const std::string &txt, const char *por) { // anfitrião
            Convite r;
            if (!decodifica(txt, r) || r.temChave() || r.sessao != g.sessao)
                return false;
            paraFuros(r.cs), achei = Relogio::now(), aviso.clear();
            mksm_encontro::publica(meuCodigo); // conta ao convidado que chegou
            loga("[online] código de resposta %s: %zu candidatos do convidado\n", por, r.cs.size());
            return true;
        };
        std::string enderecos;
        if (host)
        {
            std::random_device rd;
            convite.sessao = rd() | 1u, convite.chave = mksm_encontro::sorteia();
            g.sessao = convite.sessao, meuCodigo = codifica({g.sessao, meus, convite.chave});
            mksm_encontro::comeca(convite.chave, true);
            loga("[online] código de convite: %s\n", meuCodigo.c_str());
            if (!std::getenv("MKSM_RELOGIO"))
                defineEnv("MKSM_RELOGIO", std::to_string(static_cast<long long>(std::time(nullptr))));
            enderecos = meuEndereco(AF_INET);
            if (const uint16_t p = portaLocal(); !enderecos.empty() && p != 47800u)
                enderecos += ":" + std::to_string(p);
            loga("[online] esperando o convidado na porta UDP %u (este PC: %s)\n", portaLocal(), enderecos.empty() ? "?" : enderecos.c_str());
        }
        else if (modoCodigo)
            entraPorCodigo();
        else
            loga("[online] conectando em %s:%s\n", endereco.c_str(), porta.c_str());

        // Aperto de mão, antes de o jogo começar, sem prazo (fechar a janela sai). O convidado manda hello; o anfitrião responde
        // com welcome (atraso, hora fixa, idioma, widescreen e o tamanho do pacote da sessão: as configurações do jogo, o cartão
        // de memória, a árvore do RPG e, se os do convidado forem outros, os lutadores extras). O convidado pede os pedaços que
        // faltam até completar, confere o hash, grava a sessão e manda pronto.
        const std::filesystem::path mods = dirMods();
        const uint64_t modsAqui = hashPasta(mods), elfHash = hashArquivo(elf);
        const std::string semMods = host ? montaSessao(cartao, dirRpg(), nullptr) : std::string();
        std::string comMods; // montado se o convidado precisar
        const std::string *sessao = &semMods;
        const auto partesDe = [](size_t bytes) { return static_cast<uint32_t>((bytes + kTamParte - 1u) / kTamParte); };
        std::string recebida;
        std::vector<bool> tem;
        // Anfitrião: endereços de onde já veio um hello válido. Por código, o convidado manda o hello por vários caminhos
        // (rede de casa, IPv6, público) e segue pelo do primeiro welcome que receber: o pedido que vier de qualquer um deles
        // vale, e esse passa a ser o caminho.
        std::vector<std::pair<sockaddr_storage, socklen_t>> validos;
        const auto veioDeValido = [&validos](const sockaddr_storage &de, socklen_t deLen) {
            if (std::none_of(validos.begin(), validos.end(), [&de](const auto &v) { return mesmoEndereco(de, v.first); }))
                return false;
            g.outro = de, g.outroLen = deLen;
            return true;
        };
        uint32_t faltam = 0u;
        uint64_t esperado = 0u;
        uint8_t buf[2048];
        auto ultimoPedido = Relogio::now() - std::chrono::seconds(1), ultimaTela = ultimoPedido, ultimoFuro = ultimoPedido, ultimaPorta = Relogio::now();
        const auto welcome = [&] {
            Escreve w = cabecalho(kWelcome);
            w.v(kProto), w.v(g.atraso), w.v(static_cast<uint64_t>(std::strtoull(std::getenv("MKSM_RELOGIO"), nullptr, 10)));
            char idioma[8]{};
            std::strncpy(idioma, mksm_idioma::codigo(mksm_idioma::atual()), sizeof(idioma) - 1);
            w.raw(idioma, sizeof(idioma));
            w.v(static_cast<uint8_t>(mksmWidescreen()));
            w.v(static_cast<uint32_t>(sessao->size())), w.v(partesDe(sessao->size())), w.v(hashBytes(sessao->data(), sessao->size())), w.v(elfHash);
            w.v(static_cast<uint8_t>(g.consertoMusica));
            manda(w);
        };
        const auto semServicos = [&] { return mksm_encontro::noAr() == 0 && ha(inicioEspera) >= 8.0; };
        const auto texto = [&]() -> std::string {
            const std::string semCaminho = tr("Os dois se acharam, mas a internet de um dos lados não deixa a ligação direta.\nO que resolve: instalem o Tailscale (grátis) nos dois PCs e abram uma sala nova.\nO passo a passo está no LEIA-ME.");
            const int s = static_cast<int>(ha(inicioEspera));
            char tempo[24], parte[24];
            std::snprintf(tempo, sizeof(tempo), "  %d:%02d", s / 60, s % 60);
            if (host)
            {
                const std::string t = titulo + tr("1. Mande este código ao seu amigo (já está copiado: é só colar no WhatsApp):") + "\n\n" + emLinhas(meuCodigo) + "\n\n" +
                                      tr("2. Ele abre o jogo, vai em F1, Online, Entrar, e cola o código. O resto é sozinho.") + "\n\n";
                const std::string rede = enderecos.empty() ? "" : "\n\n" + tr("Na mesma rede, ele também pode entrar pelo endereço:") + " " + enderecos;
                if (achei)
                    return t + (ha(*achei) < 25.0 ? tr("O amigo colou o código: conectando...") + tempo : semCaminho) + rede;
                if (semServicos())
                    return t + tr("Os serviços que acham o amigo não responderam: peça o código de resposta dele e cole aqui (Ctrl+V).") + rede;
                return t + tr(mksm_encontro::noAr() ? "Esperando o amigo colar o código..." : "Procurando a internet...") + tempo + rede;
            }
            if (temWelcome)
            {
                std::snprintf(parte, sizeof(parte), " %u%%", tem.empty() ? 100u : static_cast<unsigned>(100u * (tem.size() - faltam) / tem.size()));
                return titulo + tr("Recebendo o jogo salvo do anfitrião...") + parte;
            }
            const std::string naoRespondeu = tr("O anfitrião ainda não respondeu. Confira se o jogo dele está na tela de espera do online e se o código é o de agora: ele muda toda vez que a sala abre. Código novo: aperte Ctrl+V aqui.");
            if (!modoCodigo)
                return titulo + tr("Conectando em") + " " + endereco + tempo + (s < 8 ? "" : "\n\n" + naoRespondeu);
            if (achei)
                return titulo + (ha(*achei) < 25.0 ? tr("O anfitrião respondeu: conectando...") + tempo : semCaminho);
            if (semServicos())
                return titulo + tr("Mande este código de resposta ao anfitrião (já está copiado):") + "\n\n" + emLinhas(meuCodigo) + "\n\n" + tr("Conectando...") + tempo;
            return titulo + tr("Conectando...") + tempo + (s < 10 ? "" : "\n\n" + naoRespondeu);
        };
        while (!conectou)
        {
            const auto agora = Relogio::now();
            if (agora - ultimaTela >= std::chrono::milliseconds(33))
            {
                ultimaTela = agora;
                std::string colado = cola(aviso.empty() ? texto() : texto() + "\n\n" + aviso, host || (modoCodigo && !achei && semServicos()) ? meuCodigo : "");
                // Teste sem ninguém colar (scripts/teste_online.sh, CODIGO=1): o código de resposta num arquivo.
                if (static const char *arq = std::getenv("MKSM_ONLINE_RESPOSTA_ARQ"); colado.empty() && arq && *arq && host && furos.empty())
                    colado = leArquivo(arq);
                if (const std::string r = mksm_encontro::recebe(); !r.empty())
                {
                    if (host)
                        respostaDoConvidado(r, "pelo ponto de encontro");
                    else if (!achei)
                        achei = agora, aviso.clear(), loga("[online] o anfitrião respondeu pelo ponto de encontro\n");
                }
                if (Convite novo; !vazio(colado))
                {
                    if (host ? !respostaDoConvidado(colado, "colado") : !decodifica(colado, novo))
                        aviso = naoReconheci;
                    else if (!host)
                        convite = novo, entraPorCodigo();
                }
            }
            // Perfuração: o anfitrião manda furos aos candidatos do convidado (abre o roteador e o firewall dele para a
            // resposta); o convidado por código manda o hello a todos os do anfitrião.
            if (host && !furos.empty() && agora - ultimoFuro >= std::chrono::milliseconds(100))
            {
                Escreve w = cabecalho(kFuro);
                w.v(g.sessao);
                for (const auto &[a, l] : furos)
                    mandaPara(w, a, l);
                ultimoFuro = agora;
            }
            if (host && agora - ultimaPorta >= std::chrono::seconds(10))
                seguraPorta(), ultimaPorta = agora;
            if (!host && agora - ultimoPedido >= std::chrono::milliseconds(temWelcome ? 40 : 200))
            {
                ultimoPedido = agora;
                if (!temWelcome)
                {
                    Escreve w = cabecalho(kHello);
                    w.v(kProto), w.v(modoCodigo ? g.sessao : 0u), w.v(modsAqui), w.v(uint8_t{1}); // 1: tem o conserto da música
                    if (modoCodigo)
                        for (const auto &[a, l] : furos)
                            mandaPara(w, a, l);
                    else
                    {
                        g.outro = alvo, g.outroLen = alvoLen;
                        manda(w);
                    }
                }
                else
                    g.outro = alvo, g.outroLen = alvoLen;
                if (temWelcome)
                { // pede até 64 pedaços que faltam
                    Escreve w = cabecalho(kMsgPede);
                    uint8_t n = 0;
                    const size_t ondeN = w.n;
                    w.v(n);
                    for (uint32_t i = 0; i < tem.size() && n < 64u; ++i)
                        if (!tem[i])
                            w.v(i), ++n;
                    std::memcpy(w.b + ondeN, &n, 1);
                    manda(w);
                }
            }
            size_t n = 0;
            sockaddr_storage de{};
            socklen_t deLen = 0;
            if (!recebe(buf, sizeof(buf), n, de, deLen, 20))
                continue;
            Le r{buf, n, 5};
            const uint8_t tipo = buf[4];
            if (host)
            {
                if (tipo == kHello)
                {
                    const uint32_t proto = r.v<uint32_t>(), sessaoDele = r.v<uint32_t>();
                    const bool temProto = r.ok; // o hello das outras versões pode ser mais curto
                    const uint64_t modsDele = r.v<uint64_t>();
                    if (temProto && proto != kProto)
                    {
                        if (aviso.empty()) // o hello vem cinco vezes por segundo
                            loga("[online] o convidado tem outra versão do online (protocolo %u, aqui %u)\n", proto, kProto);
                        Escreve w = cabecalho(kWelcome); // só o protocolo: o convidado mostra o aviso em vez de esperar calado
                        w.v(kProto);
                        mandaPara(w, de, deLen);
                        aviso = tr("O amigo abriu outra versão do jogo: os dois precisam da mesma versão (a mesma pasta portátil ou o mesmo zip).");
                    }
                    else if (r.ok && sessaoDele != 0u && sessaoDele != g.sessao) // código de uma sala que já fechou
                        mandaPara(cabecalho(kSalaFechada), de, deLen);
                    else if (r.ok) // sessão 0: entrou pelo endereço
                    {
                        g.consertoMusica = r.v<uint8_t>() == 1u && r.ok; // a 2.2 não manda este byte
                        g.outro = de, g.outroLen = deLen;
                        if (std::none_of(validos.begin(), validos.end(), [](const auto &v) { return doOutro(v.first); }))
                            validos.push_back({de, deLen});
                        if (modsDele != modsAqui && comMods.empty())
                            comMods = montaSessao(cartao, dirRpg(), &mods);
                        sessao = modsDele != modsAqui ? &comMods : &semMods;
                        welcome();
                    }
                }
                else if (tipo == kMsgPede && veioDeValido(de, deLen))
                {
                    const uint8_t k = r.v<uint8_t>();
                    for (uint8_t i = 0; i < k && r.ok; ++i)
                    {
                        const uint32_t idx = r.v<uint32_t>();
                        if (!r.ok || idx >= partesDe(sessao->size()))
                            break;
                        Escreve w = cabecalho(kMsgParte);
                        const size_t de0 = static_cast<size_t>(idx) * kTamParte, tam = std::min(kTamParte, sessao->size() - de0);
                        w.v(idx), w.v(static_cast<uint16_t>(tam)), w.raw(sessao->data() + de0, tam);
                        manda(w);
                    }
                }
                else if (tipo == kPing && veioDeValido(de, deLen))
                {
                    Escreve w = cabecalho(kPong);
                    w.raw(buf + 5, std::min<size_t>(n - 5, 8));
                    manda(w);
                }
                else if ((tipo == kMsgPronto || tipo == kQuadros) && veioDeValido(de, deLen))
                {
                    const uint8_t atraso = r.v<uint8_t>(); // o escolhido pelo convidado (O5); nos quadros, o 1º byte
                    if (r.ok && atraso >= 1u && atraso <= 8u)
                        g.atraso = atraso;
                    conectou = true; // (quadros: o pronto se perdeu e o convidado já começou)
                }
            }
            else if (tipo == kWelcome && !temWelcome)
            {
                alvo = de, alvoLen = deLen; // por código: o caminho que respondeu (rede de casa, público ou IPv6)
                const uint32_t proto = r.v<uint32_t>();
                const bool temProto = r.ok; // o anfitrião de outra versão manda só o protocolo
                const uint32_t atraso = r.v<uint32_t>();
                const uint64_t relogio = r.v<uint64_t>();
                char idioma[8]{};
                r.raw(idioma, sizeof(idioma));
                idioma[sizeof(idioma) - 1] = '\0';
                const uint8_t wide = r.v<uint8_t>();
                const uint32_t tamanho = r.v<uint32_t>(), nPartes = r.v<uint32_t>();
                esperado = r.v<uint64_t>();
                const uint64_t elfDele = r.v<uint64_t>();
                if (!r.ok || proto != kProto)
                {
                    loga("[online] o anfitrião tem outra versão do online (protocolo %u, aqui %u)\n", proto, kProto);
                    if (temProto && proto != kProto)
                        aviso = tr("O anfitrião abriu outra versão do jogo: os dois precisam da mesma versão (a mesma pasta portátil ou o mesmo zip).");
                    continue;
                }
                if (elfDele != elfHash)
                {
                    loga("[online] AVISO: o jogo (ELF) do anfitrião é diferente deste: vai dessincronizar\n");
                    g.isoDiferente = true;
                }
                if (tamanho > 256u * 1024u * 1024u || nPartes != partesDe(tamanho))
                    continue;
                g.consertoMusica = r.v<uint8_t>() == 1u && r.ok; // nem este
                g.atraso = g.atrasoMin = std::clamp<uint32_t>(atraso, 1u, 8u);
                defineEnv("MKSM_RELOGIO", std::to_string(relogio));
                mksmSetWidescreen(wide != 0u); // o fator de aspecto fica na RAM do jogo: o do anfitrião nos dois
                // Textos do jogo no idioma do anfitrião (ficam na RAM: idiomas diferentes = memórias diferentes)
                int achou = -1;
                for (int i = 0; i < mksm_idioma::quantos(); ++i)
                    if (std::strcmp(mksm_idioma::codigo(i), idioma) == 0)
                        achou = i;
                if (achou >= 0)
                    mksm_idioma::escolhe(achou);
                else
                    loga("[online] o idioma do anfitrião (%s) não existe aqui: os textos vão diferir\n", idioma);
                recebida.assign(tamanho, '\0');
                tem.assign(nPartes, false);
                faltam = nPartes;
                temWelcome = true;
                ultimoPedido = Relogio::now() - std::chrono::seconds(1);
            }
            else if (tipo == kSalaFechada && modoCodigo && !temWelcome)
                aviso = tr("Este código é de uma sala que já fechou: peça o código novo ao anfitrião e cole aqui (Ctrl+V).");
            else if (tipo == kMsgParte && temWelcome)
            {
                const uint32_t idx = r.v<uint32_t>();
                const uint16_t tam = r.v<uint16_t>();
                if (!r.ok || idx >= tem.size() || tem[idx] || static_cast<size_t>(idx) * kTamParte + tam > recebida.size() || r.at + tam > r.n)
                    continue;
                std::memcpy(recebida.data() + static_cast<size_t>(idx) * kTamParte, buf + r.at, tam);
                tem[idx] = true, --faltam;
            }
            if (!host && temWelcome && faltam == 0u)
            {
                if (hashBytes(recebida.data(), recebida.size()) != esperado || !aplicaSessao(recebida))
                {
                    loga("[online] a sessão do anfitrião chegou errada: pedindo de novo\n");
                    tem.assign(tem.size(), false), faltam = static_cast<uint32_t>(tem.size());
                    continue;
                }
                // O5: mede a ida e volta (6 pings, até 1,5 s) e escolhe o atraso; o anfitrião usa o mesmo (vai no pronto)
                double pior = 0.0;
                int voltas = 0;
                const auto fimPing = Relogio::now() + std::chrono::milliseconds(1500);
                auto proximoPing = Relogio::now();
                for (uint32_t seq = 0; Relogio::now() < fimPing && voltas < 6;)
                {
                    if (Relogio::now() >= proximoPing && seq < 12u)
                    {
                        Escreve w = cabecalho(kPing);
                        w.v(seq++), w.v(agoraMs());
                        manda(w);
                        proximoPing = Relogio::now() + std::chrono::milliseconds(40);
                    }
                    size_t n2 = 0;
                    sockaddr_storage de2{};
                    socklen_t de2Len = 0;
                    if (recebe(buf, sizeof(buf), n2, de2, de2Len, 10) && buf[4] == kPong && doOutro(de2))
                    {
                        Le rp{buf, n2, 5};
                        (void)rp.v<uint32_t>();
                        const uint32_t t = rp.v<uint32_t>();
                        if (rp.ok)
                            pior = std::max(pior, static_cast<double>(agoraMs() - t)), ++voltas;
                    }
                }
                g.atraso = atrasoPara(voltas ? pior : 100.0, g.atraso);
                loga("[online] ida e volta: pior %.1f ms em %d medidas; atraso de %u quadros\n", pior, voltas, g.atraso);
                for (int i = 0; i < 3; ++i)
                {
                    Escreve w = cabecalho(kMsgPronto);
                    w.v(static_cast<uint8_t>(g.atraso));
                    manda(w);
                }
                conectou = true;
            }
        }
        mksm_encontro::para();
        defineEnv("MKSM_DETERMINISTICO", "1");
        for (uint32_t k = 1; k <= g.atraso; ++k) // os primeiros quadros, antes de qualquer botão chegar: ninguém aperta nada
            g.local.poe(k, Entrada{}), g.remoto.poe(k, Entrada{});
        g.ultimoLocal = g.contiguoRemoto = g.atraso;
        g.atrasoDele = g.atraso;
        g.ultimoPacote = Relogio::now();
        g.ativo = true;
        g.rede = std::thread(lacoRede);
        std::atexit(encerrar); // para quem sai sem passar pelo fim do PS2Runtime::run (thread viva na destruição de g abortaria)
        loga("[online] conectado (%s), atraso de %u quadros, hora fixa %s, sessão de %zu bytes%s\n", host ? "anfitrião" : "convidado",
                     g.atraso, std::getenv("MKSM_RELOGIO"), host ? sessao->size() : recebida.size(), g.consertoMusica ? "" : " (o outro não tem o conserto da música: vale sem ele)");
    }

    namespace
    {
        // O5: a cada 2 s (120 quadros), o atraso que a segunda pior ida e volta desde o último ajuste pede (um pico sozinho não
        // conta). Sobe de uma vez e desce um quadro depois de 10 s pedindo menos. Cada PC muda só o seu: os botões levam o
        // número do quadro, e quem recebe não precisa saber. Sob g.m.
        void ajustaAtraso(uint32_t k, bool relata = true)
        {
            if (k % 120u != 0u)
                return;
            const double pior = g.voltaPior[1] > 0.0 ? g.voltaPior[1] : g.voltaPior[0];
            g.voltaPior[0] = g.voltaPior[1] = 0.0;
            if (pior <= 0.0)
                return; // sem medida
            const uint32_t alvo = atrasoPara(pior, g.atrasoMin), antes = g.atraso;
            if (alvo > g.atraso)
                g.atraso = alvo, g.janelasCalmas = 0u;
            else if (alvo < g.atraso && ++g.janelasCalmas >= 5u)
                --g.atraso, g.janelasCalmas = 0u;
            else if (alvo >= g.atraso)
                g.janelasCalmas = 0u;
            if (g.atraso != antes && relata)
                loga("[online] atraso %u -> %u quadros (pior ida e volta %.0f ms, quadro %u)\n", antes, g.atraso, pior, k);
        }
    }

    void controle(int port, uint8_t *data)
    {
        if (!g.ativo)
            return;
        std::unique_lock<std::mutex> lock(g.m);
        if (port == 0)
        {
            const uint32_t k = ++g.quadro;
            if (g.resyncEm != 0u && k == g.resyncEm && !g.caiu) // correção de dessincronia marcada para este quadro (O6)
                resincroniza(lock);
            // teste: MKSM_ONLINE_TESTE_DESSINC=<quadro>[,<n>], o convidado estraga um byte da RAM livre (0xEF800) nesse quadro,
            // e de novo a cada n (dois jogos que não são iguais: uma correção não resolve)
            static const std::array<uint32_t, 2> estraga = [] {
                std::array<uint32_t, 2> e{};
                if (const char *v = std::getenv("MKSM_ONLINE_TESTE_DESSINC"))
                    std::sscanf(v, "%u,%u", &e[0], &e[1]);
                return e;
            }();
            if (estraga[0] && !g.anfitriao && g.ee && (k == estraga[0] || (estraga[1] && k > estraga[0] && (k - estraga[0]) % estraga[1] == 0u)))
            {
                g.ee[0xEF800u] ^= 0x5Au;
                loga("[online] teste: byte 0xEF800 estragado no quadro %u\n", k);
            }
            Entrada eu;
            std::memcpy(eu.b, data + 2, 6);
            if (!g.acoes.empty()) // uma ação do RPG por quadro (a janela raramente manda mais)
                std::memcpy(eu.b + 6, g.acoes.front().data(), 3), g.acoes.pop_front();
            // Atrasado: pede para passar 1 + os vblanks inteiros de atraso (o 1º o jogo usa como o do fim do quadro; os outros
            // são os que ele pula, como o pulo de quadro do offline).
            static const bool semPulo = std::getenv("MKSM_ONLINE_SEM_PULO") != nullptr; // teste: nos dois PCs
            if (const int64_t atraso = g.atrasoNs.exchange(0, std::memory_order_relaxed); !semPulo && atraso > 4'000'000)
                eu.b[9] = static_cast<uint8_t>(std::min<int64_t>(3, 1 + atraso / 16'683'333));
            if (g.caiu) // sessão encerrada: o outro jogador fica parado, o local segue no controle dele
            {
                g.esticaNs.store(0, std::memory_order_relaxed); // o ritmo era para esperar o outro: ligado, segurava o jogo em 48 quadros/s
                (g.anfitriao ? g.p1 : g.p2) = eu, (g.anfitriao ? g.p2 : g.p1) = Entrada{};
                if (const uint32_t n = eu.b[9] & 3u)
                    g.pulos = n, g.pulados += n;
            }
            else
            {
                ajustaAtraso(k);
                if (const uint32_t alvo = k + g.atraso; alvo > g.ultimoLocal)
                {
                    // o atraso subiu: os quadros do meio repetem os botões do último (sem a ação do RPG nem o pedido de pulo)
                    Entrada repete = g.local.de(g.ultimoLocal);
                    std::memset(repete.b + 6, 0, kEntrada - 6);
                    for (uint32_t f = g.ultimoLocal + 1u; f < alvo; ++f)
                        g.local.poe(f, repete);
                    g.local.poe(alvo, eu);
                    g.ultimoLocal = alvo;
                }
                else if (eu.b[6] != 0u) // o atraso desceu: este quadro já tem botão; a ação do RPG vai no próximo
                    g.acoes.push_front({eu.b[6], eu.b[7], eu.b[8]});
                manda(pacoteQuadros());
                if (!g.caiu && !g.remoto.tem(k))
                {
                    const auto antes = Relogio::now();
                    bool avisou = false;
                    while (!g.caiu && !g.remoto.tem(k))
                    {
                        g.cv.wait_for(lock, std::chrono::milliseconds(50));
                        if (!avisou && Relogio::now() - g.ultimoPacote > std::chrono::seconds(3))
                        {
                            avisou = true;
                            loga("[online] sem notícia do outro PC há 3 s (quadro %u): esperando\n", k);
                        }
                    }
                    const double ms = std::chrono::duration<double, std::milli>(Relogio::now() - antes).count();
                    ++g.esperas, g.esperaMs += ms, g.esperaPiorMs = std::max(g.esperaPiorMs, ms);
                    g.esperouVblank.store(true, std::memory_order_relaxed);
                }
                // O5, ritmo: a minha folga (botões do outro além deste quadro) contra a dele. A diferença é o dobro dos quadros
                // que este PC está à frente, mais a diferença dos atrasos (cada PC tem o seu); à frente um quadro ou mais, cada
                // vblank espera 1 ms a mais por meio quadro (até 4).
                static const bool semRitmo = std::getenv("MKSM_ONLINE_SEM_RITMO") != nullptr;
                const int frente = g.folgaDele - static_cast<int>(static_cast<int64_t>(g.contiguoRemoto) - k) -
                                   (static_cast<int>(g.atraso) - static_cast<int>(g.atrasoDele));
                g.esticaNs.store(!semRitmo && frente >= 2 ? std::min(frente - 1, 4) * 1'000'000 : 0, std::memory_order_relaxed);
                const Entrada meu = g.local.de(k), dele = g.caiu && !g.remoto.tem(k) ? Entrada{} : g.remoto.de(k);
                g.p1 = g.anfitriao ? meu : dele, g.p2 = g.anfitriao ? dele : meu;
                if (const uint32_t n = std::max(meu.b[9] & 3u, dele.b[9] & 3u)) // um dos dois atrasou: os dois passam n vblanks (O5)
                    g.pulos = n, g.pulados += n;
                if (g.ee) // uma fatia por quadro; no último da janela (k % kHashCada == kHashCada - 1), o hash dela
                {
                    const uint32_t i = k % kHashCada;
                    if (i == 0u)
                        g.hashAndando = HashRam{};
                    g.hashAndando.fatia(g.ee, inicioFatia(i), inicioFatia(i + 1u));
                    if (i == kHashCada - 1u)
                    {
                        const uint64_t h = g.hashAndando.fim();
                        const uint32_t slot = (k / kHashCada) % 64u;
                        g.meusHashes[slot] = h, g.meusHashesQuadro[slot] = k;
                        g.hashQuadro = k, g.hashValor = h;
                    }
                }
            }
            const bool apertado = (g.p2.b[0] & g.p2.b[1]) != 0xFFu; // segurado na troca de tela: só vale depois de soltar
            g.soAnfitriao = !g.caiu && g.ee && (soAnfitriao(g.ee) || (g.soAnfitriao && apertado));
            if (g.soAnfitriao) // os botões do convidado soltos; a ação do RPG e o pedido de pulo dele seguem
                std::memcpy(g.p2.b, Entrada{}.b, 6);
            std::memcpy(data + 2, g.p1.b, 6);
            const uint16_t b1 = static_cast<uint16_t>(g.p1.b[0] | g.p1.b[1] << 8), b2 = static_cast<uint16_t>(g.p2.b[0] | g.p2.b[1] << 8);
            const Entrada e1 = g.p1, e2 = g.p2;
            lock.unlock();
            aplicaAcao(0, e1), aplicaAcao(1, e2);
            habilidades(0, b1), habilidades(1, b2);
            return;
        }
        if (port == 1)
            std::memcpy(data + 2, g.p2.b, 6);
    }

    int64_t ritmo(bool &esperou, int64_t atrasoNs)
    {
        static const bool semRitmo = std::getenv("MKSM_ONLINE_SEM_RITMO") != nullptr;
        const bool esperouOutro = g.ativo && g.esperouVblank.exchange(false, std::memory_order_relaxed);
        esperou = esperouOutro && !semRitmo;
        if (g.ativo) // atrasado por conta própria (sem ter esperado o outro): pulo combinado (O5)
            g.atrasoNs.store(esperouOutro ? 0 : atrasoNs, std::memory_order_relaxed);
        const int64_t ns = g.ativo ? g.esticaNs.load(std::memory_order_relaxed) : 0;
        if (ns > 0)
            g.esticados.fetch_add(1u, std::memory_order_relaxed), g.esticadoNs.fetch_add(ns, std::memory_order_relaxed);
        return ns;
    }

    bool pulo(bool gasta)
    {
        if (gasta && g.pulos)
            --g.pulos;
        return g.pulos != 0u;
    }

    void encerrar()
    {
        if (!g.ativo)
            return;
        bool avisa = false;
        {
            std::lock_guard<std::mutex> lock(g.m);
            avisa = !g.caiu;
            encerraSessao(true); // solta a GameThread, que pode estar esperando os botões do outro
        }
        g.sair.store(true, std::memory_order_relaxed);
        if (g.rede.joinable())
            g.rede.join();
        for (int i = 0; avisa && i < 5; ++i) // UDP perde pacote, e sem o aviso o outro espera 30 s
        {
            manda(cabecalho(kTchau));
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    void reiniciar(const char *valor)
    {
        if (emSessao())
            return;
        for (const auto &[k, antes] : g_envAntes) // a sessão que acabou trocou cartão, RPG e configurações: o jogo novo começa sem elas
            poeEnv(k.c_str(), antes.value_or(""));
        poeEnv("MKSM_ONLINE", valor);
        std::fflush(nullptr);
#if defined(_WIN32)
        SetEnvironmentVariableA("MKSM_ONLINE", valor); // o bloco do sistema, que o processo novo herda
        std::vector<wchar_t> exe(32768);
        GetModuleFileNameW(nullptr, exe.data(), static_cast<DWORD>(exe.size()));
        std::wstring linha = GetCommandLineW();
        STARTUPINFOW si{}; // a saída e o log seguem no mesmo lugar (o Jogar-medindo.bat grava num arquivo)
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdInput = GetStdHandle(STD_INPUT_HANDLE), si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE), si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
        PROCESS_INFORMATION pi{};
        if (!CreateProcessW(exe.data(), linha.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &si, &pi))
        {
            loga("[online] não consegui reiniciar o jogo (erro %lu)\n", static_cast<unsigned long>(GetLastError()));
            return;
        }
        CloseHandle(pi.hThread), CloseHandle(pi.hProcess);
        std::_Exit(0);
#else
        // A linha de comando inteira: no portátil, o ld-linux da pasta e o --library-path vêm antes do executável.
        std::ifstream f("/proc/self/cmdline", std::ios::binary);
        std::string tudo((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        f.close();
        std::vector<char *> argv;
        for (size_t i = 0; i < tudo.size(); i += std::strlen(tudo.data() + i) + 1)
            argv.push_back(tudo.data() + i);
        argv.push_back(nullptr);
        // No jogo novo só ficam a saída e o log abertos (janela, som e arquivos fecham no exec).
        std::error_code ec;
        for (const auto &e : std::filesystem::directory_iterator("/proc/self/fd", ec))
            if (const int fd = std::atoi(e.path().filename().c_str()); fd > 2)
                fcntl(fd, F_SETFD, FD_CLOEXEC);
        if (argv.size() > 1)
            execv("/proc/self/exe", argv.data());
        loga("[online] não consegui reiniciar o jogo (%s)\n", std::strerror(errno));
#endif
    }

    std::string alerta()
    {
        if (!g.ativo)
            return "";
        std::lock_guard<std::mutex> lock(g.m);
        const auto ha = [](Relogio::time_point t) { return std::chrono::duration<double>(Relogio::now() - t).count(); };
        if (g.caiu)
            return ha(g.caiuEm) < 10.0 ? mksm_idioma::tr(g.saiu ? "O outro jogador saiu: o jogo segue só com você" : "A conexão caiu: o jogo segue só com você") : "";
        char s[160] = {};
        if (const double calado = ha(g.ultimoPacote); calado >= 3.0)
            std::snprintf(s, sizeof(s), mksm_idioma::tr("Sem resposta do outro PC há %d s (o jogo espera até 30 s)"), static_cast<int>(calado));
        return s;
    }

    std::string status()
    {
        if (!g.ativo)
            return "";
        std::lock_guard<std::mutex> lock(g.m);
        if (g.caiu)
            return "";
        char s[160];
        std::snprintf(s, sizeof(s), mksm_idioma::tr("%s · ping %.0f ms · atraso %u"), mksm_idioma::tr(g.anfitriao ? "Anfitrião" : "Convidado"),
                      g.pingMs, g.atraso);
        std::string r = s;
        if (g.dessincAberta && !g.semCorrecao) // some quando a correção termina (O6)
            r += std::string(" · ") + mksm_idioma::tr("DESSINCRONIA");
        if (g.soAnfitriao && !g.anfitriao)
            r += std::string(" · ") + mksm_idioma::tr("o anfitrião comanda até a escolha dos personagens");
        if (g.semCorrecao)
            r += std::string(" · ") + mksm_idioma::tr("os dois jogos não são iguais: fechem e abram na mesma versão");
        if (g.isoDiferente)
            r += std::string(" · ") + mksm_idioma::tr("ISO diferente do anfitrião");
        return r;
    }

    bool autoteste()
    {
        if (!mksm_encontro::autoteste() || !mksm_firewall::autoteste()) return false;
        bool host = false;
        std::string e, p;
        if (!parse("hospedar", host, e, p) || !host || p != "47800") return false;
        if (!parse("hospedar:5000", host, e, p) || !host || p != "5000") return false;
        if (!parse("entrar:192.168.0.10", host, e, p) || host || e != "192.168.0.10" || p != "47800") return false;
        if (!parse("entrar:casa.exemplo:1234", host, e, p) || e != "casa.exemplo" || p != "1234") return false;
        if (!parse("entrar:[2001:db8::1]:99", host, e, p) || e != "2001:db8::1" || p != "99") return false;
        if (!parse("entrar:2001:db8::1", host, e, p) || e != "2001:db8::1" || p != "47800") return false;
        if (parse("entrar:", host, e, p) || parse("xyz", host, e, p)) return false;
        if (!parse("entrar", host, e, p) || host || !e.empty()) return false;
        if (atrasoPara(0.0, 2u) != 2u || atrasoPara(30.0, 1u) != 2u || atrasoPara(80.0, 2u) != 3u || atrasoPara(120.0, 2u) != 5u ||
            atrasoPara(1000.0, 2u) != 8u || atrasoPara(10.0, 1u) != 1u)
            return false;
        for (mksm_encontro::Chave chave : {mksm_encontro::Chave{}, mksm_encontro::Chave{7, 0, 9}}) // códigos de resposta e de convite: ida e volta
        {
            Convite c{0xDEADBEEFu, std::vector<Candidato>(3), chave}, volta;
            candidatoDe("192.168.0.107", 47800, c.cs[0]), candidatoDe("2804:14c:5b:8e9e::1a2b", 47800, c.cs[1]), candidatoDe("177.10.200.3", 61234, c.cs[2]);
            const std::string cod = codifica(c);
            std::string end, por; // colado com espaço e quebra de linha no fim vale; lixo e vazio não
            if (!coladoValido(" " + cod + " \r\n", end, por, false) || end != cod || coladoValido("ABC-12", end, por, false) || coladoValido(" \n", end, por, false))
                return false;
            if (!decodifica(cod, volta) || volta.sessao != 0xDEADBEEFu || volta.chave != chave || volta.cs.size() != 3 || volta.cs[2].porta != 61234 ||
                volta.cs[1].familia != 6 || std::memcmp(volta.cs[1].addr, c.cs[1].addr, 16) != 0)
                return false;
            std::string minusculo = cod;
            for (char &ch : minusculo) ch = static_cast<char>(ch >= 'A' && ch <= 'Z' ? ch + 32 : ch);
            if (!decodifica(minusculo, volta) || !decodifica(emLinhas(cod), volta)) return false; // como aparece na tela, em linhas
            std::string errado = cod; // um erro de digitação é recusado
            errado[3] = errado[3] == 'A' ? 'B' : 'A';
            if (decodifica(errado, volta) || decodifica("192.168.0.10", volta) || decodifica(cod.substr(0, 20), volta)) return false;
        }
        for (int n = 0; n < 744; ++n) // todo nó da árvore passa inteiro pela fila do lockstep
        {
            acao(kAcaoNo, n);
            Entrada x;
            std::memcpy(x.b + 6, g.acoes.back().data(), 3);
            g.acoes.pop_back();
            if (x.b[6] != kAcaoNo || noDaAcao(x) != n) return false;
        }
        // caminhos que chegam pela rede (pacote da sessão)
        if (!caminhoSeguro("BASLUS-21087/icon.sys") || !caminhoSeguro("rpg_mc0_slot1.ini") || caminhoSeguro("../x") ||
            caminhoSeguro("a/../b") || caminhoSeguro("/etc/passwd") || caminhoSeguro("") || !chaveDoJogo("RPG_XP") || chaveDoJogo("MKSM_ONLINE") ||
            !chaveDoJogo("MKSM_SKIP_INTRO") || chaveDoJogo("PS2X_VOL_MASTER"))
            return false;
        {
            std::vector<uint8_t> ram(0x772000u, 0);
            const uint64_t h0 = hashRam(ram.data(), ram.size());
            ram[0x771684u] = 0x67u;
            if (hashRam(ram.data(), ram.size()) != h0) return false;
            ram[0x771688u] = 1u;
            if (hashRam(ram.data(), ram.size()) == h0) return false;
            // a RAM inteira em kHashCada fatias (como no jogo) dá o mesmo hash que de uma vez
            std::vector<uint8_t> grande(kRamJogo);
            for (size_t i = 0; i < grande.size(); ++i) grande[i] = static_cast<uint8_t>(i * 2654435761u >> 13);
            HashRam f;
            for (uint32_t i = 0; i < kHashCada; ++i) f.fatia(grande.data(), inicioFatia(i), inicioFatia(i + 1u));
            if (inicioFatia(kHashCada) != kRamJogo || f.fim() != hashRam(grande.data(), grande.size())) return false;
        }
        { // O5: o atraso automático sobe de uma vez, ignora um pico sozinho e só desce depois de 5 ajustes pedindo menos
            const uint32_t a0 = g.atraso, m0 = g.atrasoMin;
            g.atraso = g.atrasoMin = 2u, g.janelasCalmas = 0u;
            const auto passo = [](double pior, double segunda, uint32_t k)
            { g.voltaPior[0] = pior, g.voltaPior[1] = segunda; ajustaAtraso(k, false); return g.atraso; };
            bool ok = passo(400.0, 30.0, 120u) == 2u && passo(160.0, 160.0, 240u) == 6u && passo(10.0, 10.0, 250u) == 6u; // 250: fora da hora
            for (uint32_t i = 0; i < 4u && ok; ++i)
                ok = passo(10.0, 10.0, 360u + 120u * i) == 6u;
            ok = ok && passo(10.0, 10.0, 840u) == 5u && passo(0.0, 0.0, 960u) == 5u && passo(10.0, 0.0, 1080u) == 5u;
            g.atraso = a0, g.atrasoMin = m0, g.janelasCalmas = 0u, g.voltaPior[0] = g.voltaPior[1] = 0.0;
            if (!ok) return false;
        }
        Anel a;
        Entrada x;
        x.b[0] = 0x12;
        a.poe(5, x);
        if (!a.tem(5) || a.tem(5 + kAnel) || a.tem(4) || a.tem(0) || a.de(5).b[0] != 0x12) return false;
        a.poe(5 + kAnel, Entrada{});
        if (a.tem(5) || !a.tem(5 + kAnel)) return false;
        // ida e volta de um pacote de quadros (em g, ainda desligado; desfeito no fim)
        for (uint32_t k = 1; k <= 40; ++k)
        {
            Entrada e;
            e.b[0] = static_cast<uint8_t>(k), e.b[5] = static_cast<uint8_t>(k * 3u), e.b[6] = static_cast<uint8_t>(k == 20u ? kAcaoAtalho : kAcaoNada), e.b[8] = 0xFFu;
            g.local.poe(k, e);
        }
        g.ultimoLocal = 40u, g.ackRemoto = 2u, g.hashQuadro = 60u, g.hashValor = 0x1234u;
        g.contiguoRemoto = 8u; // do outro já chegaram 1..8 (o pacote leva a confirmação)
        for (uint32_t k = 1; k <= 8; ++k)
            g.remoto.poe(k, Entrada{});
        Escreve w = pacoteQuadros(); // 32 quadros: 9..40 (o limite do pacote)
        Le r{w.b, w.n, 5};
        recebeQuadros(r); // o "outro" recebe o nosso: ida e volta no mesmo estado
        bool ok = r.ok && w.b[4] == kQuadros && g.contiguoRemoto == 40u && g.remoto.de(40).b[0] == 40u && g.remoto.de(9).b[5] == 27u &&
                  g.ackRemoto == 8u && g.remoto.de(20).b[6] == kAcaoAtalho && static_cast<int8_t>(g.remoto.de(20).b[8]) == -1 && g.remoto.de(21).b[6] == 0u;
        g.local = Anel{}, g.remoto = Anel{}, g.ultimoLocal = g.ackRemoto = g.contiguoRemoto = g.hashQuadro = 0u;
        g.hashValor = 0u, g.ecoTs = 0u, g.pingMs = 0.0, g.hashesConferidos = 0u;
        return ok;
    }
}

int64_t mksmRitmoOnline(bool &esperou, int64_t atrasoNs) { return mksm_online::ritmo(esperou, atrasoNs); } // EeScheduler.cpp, VBlankStart (O5)
bool mksmPuloOnline(bool gasta) { return mksm_online::pulo(gasta); } // EeScheduler.cpp, checkpointDue (O5)
