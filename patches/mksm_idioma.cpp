#include "mksm_idioma.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <vector>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace mksm_idioma
{
    namespace
    {
#include "mksm_idioma_en.inc" // kIngles: a tabela inglesa, também gravada como idioma_modelo.txt

        struct Idioma
        {
            std::string codigo, nome;
            std::unordered_map<std::string, std::string> t;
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

        // Uma linha por texto: "<português> = <tradução>"; "@nome = <nome do idioma>"; # no começo comenta.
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
                if (k == "@nome" && !v.empty())
                    id.nome = v;
                else if (k.empty() || v.empty() || marcadores(k) != marcadores(v))
                {
                    ++ruins;
                    if (origem != "autoteste")
                        std::fprintf(stderr, "[idioma] %s linha %d ignorada (falta \" = \" ou os %% não batem)\n", origem.c_str(), linha);
                }
                else
                    id.t[k] = v;
            }
            return ruins;
        }

        bool autoteste()
        {
            Idioma x;
            return marcadores("Nível %d · %+.1f%% e %s, 25% de vida") == "%d %+.1f %s " && marcadores("50% mais") == "" &&
                   carrega("# c\n@nome = X\nA %d = B %d\nC %d = D %s\nE = \n", x, "autoteste") == 2 && x.nome == "X" &&
                   x.t.size() == 1 && x.t["A %d"] == "B %d";
        }

        std::vector<Idioma> &lista()
        {
            static std::vector<Idioma> l = [] {
                if (!autoteste())
                    std::fprintf(stderr, "[idioma] autoteste falhou\n");
                std::vector<Idioma> v(2);
                v[0].codigo = "pt", v[0].nome = "Português";
                v[1].codigo = "en", v[1].nome = "English";
                carrega(kIngles, v[1], "inglês embutido");
                namespace fs = std::filesystem;
                const char *ini = std::getenv("MKSM_INI");
                if (!ini || !*ini)
                    return v;
                const fs::path dir = fs::path(ini).parent_path();
                std::ofstream(dir / "idioma_modelo.txt", std::ios::trunc) << kIngles;
                std::vector<fs::path> arquivos;
                std::error_code ec;
                for (const fs::directory_entry &e : fs::directory_iterator(dir.empty() ? fs::path(".") : dir, ec))
                {
                    const std::string n = e.path().filename().string();
                    if (n.size() > 12 && n.rfind("idioma_", 0) == 0 && n.substr(n.size() - 4) == ".txt" && n != "idioma_modelo.txt")
                        arquivos.push_back(e.path());
                }
                std::sort(arquivos.begin(), arquivos.end());
                for (const fs::path &p : arquivos)
                {
                    const std::string n = p.filename().string(), cod = n.substr(7, n.size() - 11);
                    std::ifstream in(p, std::ios::binary);
                    std::string texto(1 << 20, '\0'); // até 1 MB
                    in.read(texto.data(), static_cast<std::streamsize>(texto.size()));
                    texto.resize(static_cast<size_t>(in.gcount()));
                    auto it = std::find_if(v.begin(), v.end(), [&](const Idioma &i) { return i.codigo == cod; });
                    if (it == v.end()) // idioma novo; o arquivo de um que já existe completa ou corrige a tabela dele
                        v.push_back(Idioma{cod, cod, {}}), it = v.end() - 1;
                    carrega(texto, *it, n);
                }
                return v;
            }();
            return l;
        }

        // MKSM_IDIOMA (do mksm.ini), senão o do sistema ("pt_BR.UTF-8", "pt-BR"); sem tabela para ele, inglês.
        int inicial()
        {
            std::string pedido;
            if (const char *e = std::getenv("MKSM_IDIOMA"); e && *e)
                pedido = e;
            else
            {
#if defined(_WIN32)
                wchar_t w[LOCALE_NAME_MAX_LENGTH] = {};
                if (GetUserDefaultLocaleName(w, LOCALE_NAME_MAX_LENGTH) > 0)
                    for (const wchar_t *c = w; *c && *c < 128; ++c)
                        pedido += static_cast<char>(*c);
#else
                for (const char *var : {"LC_ALL", "LC_MESSAGES", "LANG"})
                    if (const char *e = std::getenv(var); e && *e)
                    {
                        pedido = e;
                        break;
                    }
#endif
            }
            const std::vector<Idioma> &l = lista();
            for (int i = 0; i < static_cast<int>(l.size()); ++i)
                if (pedido == l[i].codigo)
                    return i;
            for (int i = 0; i < static_cast<int>(l.size()); ++i) // "pt_BR" -> "pt"
                if (pedido.size() > l[i].codigo.size() && pedido.rfind(l[i].codigo, 0) == 0 && !std::isalpha(static_cast<unsigned char>(pedido[l[i].codigo.size()])))
                    return i;
            return 1;
        }

        std::atomic<int> g_atual{-1};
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
        if (i <= 0 || !pt || !*pt)
            return pt;
        const auto &t = lista()[static_cast<size_t>(i)].t;
        const auto it = t.find(pt);
        return it == t.end() ? pt : it->second.c_str();
    }
    const char *tr(const std::string &pt) { return tr(pt.c_str()); }
}
