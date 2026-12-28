#include "mksm_firewall.h"

#if defined(_WIN32)
#include <windows.h>
#include <netfw.h>
#include <shellapi.h>

#include <string>
#include <vector>

namespace mksm_firewall
{
    namespace
    {
        std::wstring exe()
        {
            std::vector<wchar_t> b(32768);
            return std::wstring(b.data(), GetModuleFileNameW(nullptr, b.data(), static_cast<DWORD>(b.size())));
        }
        bool mesmoArquivo(const wchar_t *regra, const std::wstring &este)
        {
            wchar_t aberto[2048];
            const DWORD n = ExpandEnvironmentStringsW(regra, aberto, 2048); // a regra pode usar %ProgramFiles% e afins
            return n > 0 && n <= 2048 && CompareStringOrdinal(aberto, -1, este.c_str(), -1, TRUE) == CSTR_EQUAL;
        }

        struct Perfil { bool ligado, bloqueiaTudo, entradaLivre; };
        // Um perfil de rede: um bloqueio vale mais que qualquer permissão; sem regra nenhuma, vale o padrão de entrada.
        bool passa(const Perfil &p, bool regraBloqueia, bool regraPermite)
        {
            return !p.ligado || (!p.bloqueiaTudo && !regraBloqueia && (regraPermite || p.entradaLivre));
        }

        // Lê as regras de entrada UDP deste programa. Falso = não deu para ler. `nomes`: como cada regra escreve o caminho.
        bool le(bool &livre, std::vector<std::wstring> *nomes)
        {
            const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
            bool leu = false;
            CLSID classe;
            INetFwPolicy2 *politica = nullptr;
            INetFwRules *regras = nullptr;
            IUnknown *u = nullptr;
            IEnumVARIANT *lista = nullptr;
            long perfis = 0;
            if (SUCCEEDED(CLSIDFromProgID(L"HNetCfg.FwPolicy2", &classe)) &&
                SUCCEEDED(CoCreateInstance(classe, nullptr, CLSCTX_INPROC_SERVER, __uuidof(INetFwPolicy2), reinterpret_cast<void **>(&politica))) &&
                SUCCEEDED(politica->get_CurrentProfileTypes(&perfis)) && SUCCEEDED(politica->get_Rules(&regras)) &&
                SUCCEEDED(regras->get__NewEnum(&u)) && SUCCEEDED(u->QueryInterface(IID_IEnumVARIANT, reinterpret_cast<void **>(&lista))))
            {
                leu = true;
                const std::wstring este = exe();
                long bloqueia = 0, permite = 0; // em que perfis
                VARIANT v;
                VariantInit(&v);
                while (lista->Next(1, &v, nullptr) == S_OK)
                {
                    INetFwRule *r = nullptr;
                    if (v.vt == VT_DISPATCH && v.pdispVal && SUCCEEDED(v.pdispVal->QueryInterface(__uuidof(INetFwRule), reinterpret_cast<void **>(&r))))
                    {
                        BSTR app = nullptr;
                        VARIANT_BOOL ligada = VARIANT_FALSE;
                        NET_FW_RULE_DIRECTION lado = NET_FW_RULE_DIR_OUT;
                        NET_FW_ACTION acao = NET_FW_ACTION_BLOCK;
                        long proto = 0, onde = 0;
                        if (SUCCEEDED(r->get_ApplicationName(&app)) && app && mesmoArquivo(app, este) && SUCCEEDED(r->get_Direction(&lado)) &&
                            lado == NET_FW_RULE_DIR_IN && SUCCEEDED(r->get_Enabled(&ligada)) && ligada && SUCCEEDED(r->get_Protocol(&proto)) &&
                            (proto == 17 || proto == 256) && SUCCEEDED(r->get_Action(&acao)) && SUCCEEDED(r->get_Profiles(&onde))) // UDP ou qualquer
                        {
                            (acao == NET_FW_ACTION_ALLOW ? permite : bloqueia) |= onde;
                            if (nomes)
                                nomes->push_back(app);
                        }
                        SysFreeString(app);
                        r->Release();
                    }
                    VariantClear(&v);
                }
                livre = true;
                for (const long p : {1l, 2l, 4l}) // domínio, particular, pública: todos os que estão em uso agora
                    if (perfis & p)
                    {
                        VARIANT_BOOL ligado = VARIANT_FALSE, tudo = VARIANT_FALSE;
                        NET_FW_ACTION padrao = NET_FW_ACTION_BLOCK;
                        politica->get_FirewallEnabled(static_cast<NET_FW_PROFILE_TYPE2>(p), &ligado);
                        politica->get_BlockAllInboundTraffic(static_cast<NET_FW_PROFILE_TYPE2>(p), &tudo);
                        politica->get_DefaultInboundAction(static_cast<NET_FW_PROFILE_TYPE2>(p), &padrao);
                        livre = livre && passa({ligado != VARIANT_FALSE, tudo != VARIANT_FALSE, padrao == NET_FW_ACTION_ALLOW}, bloqueia & p, permite & p);
                    }
            }
            if (lista) lista->Release();
            if (u) u->Release();
            if (regras) regras->Release();
            if (politica) politica->Release();
            if (SUCCEEDED(com)) CoUninitialize();
            return leu;
        }
    }

