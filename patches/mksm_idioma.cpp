#include "mksm_idioma.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>
#include <unordered_map>
#include <vector>

namespace mksm_idioma
{
    namespace
    {
#include "mksm_idioma_en.inc" // kIngles: as telas do runtime em inglês
#include "mksm_idioma_pt.inc" // kPortuguesJogo: os textos do jogo em português
#include "mksm_idioma_es.inc" // kEspanol: as telas e os textos do jogo em espanhol

        struct Idioma
        {
            std::string codigo, nome;
            std::unordered_map<std::string, std::string> t; // telas do runtime: português -> tradução (UTF-8)
            std::map<uint32_t, std::string> jogo;            // textos do jogo: número -> texto (Latin-1, a fonte do jogo)
        };

        // Marcadores do printf na ordem (%d, %+d, %.1f, %s, %lld; %% e "25% de" não contam): a tradução tem de ter os
        // mesmos, senão o snprintf leria os argumentos errados (fronteira de confiança: o arquivo é do usuário).
        std::string marcadores(const std::string &s)
        {
            std::string out;
            for (size_t i = 0; i < s.size(); ++i)
            {
                if (s[i] != '%')
                    continue;
                size_t j = i + 1;
                if (j < s.size() && s[j] == '%')
                {
                    i = j;
                    continue;
                }
                while (j < s.size() && std::strchr("+-#0", s[j]))
                    ++j;
                while (j < s.size() && (std::isdigit(static_cast<unsigned char>(s[j])) || s[j] == '.'))
                    ++j;
                while (j < s.size() && std::strchr("lhz", s[j]))
                    ++j;
                if (j < s.size() && std::strchr("diuxXfFgGeEcsp", s[j]))
                    out += s.substr(i, j - i + 1) + ' ', i = j;
            }
            return out;
        }

        std::string apara(const std::string &s)
        {
            const size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
            return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
        }
    }

    // Texto do arquivo (UTF-8, "\n" escrito quebra a linha) -> bytes da fonte do jogo (Latin-1). A fonte tem os
    // acentos e sinais (á é í ó ú â ê ô à ç ü ñ ¿ ¡…) menos ã, õ, º e ª: viram a, o, o e a. O que não existe em Latin-1 vira "?".
    std::string paraJogo(const std::string &v)
    {
        std::string out;
        for (size_t i = 0; i < v.size();)
        {
            const unsigned char c = static_cast<unsigned char>(v[i]);
            if (c == '\\' && i + 1 < v.size() && v[i + 1] == 'n')
            {
                out += '\n', i += 2;
                continue;
            }
            uint32_t cp = c;
            size_t n = 1;
            if (c >= 0xF0)
                cp = c & 7u, n = 4;
            else if (c >= 0xE0)
                cp = c & 15u, n = 3;
            else if (c >= 0xC0)
                cp = c & 31u, n = 2;
            else if (c >= 0x80)
                cp = '?';
            for (size_t k = 1; k < n && i + k < v.size(); ++k)
                cp = cp << 6 | (static_cast<unsigned char>(v[i + k]) & 0x3Fu);
            i += n;
            cp = cp == 0xE3 || cp == 0xAA ? 'a' : cp == 0xF5 || cp == 0xBA ? 'o' : cp == 0xC3 ? 'A' : cp == 0xD5 ? 'O' : cp;
            if (cp == 0x2026) // reticências, aspas curvas e travessões que os editores de texto põem sozinhos
            {
                out += "...";
                continue;
            }
            cp = cp == 0x2018 || cp == 0x2019 ? '\'' : cp == 0x201C || cp == 0x201D ? '"' : cp == 0x2013 || cp == 0x2014 ? '-' : cp;
            out += (cp >= 0x20 || cp == '\n') && cp < 0x100 && cp != 0x7F ? static_cast<char>(cp) : '?';
        }
        return out;
    }
    namespace
    {
        // O contrário, para a lista dos textos originais: Latin-1 -> UTF-8, quebra de linha -> "\n".
        std::string doJogo(const std::string &s)
        {
            std::string out;
            for (const char ch : s)
            {
                const unsigned char c = static_cast<unsigned char>(ch);
                if (c == '\n')
                    out += "\\n";
                else if (c < 0x80)
                    out += ch;
                else
                    out += static_cast<char>(0xC0 | c >> 6), out += static_cast<char>(0x80 | (c & 0x3F));
            }
            return out;
        }

