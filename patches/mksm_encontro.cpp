// Ver mksm_encontro.h. Uma thread solta por serviço: um DNS parado não segura o jogo nem a saída dele (a sala vive enquanto
// alguma thread a usa).
#include "mksm_encontro.h"

#include <atomic>
#include <chrono>
#include <cstring>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <utility>

#if PS2X_HAS_FFMPEG
extern "C"
{
#include <libavutil/aes_ctr.h>
#include <libavutil/hmac.h>
}

#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace mksm_encontro
{
    namespace
    {
#if defined(_WIN32)
        using Sock = SOCKET;
        const Sock kSemSock = INVALID_SOCKET;
        void fechaSock(Sock s) { closesocket(s); }
        void semBloqueio(Sock s) { u_long sim = 1; ioctlsocket(s, FIONBIO, &sim); }
        bool depois() { return WSAGetLastError() == WSAEWOULDBLOCK; }
        bool pronto(Sock s, bool escrita, int ms)
        {
            WSAPOLLFD p{s, static_cast<SHORT>(escrita ? POLLWRNORM : POLLRDNORM), 0};
            return WSAPoll(&p, 1, ms) > 0;
        }
        constexpr int kSemSinal = 0;
#else
        using Sock = int;
        const Sock kSemSock = -1;
        void fechaSock(Sock s) { close(s); }
        void semBloqueio(Sock s) { fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK); }
        bool depois() { return errno == EWOULDBLOCK || errno == EAGAIN || errno == EINTR; }
        bool pronto(Sock s, bool escrita, int ms)
        {
            pollfd p{s, static_cast<short>(escrita ? POLLOUT : POLLIN), 0};
            return poll(&p, 1, ms) > 0;
        }
        constexpr int kSemSinal = MSG_NOSIGNAL;
#endif
        using Relogio = std::chrono::steady_clock;
        using std::chrono::milliseconds;
        constexpr const char *kServicos[] = {"broker.hivemq.com", "broker.emqx.io", "test.mosquitto.org"};
        constexpr size_t kMaxPacote = 4096u; // o código cabe em ~200 bytes: maior que isto não é nosso

        std::string aleatorio(size_t n)
        {
            static std::random_device rd; // no Windows, o rand_s; no Linux, o do sistema
            static std::mutex m;
            std::lock_guard<std::mutex> lock(m);
            std::string r(n, '\0');
            for (char &c : r) c = static_cast<char>(rd());
            return r;
        }
        std::string hex(const std::string &b)
        {
            std::string r;
            for (unsigned char c : b) r += "0123456789abcdef"[c >> 4], r += "0123456789abcdef"[c & 15];
            return r;
        }

        // ---- cifra ----
        std::string hmac(const std::string &chave, const std::string &dados)
        {
            std::string r(32, '\0');
            AVHMAC *h = av_hmac_alloc(AV_HMAC_SHA256);
            if (!h) return {};
            const int n = av_hmac_calc(h, reinterpret_cast<const uint8_t *>(dados.data()), static_cast<unsigned>(dados.size()),
                                       reinterpret_cast<const uint8_t *>(chave.data()), static_cast<unsigned>(chave.size()),
                                       reinterpret_cast<uint8_t *>(r.data()), 32u);
            av_hmac_free(h);
            return n == 32 ? r : std::string();
        }
        std::string aesCtr(const std::string &chave16, const std::string &iv16, const std::string &dados)
        {
            std::string r(dados.size(), '\0');
            AVAESCTR *a = av_aes_ctr_alloc();
            if (!a) return {};
            const bool ok = av_aes_ctr_init(a, reinterpret_cast<const uint8_t *>(chave16.data())) >= 0;
            if (ok)
            {
                av_aes_ctr_set_full_iv(a, reinterpret_cast<const uint8_t *>(iv16.data()));
                av_aes_ctr_crypt(a, reinterpret_cast<uint8_t *>(r.data()), reinterpret_cast<const uint8_t *>(dados.data()), static_cast<int>(dados.size()));
            }
            av_aes_ctr_free(a);
            return ok ? r : std::string();
        }
        // Cada uso da chave do convite tem a sua derivada. O assunto de quem manda ("a" = anfitrião, "c" = convidado) entra na
        // assinatura: a mensagem de um lado não serve no lugar da do outro.
        std::string deriva(const Chave &k, const char *uso) { return hmac(std::string(k.begin(), k.end()), uso); }
        struct Cofre
        {
            std::string cifra, assinatura;
            explicit Cofre(const Chave &k) : cifra(deriva(k, "cifra").substr(0, 16)), assinatura(deriva(k, "assinatura")) {}
            std::string fecha(char papel, const std::string &texto) const // iv (16), texto cifrado, assinatura (16)
            {
                const std::string iv = aleatorio(16), c = iv + aesCtr(cifra, iv, texto);
                return c + hmac(assinatura, papel + c).substr(0, 16);
            }
            bool abre(char papel, const std::string &p, std::string &texto) const
            {
                if (p.size() < 33u || p.size() > kMaxPacote) return false;
                const std::string c = p.substr(0, p.size() - 16u), certa = hmac(assinatura, papel + c).substr(0, 16);
                unsigned dif = certa.size() != 16u;
                for (size_t i = 0; i < certa.size(); ++i) dif |= static_cast<unsigned char>(certa[i] ^ p[c.size() + i]);
                if (dif) return false;
                texto = aesCtr(cifra, c.substr(0, 16), c.substr(16));
                return !texto.empty();
            }
        };

        // ---- MQTT 3.1.1, só o necessário (QoS 0) ----
        std::string pacote(uint8_t tipo, const std::string &corpo)
        {
            std::string p(1, static_cast<char>(tipo));
            size_t n = corpo.size();
            do
            {
                const size_t b = n & 0x7Fu;
                n >>= 7;
                p += static_cast<char>(n ? b | 0x80u : b);
            } while (n);
            return p + corpo;
        }
        std::string texto16(const std::string &s) { return std::string{static_cast<char>(s.size() >> 8), static_cast<char>(s.size())} + s; }
        // Tira um pacote inteiro do começo de `e`. Falso = ainda falta chegar; `ruim` = não é MQTT ou é grande demais.
        bool tiraPacote(std::string &e, uint8_t &tipo, std::string &corpo, bool &ruim)
        {
            size_t tam = 0, at = 1;
            for (int desl = 0;; desl += 7, ++at)
            {
                if (desl > 21) return ruim = true, false;
                if (at >= e.size()) return false;
                tam |= static_cast<size_t>(e[at] & 0x7F) << desl;
                if (!(e[at] & 0x80)) break;
            }
            ++at;
            if (tam > kMaxPacote) return ruim = true, false;
            if (e.size() < at + tam) return false;
            tipo = static_cast<uint8_t>(e[0]), corpo = e.substr(at, tam);
            e.erase(0, at + tam);
            return true;
        }
        bool lePublicacao(uint8_t tipo, const std::string &c, std::string &assunto, std::string &dados)
        {
            if (c.size() < 2u) return false;
            const size_t n = static_cast<size_t>(static_cast<unsigned char>(c[0]) << 8 | static_cast<unsigned char>(c[1]));
            const size_t at = 2u + n + ((tipo >> 1 & 3) ? 2u : 0u); // com QoS vem um número de pacote no meio
            if (at > c.size()) return false;
            assunto = c.substr(2, n), dados = c.substr(at);
            return true;
        }

        struct Sala
        {
            Cofre cofre;
            char eu, ele;
            std::string meuAssunto, assuntoDele;
            std::atomic<bool> parar{false};
            std::atomic<int> noAr{0};
            std::mutex m;
            std::string publicar, recebido, ultimo; // sob m
            Sala(const Chave &k, bool anfitriao) : cofre(k), eu(anfitriao ? 'a' : 'c'), ele(anfitriao ? 'c' : 'a')
            {
                const std::string base = "mksmrpg/" + hex(deriva(k, "assunto").substr(0, 16)) + "/";
                meuAssunto = base + eu, assuntoDele = base + ele;
            }
        };
        std::shared_ptr<Sala> g_sala; // só a thread principal troca

        bool manda(Sock k, const std::string &p) { return send(k, p.data(), static_cast<int>(p.size()), kSemSinal) == static_cast<int>(p.size()); }

        Sock conecta(const char *host, const std::atomic<bool> &parar)
        {
            addrinfo dica{}, *res = nullptr;
            dica.ai_family = AF_UNSPEC, dica.ai_socktype = SOCK_STREAM;
            if (getaddrinfo(host, "1883", &dica, &res) != 0) return kSemSock;
            Sock s = kSemSock;
            for (const addrinfo *a = res; a && s == kSemSock && !parar; a = a->ai_next)
            {
                s = socket(a->ai_family, SOCK_STREAM, IPPROTO_TCP);
                if (s == kSemSock) continue;
                semBloqueio(s);
                int erro = 0;
                socklen_t n = sizeof(erro);
                (void)connect(s, a->ai_addr, static_cast<socklen_t>(a->ai_addrlen));
                if (!pronto(s, true, 4000) || getsockopt(s, SOL_SOCKET, SO_ERROR, reinterpret_cast<char *>(&erro), &n) != 0 || erro != 0)
                    fechaSock(s), s = kSemSock;
            }
            freeaddrinfo(res);
            return s;
        }

        void conversa(Sock k, Sala &s)
        {
            const std::string id = "mk" + hex(aleatorio(8));
            if (!manda(k, pacote(0x10, texto16("MQTT") + std::string{4, 2, 0, 60} + texto16(id)))) // versão 4, sessão limpa, 60 s
                return;
            const auto comeco = Relogio::now();
            auto publicou = comeco - std::chrono::seconds(10), sinal = comeco;
            std::string chegando, corpo, assunto, dados, texto;
            bool inscrito = false, vivo = true;
            while (vivo && !s.parar)
            {
                if (pronto(k, false, 50))
                {
                    char b[2048];
                    const auto n = recv(k, b, sizeof(b), 0);
                    if (n == 0 || (n < 0 && !depois())) break;
                    if (n > 0) chegando.append(b, static_cast<size_t>(n));
                    uint8_t tipo = 0;
                    bool ruim = false;
                    while (vivo && tiraPacote(chegando, tipo, corpo, ruim))
                    {
                        if (tipo >> 4 == 2) // CONNACK
                            vivo = corpo.size() >= 2u && corpo[1] == 0 &&
                                   manda(k, pacote(0x82, std::string{0, 1} + texto16(s.assuntoDele) + std::string(1, '\0')));
                        else if (tipo >> 4 == 9 && !inscrito) // SUBACK
                            inscrito = true, ++s.noAr;
                        else if (tipo >> 4 == 3 && lePublicacao(tipo, corpo, assunto, dados) && assunto == s.assuntoDele && s.cofre.abre(s.ele, dados, texto))
                        {
                            std::lock_guard<std::mutex> lock(s.m);
                            if (texto != s.ultimo) s.recebido = s.ultimo = texto;
                        }
                    }
                    if (ruim) break;
                }
                const auto agora = Relogio::now();
                if (!inscrito)
                {
                    if (agora - comeco > std::chrono::seconds(8)) break;
                    continue;
                }
                if (agora - publicou >= milliseconds(1500))
                {
                    std::string t;
                    {
                        std::lock_guard<std::mutex> lock(s.m);
                        t = s.publicar;
                    }
                    if (!t.empty())
                        vivo = manda(k, pacote(0x30, texto16(s.meuAssunto) + s.cofre.fecha(s.eu, t))), publicou = agora;
                }
                if (agora - sinal >= std::chrono::seconds(30))
                    vivo = vivo && manda(k, pacote(0xC0, "")), sinal = agora;
            }
            if (inscrito) --s.noAr;
            manda(k, pacote(0xE0, ""));
        }

        void atende(std::shared_ptr<Sala> s, const char *host)
        {
            while (!s->parar)
            {
                if (const Sock k = conecta(host, s->parar); k != kSemSock)
                    conversa(k, *s), fechaSock(k);
                for (int i = 0; i < 30 && !s->parar; ++i)
                    std::this_thread::sleep_for(milliseconds(100));
            }
        }
    }

    Chave sorteia()
    {
        Chave k{};
        const std::string r = aleatorio(k.size());
        std::memcpy(k.data(), r.data(), k.size());
        return k;
    }
    void comeca(const Chave &chave, bool anfitriao)
    {
        para();
        g_sala = std::make_shared<Sala>(chave, anfitriao);
        for (const char *host : kServicos)
            std::thread(atende, g_sala, host).detach();
    }
    void publica(const std::string &texto)
    {
        if (!g_sala) return;
        std::lock_guard<std::mutex> lock(g_sala->m);
        g_sala->publicar = texto;
    }
    std::string recebe()
    {
        if (!g_sala) return {};
        std::lock_guard<std::mutex> lock(g_sala->m);
        return std::exchange(g_sala->recebido, {});
    }
    int noAr() { return g_sala ? g_sala->noAr.load() : 0; }
    void para()
    {
        if (g_sala) g_sala->parar = true;
        g_sala.reset();
    }

    bool autoteste()
    {
        const auto b = [](const char *h) {
            std::string r;
            for (; h[0] && h[1]; h += 2) r += static_cast<char>(std::stoi(std::string(h, 2), nullptr, 16));
            return r;
        };
        // vetores públicos: RFC 4231 (HMAC-SHA256, caso 2) e NIST SP 800-38A F.5.1 (AES-128-CTR, bloco 1)
        if (hex(hmac("Jefe", "what do ya want for nothing?")) != "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843")
            return false;
        if (hex(aesCtr(b("2b7e151628aed2a6abf7158809cf4f3c"), b("f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff"), b("6bc1bee22e409f96e93d7e117393172a"))) !=
            "874d6191b620e3261bef6864990db6ce")
            return false;
        Chave k1{}, k2{};
        k1[0] = 1, k2[0] = 2;
        const Cofre c1(k1), c2(k2);
        std::string p = c1.fecha('c', "ABCDE-12345"), t;
        if (!c1.abre('c', p, t) || t != "ABCDE-12345" || c1.abre('a', p, t) || c2.abre('c', p, t) || c1.abre('c', "curto", t))
            return false; // outro papel, outra chave e lixo são recusados
        p[20] ^= 1;
        if (c1.abre('c', p, t)) return false; // mexido no caminho
        // pacote MQTT que chega aos pedaços, com o seguinte grudado; tamanho absurdo é recusado
        const std::string corpo = texto16("x/y") + std::string(300, 'd'), fio = pacote(0x30, corpo) + pacote(0xD0, "");
        std::string chegando, um, assunto, dados;
        uint8_t tipo = 0;
        bool ruim = false;
        int n = 0;
        for (char ch : fio)
        {
            chegando += ch;
            while (tiraPacote(chegando, tipo, um, ruim))
                if (++n == 1 && (!lePublicacao(tipo, um, assunto, dados) || assunto != "x/y" || dados.size() != 300u)) return false;
        }
        if (n != 2 || ruim || tipo != 0xD0u || !chegando.empty()) return false;
        std::string enorme("\x30\xFF\xFF\xFF\x7F", 5);
        return !tiraPacote(enorme, tipo, um, ruim) && ruim && !lePublicacao(0x30, std::string("\xFF\xFFzz", 4), assunto, dados);
    }
}
#else // sem o FFmpeg (a cifra vem dele): só o código de resposta na mão
namespace mksm_encontro
{
    Chave sorteia() { return {}; }
    void comeca(const Chave &, bool) {}
    void publica(const std::string &) {}
    std::string recebe() { return {}; }
    int noAr() { return 0; }
    void para() {}
    bool autoteste() { return true; }
}
#endif