    bool liberado()
    {
        bool livre = true;
        return !le(livre, nullptr) || livre;
    }

    void pedeLiberacao()
    {
        // Apaga as regras deste programa (o caminho escrito como em cada uma) e cria a que libera, num pedido só. Pelo netsh do
        // Windows: a pergunta aparece com o nome da Microsoft, e não com "editor desconhecido".
        std::vector<std::wstring> nomes;
        bool livre = true;
        le(livre, &nomes);
        const std::wstring este = exe(), fw = L"netsh advfirewall firewall ";
        nomes.push_back(este);
        std::wstring linha;
        for (size_t i = 0; i < nomes.size(); ++i)
        {
            bool repetido = false;
            for (size_t k = 0; k < i; ++k) repetido = repetido || nomes[k] == nomes[i];
            if (!repetido)
                linha += fw + L"delete rule name=all program=\"" + nomes[i] + L"\" & ";
        }
        linha = L"/d /s /c \"" + linha + fw + L"add rule name=\"Shaolin Monks RPG\" dir=in action=allow program=\"" + este + L"\" protocol=udp profile=any\"";
        wchar_t sistema[MAX_PATH];
        GetSystemDirectoryW(sistema, MAX_PATH);
        const std::wstring cmd = std::wstring(sistema) + L"\\cmd.exe";
        SHELLEXECUTEINFOW s{};
        s.cbSize = sizeof(s), s.fMask = SEE_MASK_NOCLOSEPROCESS, s.nShow = SW_HIDE;
        s.lpVerb = L"runas", s.lpFile = cmd.c_str(), s.lpParameters = linha.c_str();
        if (!ShellExecuteExW(&s) || !s.hProcess)
            return; // clicou em "Não" (ou não tem a senha de administrador): quem chama confere e pede de novo
        WaitForSingleObject(s.hProcess, 30000);
        CloseHandle(s.hProcess);
    }

    bool autoteste()
    {
        const Perfil casa{true, false, false};
        return !passa(casa, false, false) && passa(casa, false, true) && !passa(casa, true, true) && !passa({true, true, false}, false, true) &&
               passa({false, false, false}, true, false) && passa({true, false, true}, false, false) &&
               mesmoArquivo(L"c:\\JOGO\\bin\\mksm.EXE", L"C:\\jogo\\bin\\MKSM.exe") && !mesmoArquivo(L"C:\\jogo\\outro.exe", L"C:\\jogo\\bin\\MKSM.exe");
    }
}
#else
namespace mksm_firewall
{
    bool liberado() { return true; }
    void pedeLiberacao() {}
    bool autoteste() { return true; }
}
#endif