        std::string desescapa(std::string s) // "\n" escrito -> quebra de linha (frases das estátuas)
        {
            for (size_t p = 0; (p = s.find("\\n", p)) != std::string::npos; ++p)
                s.replace(p, 2, "\n");
            return s;
        }

        bool numeroJogo(const std::string &k, uint32_t &id)
        {
            if (k.size() < 3 || k.size() > 6 || k[0] != '0' || (k[1] != 'x' && k[1] != 'X') ||
                k.find_first_not_of("0123456789abcdefABCDEF", 2) != std::string::npos)
                return false;
            id = static_cast<uint32_t>(std::strtoul(k.c_str() + 2, nullptr, 16));
            return true;
        }

        // Uma linha por texto: "<português> = <tradução>", "0x<número> = <texto do jogo>", "@nome = <nome do idioma>";
        // # no começo comenta.
        int carrega(const std::string &texto, Idioma &id, const std::string &origem)
        {
            std::istringstream in(texto);
            int linha = 0, ruins = 0;
            for (std::string l; std::getline(in, l);)
            {
                ++linha;
                const std::string a = apara(l);
                if (a.empty() || a[0] == '#')
                    continue;
                const size_t eq = a.find(" = ");
                const std::string k = eq == std::string::npos ? std::string() : apara(a.substr(0, eq)),
                                  v = eq == std::string::npos ? std::string() : apara(a.substr(eq + 3));
                uint32_t num = 0;
                if (k == "@nome" && !v.empty())
                    id.nome = v;
                else if (numeroJogo(k, num) && !v.empty() && v.size() <= 1000)
                    id.jogo[num] = paraJogo(v); // os marcadores são conferidos com o original, na RAM (aplicaJogo)
                else if (k.empty() || v.empty() || numeroJogo(k, num) || marcadores(k) != marcadores(v))
                {
                    ++ruins;
                    if (origem != "autoteste")
                        std::fprintf(stderr, "[idioma] %s linha %d ignorada (falta \" = \" ou os %% não batem)\n", origem.c_str(), linha);
                }
                else
                    id.t[desescapa(k)] = desescapa(v);
            }
            return ruins;
        }

        // Leitor de JSON pequeno para idiomas/falas_<código>.json (fronteira de confiança: o arquivo é do usuário): objetos,
        // listas, textos com escapes (\n \" \\ \uXXXX, com pares substitutos), números, true/false/null; até 32 níveis.
        struct Json
        {
            enum Tipo { Nulo, Logico, Numero, Texto, Lista, Objeto } tipo = Nulo;
            std::string texto; // UTF-8
            double numero = 0;
            std::vector<Json> itens;
            std::vector<std::pair<std::string, Json>> campos;
            const Json *campo(const char *nome) const
            {
                for (const auto &[k, v] : campos)
                    if (k == nome)
                        return &v;
                return nullptr;
            }
        };
        struct LeitorJson
        {
            const std::string &s;
            size_t p = 0;
            int nivel = 0;
            void espacos()
            {
                while (p < s.size() && (s[p] == ' ' || s[p] == '\t' || s[p] == '\r' || s[p] == '\n'))
                    ++p;
            }
            bool literal(const char *w)
            {
                const size_t n = std::strlen(w);
                if (s.compare(p, n, w) != 0)
                    return false;
                p += n;
                return true;
            }
            bool hex4(uint32_t &c)
            {
                c = 0;
                for (int k = 0; k < 4; ++k, ++p)
                {
                    const char h = p < s.size() ? s[p] : '\0';
                    const int d = h >= '0' && h <= '9' ? h - '0' : h >= 'a' && h <= 'f' ? h - 'a' + 10 : h >= 'A' && h <= 'F' ? h - 'A' + 10 : -1;
                    if (d < 0)
                        return false;
                    c = c << 4 | static_cast<uint32_t>(d);
                }
                return true;
            }
            static void utf8(std::string &o, uint32_t c)
            {
                if (c < 0x80)
                    o += static_cast<char>(c);
                else if (c < 0x800)
                    o += static_cast<char>(0xC0 | c >> 6), o += static_cast<char>(0x80 | (c & 0x3F));
                else if (c < 0x10000)
                    o += static_cast<char>(0xE0 | c >> 12), o += static_cast<char>(0x80 | (c >> 6 & 0x3F)), o += static_cast<char>(0x80 | (c & 0x3F));
                else
                    o += static_cast<char>(0xF0 | c >> 18), o += static_cast<char>(0x80 | (c >> 12 & 0x3F)),
                        o += static_cast<char>(0x80 | (c >> 6 & 0x3F)), o += static_cast<char>(0x80 | (c & 0x3F));
            }
            bool texto(std::string &o)
            {
                if (p >= s.size() || s[p] != '"')
                    return false;
                for (++p; p < s.size();)
                {
                    const char c = s[p++];
                    if (c == '"')
                        return true;
                    if (static_cast<unsigned char>(c) < 0x20)
                        return false;
                    if (c != '\\')
                    {
                        o += c;
                        continue;
                    }
                    const char e = p < s.size() ? s[p++] : '\0';
                    uint32_t u = 0, u2 = 0;
                    switch (e)
                    {
                    case '"': case '\\': case '/': o += e; break;
                    case 'n': o += '\n'; break;
                    case 't': o += '\t'; break;
                    case 'r': o += '\r'; break;
                    case 'b': o += '\b'; break;
                    case 'f': o += '\f'; break;
                    case 'u':
                        if (!hex4(u) || (u >= 0xDC00 && u < 0xE000))
                            return false;
                        if (u >= 0xD800 && u < 0xDC00) // par substituto
                        {
                            if (!literal("\\u") || !hex4(u2) || u2 < 0xDC00 || u2 >= 0xE000)
                                return false;
                            u = 0x10000 + ((u - 0xD800) << 10) + (u2 - 0xDC00);
                        }
                        utf8(o, u);
                        break;
                    default: return false;
                    }
                }
                return false;
            }
            bool valor(Json &v)
            {
                espacos();
                if (p >= s.size() || ++nivel > 32)
                    return false;
                bool ok = false;
                if (s[p] == '{' || s[p] == '[')
                {
                    const bool objeto = s[p++] == '{';
                    v.tipo = objeto ? Json::Objeto : Json::Lista;
                    espacos();
                    if (p < s.size() && s[p] == (objeto ? '}' : ']'))
                        ++p, ok = true;
                    else
                        for (;;)
                        {
                            Json x;
                            std::string k;
                            espacos();
                            if (objeto && (!texto(k) || (espacos(), p >= s.size() || s[p++] != ':')))
                                break;
                            if (!valor(x))
                                break;
                            if (objeto)
                                v.campos.emplace_back(std::move(k), std::move(x));
                            else
                                v.itens.push_back(std::move(x));
                            espacos();
                            if (p < s.size() && s[p] == ',')
                            {
                                ++p;
                                continue;
                            }
                            if (p < s.size() && s[p] == (objeto ? '}' : ']'))
                                ++p, ok = true;
                            break;
                        }
                }
                else if (s[p] == '"')
                    v.tipo = Json::Texto, ok = texto(v.texto);
                else if (literal("true"))
                    v.tipo = Json::Logico, v.numero = 1, ok = true;
                else if (literal("false"))
                    v.tipo = Json::Logico, ok = true;
                else if (literal("null"))
                    ok = true;
                else if (s[p] == '-' || (s[p] >= '0' && s[p] <= '9'))
                {
                    char *fim = nullptr;
                    v.numero = std::strtod(s.c_str() + p, &fim);
                    ok = fim != s.c_str() + p, p = static_cast<size_t>(fim - s.c_str()), v.tipo = Json::Numero;
                }
                --nivel;
                return ok;
            }
        };
        bool leJson(const std::string &s, Json &raiz, size_t &parouEm)
        {
            LeitorJson l{s};
            if (s.rfind("\xEF\xBB\xBF", 0) == 0) // BOM do Bloco de Notas
                l.p = 3;
            bool ok = l.valor(raiz);
            l.espacos();
            ok = ok && l.p == s.size();
            parouEm = l.p;
            return ok;
        }
        // Latin-1 (a fonte do jogo) -> texto JSON entre aspas, em UTF-8.
        std::string jsonTexto(const std::string &latin1)
        {
            std::string o = "\"";
            for (const char ch : latin1)
            {
                const unsigned char c = static_cast<unsigned char>(ch);
                if (c == '"' || c == '\\')
                    o += '\\', o += ch;
                else if (c == '\n')
                    o += "\\n";
                else if (c < 0x20)
                {
                    char b[8];
                    std::snprintf(b, sizeof b, "\\u%04x", c);
                    o += b;
                }
                else
                    LeitorJson::utf8(o, c);
            }
            return o + "\"";
        }

        // As falas dos personagens ("Nome:" e quebra de linha no começo) e a narração da história: o que fica para quem tiver
        // os direitos traduzir (idiomas/falas_<código>.json).
        bool ehFala(uint32_t num, const std::string &t)
        {
            static constexpr uint32_t kNarracao[] = {0x16, 0x17, 0x28, 0x29, 0x2a, 0x2b, 0x48, 0x4c, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7};
            if (std::find(std::begin(kNarracao), std::end(kNarracao), num) != std::end(kNarracao))
                return true;
            const size_t dp = t.find(":\n");
            if (dp == std::string::npos || dp < 2 || dp > 26 || !std::isupper(static_cast<unsigned char>(t[0])))
                return false;
            for (size_t k = 1; k < dp; ++k)
                if (!std::isalpha(static_cast<unsigned char>(t[k])) && !std::strchr(" .'-", t[k]))
                    return false;
            return true;
        }

        // idiomas/falas_<código>.json: aplica as entradas com "traducao" preenchida (as vazias ficam com o original).
        void carregaFalas(const std::string &texto, Idioma &id, const std::string &origem)
        {
            Json raiz;
            size_t parou = 0;
            if (!leJson(texto, raiz, parou))
            {
                const long linha = 1 + std::count(texto.begin(), texto.begin() + static_cast<long>(std::min(parou, texto.size())), '\n');
                std::fprintf(stderr, "[idioma] %s: JSON com erro perto da linha %ld; nada dele foi aplicado\n", origem.c_str(), linha);
                return;
            }
            const Json *falas = raiz.campo("falas");
            if (!falas || falas->tipo != Json::Lista)
            {
                std::fprintf(stderr, "[idioma] %s: falta a lista \"falas\"\n", origem.c_str());
                return;
            }
            int usadas = 0;
            for (const Json &f : falas->itens)
            {
                const Json *num = f.campo("numero"), *tr = f.campo("traducao");
                uint32_t n = 0;
                if (!tr || tr->tipo != Json::Texto || tr->texto.empty())
                    continue;
                const bool ok = num && ((num->tipo == Json::Texto && numeroJogo(num->texto, n)) ||
                                        (num->tipo == Json::Numero && num->numero >= 0 && num->numero < 65536 && (n = static_cast<uint32_t>(num->numero), true)));
                if (!ok || tr->texto.size() > 1000)
                {
                    if (origem != "autoteste")
                        std::fprintf(stderr, "[idioma] %s: uma entrada sem \"numero\" válido (ou com texto longo demais) foi ignorada\n", origem.c_str());
                    continue;
                }
                id.jogo[n] = paraJogo(tr->texto), ++usadas;
            }
            if (usadas && origem != "autoteste")
                std::fprintf(stderr, "[idioma] %s: textos traduzidos aplicados: %d\n", origem.c_str(), usadas);
        }

        bool autotesteJson()
        {
            Idioma x;
            carregaFalas("\xEF\xBB\xBF{\"falas\": [{\"numero\": \"0x1f\", \"original\": \"A\", \"traducao\": \"A\\u00e7\\u00e3o \\\"x\\\"\\nok\"},"
                         " {\"numero\": 32, \"traducao\": \"\\ud83d\\ude00\"}, {\"numero\": \"0x21\", \"traducao\": \"\"}]}", x, "autoteste");
            Json lixo;
            size_t em = 0;
            return x.jogo.size() == 2 && x.jogo[0x1f] == "A\xE7" "ao \"x\"\nok" && x.jogo[32] == "?" && !leJson("{\"a\": [1,]}", lixo, em) && em == 9 &&
                   !leJson("[\"\\ud800\"]", lixo, em) && jsonTexto("\xE7\"\n") == "\"\xC3\xA7\\\"\\n\"" && ehFala(5, "Johnny Cage:\nOi") && !ehFala(5, "Nota: x\ny");
        }

        bool autoteste()
        {
            Idioma x;
            return marcadores("Nível %d · %+.1f%% e %s, 25% de vida") == "%d %+.1f %s " && marcadores("50% mais") == "" &&
                   carrega("# c\n@nome = X\nA %d = B %d\nC %d = D %s\nE = \n0x1f = Ação: não\\nsim\n", x, "autoteste") == 2 &&
                   x.nome == "X" && x.t.size() == 1 && x.t["A %d"] == "B %d" && x.jogo[0x1f] == "A\xE7" "ao: nao\nsim" &&
                   doJogo("A\xE7\n") == "A\xC3\xA7\\n" && paraJogo("l\nã5º") == "l\na5o" && paraJogo("\xE2\x80\x9Cx\xE2\x80\xA6\xE2\x80\x9D") == "\"x...\"" &&
                   autotesteJson();
        }

        std::filesystem::path pasta() // idiomas/ ao lado do mksm.ini; vazia sem MKSM_INI
        {
            const char *ini = std::getenv("MKSM_INI");
            return ini && *ini ? std::filesystem::path(ini).parent_path() / "idiomas" : std::filesystem::path();
        }

        std::vector<Idioma> &lista()
        {
            static std::vector<Idioma> l = [] {
                if (!autoteste())
                    std::fprintf(stderr, "[idioma] autoteste falhou\n");
                std::vector<Idioma> v(3);
                v[0].codigo = "en", v[0].nome = "English";
                v[1].codigo = "pt", v[1].nome = "Português";
                v[2].codigo = "es", v[2].nome = "Español";
                carrega(kIngles, v[0], "inglês embutido");
                carrega(kPortuguesJogo, v[1], "português embutido");
                carrega(kEspanol, v[2], "espanhol embutido");
                namespace fs = std::filesystem;
                const fs::path dir = pasta();
                std::error_code ec;
                if (dir.empty() || (fs::create_directories(dir, ec), ec))
                    return v;
                std::ofstream(dir / "en_modelo.txt", std::ios::trunc) << kIngles; // modelos para quem for traduzir
                std::ofstream(dir / "pt_modelo.txt", std::ios::trunc) << kPortuguesJogo;
                std::ofstream(dir / "es_modelo.txt", std::ios::trunc) << kEspanol;
                std::vector<fs::path> arquivos;
                for (const fs::directory_entry &e : fs::directory_iterator(dir, ec))
                {
                    const std::string n = e.path().filename().string();
                    if (n.size() > 4 && n.substr(n.size() - 4) == ".txt" && n.find("modelo") == std::string::npos &&
                        n.find("original") == std::string::npos && n.find("LEIA") == std::string::npos)
                        arquivos.push_back(e.path());
                }
                std::sort(arquivos.begin(), arquivos.end());
                for (const fs::path &p : arquivos)
                {
                    const std::string n = p.filename().string(), cod = n.substr(0, n.size() - 4);
                    std::ifstream in(p, std::ios::binary);
                    std::string texto(1 << 20, '\0'); // até 1 MB
                    in.read(texto.data(), static_cast<std::streamsize>(texto.size()));
                    texto.resize(static_cast<size_t>(in.gcount()));
                    auto it = std::find_if(v.begin(), v.end(), [&](const Idioma &i) { return i.codigo == cod; });
                    if (it == v.end()) // idioma novo; o arquivo de um que já existe completa ou corrige a tabela dele
                        v.push_back(Idioma{cod, cod, {}, {}}), it = v.end() - 1;
                    carrega(texto, *it, "idiomas/" + n);
                }
                for (size_t i = 1; i < v.size(); ++i) // falas e narração traduzidas por quem tem os direitos
                {
                    std::ifstream in(dir / ("falas_" + v[i].codigo + ".json"), std::ios::binary);
                    std::string texto(4 << 20, '\0'); // até 4 MB
                    in.read(texto.data(), static_cast<std::streamsize>(texto.size()));
                    texto.resize(static_cast<size_t>(in.gcount()));
                    if (!texto.empty())
                        carregaFalas(texto, v[i], "idiomas/falas_" + v[i].codigo + ".json");
                }
                return v;
            }();
            return l;
        }

        int inicial() // MKSM_IDIOMA (do mksm.ini); sem ele, inglês
        {
            const char *pedido = std::getenv("MKSM_IDIOMA");
            const std::vector<Idioma> &l = lista();
            for (int i = 0; pedido && i < static_cast<int>(l.size()); ++i)
                if (l[i].codigo == pedido)
                    return i;
            return 0;
        }

        std::atomic<int> g_atual{-1};

        // Tabela de textos do jogo: [0x5E3768] = um ponteiro por texto; [0x5E376C] = o CRC de cada um, logo depois
        // (o fim da tabela). Os textos ficam em espaços de 128 ou 256 bytes; os traduzidos vão para uma área própria.
        constexpr uint32_t kTabela = 0x5E3768u, kBase = 0x3F00000u, kFim = 0x4000000u;
        uint32_t rd32(const uint8_t *rd, uint32_t a)
        {
            uint32_t v;
            std::memcpy(&v, rd + a, 4);
            return v;
        }
        void wr32(uint8_t *rd, uint32_t a, uint32_t v) { std::memcpy(rd + a, &v, 4); }
        std::string leTexto(const uint8_t *rd, uint32_t a)
        {
            const char *s = reinterpret_cast<const char *>(rd + a);
            return std::string(s, strnlen(s, 1024));
        }
        bool ponteiroDoJogo(uint32_t p) { return p >= 0x100000u && p < 0x2000000u; }

        struct
        {
            uint32_t tab = 0;
            int idioma = -1;
            std::vector<std::pair<uint32_t, uint32_t>> trocados; // número, ponteiro original
            bool original = false;                              // jogo_original.txt já gravado
            int extraVersao = -1;
        } g_jogo;
        // textos trocados pelo runtime por cima do idioma (nome do lutador novo na vaga emprestada); outra thread grava
        std::mutex g_extraMutex;
        std::map<uint32_t, std::string> g_extra;
        std::atomic<int> g_extraVersao{0};

        // falas_<código>.json para cada idioma menos o inglês: as falas e a narração que ele ainda não tem, com o original e
        // "traducao" vazia. Só é criado quando não existe: o arquivo de quem está traduzindo nunca é regravado.
        void gravaFalas(const uint8_t *rd, uint32_t tab, uint32_t n)
        {
            const std::filesystem::path dir = pasta();
            for (size_t i = 1; !dir.empty() && i < lista().size(); ++i)
            {
                const Idioma &id = lista()[i];
                const std::filesystem::path arq = dir / ("falas_" + id.codigo + ".json");
                std::error_code ec;
                if (std::filesystem::exists(arq, ec))
                    continue;
                std::ofstream out(arq, std::ios::binary);
                out << "{\n  \"idioma\": " << jsonTexto(id.codigo) << ",\n  \"como_usar\": "
                    << jsonTexto("Preencha \"traducao\" (vazia, fica o original) e abra o jogo de novo. \\n quebra a linha. Mantenha os "
                                 "simbolos dos botoes (= ^ ~ * | < > { } ] $ @ #) e os %s/%d. Fill in \"traducao\" and restart the game.")
                    << ",\n  \"falas\": [";
                bool primeira = true;
                for (uint32_t k = 0; k < n; ++k)
                {
                    const uint32_t p = rd32(rd, tab + k * 4u);
                    if (!ponteiroDoJogo(p) || id.jogo.count(k))
                        continue;
                    const std::string t = leTexto(rd, p);
                    if (!ehFala(k, t))
                        continue;
                    char num[16];
                    std::snprintf(num, sizeof num, "0x%x", k);
                    out << (primeira ? "\n" : ",\n") << "    {\n      \"numero\": \"" << num << "\",\n      \"original\": " << jsonTexto(t)
                        << ",\n      \"traducao\": \"\"\n    }";
                    primeira = false;
                }
                out << "\n  ]\n}\n";
            }
        }

        void gravaOriginal(const uint8_t *rd, uint32_t tab, uint32_t n)
        {
            const std::filesystem::path dir = pasta();
            if (dir.empty())
                return;
            std::ofstream out(dir / "jogo_original.txt", std::ios::trunc);
            out << "# Textos do jogo como vieram (tirados da RAM do seu jogo; não distribua este arquivo).\n"
                   "# Para traduzir: copie as linhas que quiser para idiomas/<código>.txt e troque o lado direito. Mantenha os\n"
                   "# símbolos dos botões (= ^ ~ * | < > { } ] $ @ #) e os %s/%d. \\n quebra a linha.\n"
                   "# Game texts as shipped (read from your game's RAM; do not share this file). To translate, copy lines into\n"
                   "# idiomas/<code>.txt and change the right side. Keep the button symbols and the %s/%d markers.\n";
            for (uint32_t i = 0; i < n; ++i)
                if (const uint32_t p = rd32(rd, tab + i * 4u); ponteiroDoJogo(p))
                    out << "0x" << std::hex << i << std::dec << " = " << doJogo(leTexto(rd, p)) << '\n';
        }
    }

    int atual()
    {
        int a = g_atual.load(std::memory_order_relaxed);
        if (a < 0)
            a = inicial(), g_atual.store(a, std::memory_order_relaxed);
        return a;
    }
    int quantos() { return static_cast<int>(lista().size()); }
    const char *nome(int i) { return lista()[static_cast<size_t>(std::clamp(i, 0, quantos() - 1))].nome.c_str(); }
    const char *codigo(int i) { return lista()[static_cast<size_t>(std::clamp(i, 0, quantos() - 1))].codigo.c_str(); }
    void escolhe(int i) { g_atual.store(std::clamp(i, 0, quantos() - 1), std::memory_order_relaxed); }

    const char *tr(const char *pt)
    {
        const int i = atual();
        if (!pt || !*pt)
            return pt;
        const auto &t = lista()[static_cast<size_t>(i)].t;
        const auto it = t.find(pt);
        return it == t.end() ? pt : it->second.c_str();
    }
    const char *tr(const std::string &pt) { return tr(pt.c_str()); }

    void sobrepoe(uint32_t num, const char *texto)
    {
        {
            std::lock_guard<std::mutex> trava(g_extraMutex);
            if (texto)
                g_extra[num] = texto;
            else
                g_extra.erase(num);
        }
        g_extraVersao.fetch_add(1, std::memory_order_release);
    }

    void aplicaJogo(uint8_t *rd)
    {
        const uint32_t tab = rd32(rd, kTabela), crc = rd32(rd, kTabela + 4u);
        if (!ponteiroDoJogo(tab) || crc <= tab || crc - tab > 0x10000u) // a tabela ainda não foi carregada
            return;
        const uint32_t n = (crc - tab) / 4u;
        // A tabela mudou de lugar, ou o jogo a recarregou (um ponteiro nosso voltou ao original): começa de novo.
        bool valida = g_jogo.tab == tab;
        if (valida && !g_jogo.trocados.empty())
            valida = rd32(rd, tab + g_jogo.trocados.front().first * 4u) >= kBase;
        if (!valida)
            g_jogo.tab = tab, g_jogo.idioma = -1, g_jogo.trocados.clear();
        const int idioma = atual(); // antes de gravar: carrega os idiomas e cria a pasta idiomas/
        if (!g_jogo.original && g_jogo.trocados.empty())
            gravaOriginal(rd, tab, n), gravaFalas(rd, tab, n), g_jogo.original = true;
        const int extraVersao = g_extraVersao.load(std::memory_order_acquire);
        if (g_jogo.idioma == idioma && g_jogo.extraVersao == extraVersao)
            return;
        g_jogo.extraVersao = extraVersao;
        for (const auto &[num, original] : g_jogo.trocados) // volta ao texto do jogo
            wr32(rd, tab + num * 4u, original);
        g_jogo.trocados.clear();
        g_jogo.idioma = idioma;
        uint32_t livre = kBase;
        auto textos = lista()[static_cast<size_t>(idioma)].jogo;
        {
            std::lock_guard<std::mutex> trava(g_extraMutex);
            for (const auto &[num, texto] : g_extra)
                textos[num] = paraJogo(texto);
        }
        for (const auto &[num, texto] : textos)
        {
            const uint32_t original = num < n ? rd32(rd, tab + num * 4u) : 0u;
            if (!ponteiroDoJogo(original))
                continue;
            if (marcadores(leTexto(rd, original)) != marcadores(texto))
            {
                std::fprintf(stderr, "[idioma] texto 0x%x ignorado: os %%s/%%d não batem com o original\n", num);
                continue;
            }
            if (livre + texto.size() + 1u > kFim)
            {
                std::fprintf(stderr, "[idioma] sem espaço para os textos do jogo a partir do 0x%x\n", num);
                break;
            }
            std::memcpy(rd + livre, texto.c_str(), texto.size() + 1u);
            wr32(rd, tab + num * 4u, livre);
            g_jogo.trocados.push_back({num, original});
            livre = (livre + static_cast<uint32_t>(texto.size()) + 4u) & ~3u;
        }
    }
}
