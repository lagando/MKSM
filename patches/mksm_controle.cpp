#ifdef _WIN32
#define MKSM_CONTROLE_CPP
#include "mksm_controle.h"
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <set>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

extern "C"
{
    // windows.h e raylib.h não convivem (CloseWindow, Rectangle...)
    __declspec(dllimport) void *__stdcall LoadLibraryExA(const char *, void *, unsigned long);
    __declspec(dllimport) void *__stdcall GetProcAddress(void *, const char *);
    __declspec(dllimport) void *__stdcall OpenEventA(unsigned long, int, const char *);
    __declspec(dllimport) int __stdcall CloseHandle(void *);
    // do GLFW que vem dentro do raylib
    const char *glfwGetJoystickGUID(int);
    int glfwJoystickIsGamepad(int);
    const float *glfwGetJoystickAxes(int, int *);
    const unsigned char *glfwGetJoystickButtons(int, int *);
    const unsigned char *glfwGetJoystickHats(int, int *);
    int glfwUpdateGamepadMappings(const char *);
}

namespace
{
    constexpr int kVagas = 4; // o mesmo limite do raylib
    struct Vaga               // a janela escreve, a GameThread lê
    {
        std::atomic<bool> ligado{false};
        std::atomic<int> modelo{0};
        std::atomic<uint32_t> agora{0u}, antes{0u}; // um bit por GAMEPAD_BUTTON_*
        std::atomic<float> eixo[4]{};
        std::atomic<const char *> nome{""};
        const void *controle = nullptr; // quem está nela (só a janela mexe)
    } g_vagas[kVagas];

    // Procuradas na hora: sem a SDL2.dll, todos os controles seguem no raylib.
    struct
    {
        void (*SetMainReady)();
        int (*SetHint)(const char *, const char *);
        int (*Init)(uint32_t);
        int (*PollEvent)(void *);
        void *(*GameControllerOpen)(int);
        void *(*GameControllerFromInstanceID)(int32_t);
        void (*GameControllerClose)(void *);
        uint16_t (*GameControllerGetVendor)(void *);
        uint16_t (*GameControllerGetProduct)(void *);
        uint8_t (*GameControllerGetButton)(void *, int);
        int16_t (*GameControllerGetAxis)(void *, int);
    } sdl;

    bool iniciaSdl()
    {
        void *const dll = LoadLibraryExA("SDL2.dll", nullptr, 0x1000ul); // LOAD_LIBRARY_SEARCH_DEFAULT_DIRS: a pasta do jogo
        bool todas = dll != nullptr;
        const auto acha = [&](auto &funcao, const char *nome) {
            funcao = todas ? reinterpret_cast<std::remove_reference_t<decltype(funcao)>>(GetProcAddress(dll, nome)) : nullptr;
            todas = funcao != nullptr;
        };
        acha(sdl.SetMainReady, "SDL_SetMainReady");
        acha(sdl.SetHint, "SDL_SetHint");
        acha(sdl.Init, "SDL_Init");
        acha(sdl.PollEvent, "SDL_PollEvent");
        acha(sdl.GameControllerOpen, "SDL_GameControllerOpen");
        acha(sdl.GameControllerFromInstanceID, "SDL_GameControllerFromInstanceID");
        acha(sdl.GameControllerClose, "SDL_GameControllerClose");
        acha(sdl.GameControllerGetVendor, "SDL_GameControllerGetVendor");
        acha(sdl.GameControllerGetProduct, "SDL_GameControllerGetProduct");
        acha(sdl.GameControllerGetButton, "SDL_GameControllerGetButton");
        acha(sdl.GameControllerGetAxis, "SDL_GameControllerGetAxis");
        if (!todas)
            return false;
        sdl.SetMainReady();
        sdl.SetHint("SDL_NO_SIGNAL_HANDLERS", "1"); // o Ctrl+C continua com o jogo
        // Só a leitura direta (HID): Xbox e os do DirectInput ficam com o raylib. No Switch vale a posição do botão, como no raylib.
        for (const char *desligado : {"SDL_XINPUT_ENABLED", "SDL_DIRECTINPUT_ENABLED", "SDL_JOYSTICK_RAWINPUT", "SDL_JOYSTICK_WGI",
                                      "SDL_JOYSTICK_HIDAPI_XBOX", "SDL_GAMECONTROLLER_USE_BUTTON_LABELS"})
            sdl.SetHint(desligado, "0");
        return sdl.Init(0x2000u) == 0; // SDL_INIT_GAMECONTROLLER
    }

    // O DS4Windows já entrega o controle como um de Xbox: ler também o original daria dois jogadores com um controle só.
    // O nome é o do evento que ele cria para não abrir duas vezes (SingleAppComEventName).
    bool ds4WindowsAberto()
    {
        void *const evento = OpenEventA(0x00100000ul, 0, "{a52b5b20-d9ee-4f32-8518-307fa14aa0c6}"); // SYNCHRONIZE
        return evento && CloseHandle(evento);
    }

    // GUID do GLFW para um controle do DirectInput: 03000000 fabricante 0000 produto 0000..., com os bytes trocados.
    constexpr uint16_t numeroDoGuid(const char *h)
    {
        const auto d = [](char c) { return c <= '9' ? c - '0' : c - 'a' + 10; };
        return static_cast<uint16_t>(d(h[2]) << 12 | d(h[3]) << 8 | d(h[0]) << 4 | d(h[1]));
    }
    static_assert(numeroDoGuid("4c05") == 0x054C && numeroDoGuid("cc09") == 0x09CC);

    std::vector<std::string> g_modelos; // os genéricos vistos desde que o jogo abriu
    int modeloDoGuid(const char *guid)
    {
        if (std::string_view(guid).starts_with("78696e707574")) // "xinput"
            return 0;
        char nome[9];
        std::snprintf(nome, sizeof nome, "%04x%04x", numeroDoGuid(guid + 8), numeroDoGuid(guid + 16));
        const auto m = std::find(g_modelos.begin(), g_modelos.end(), nome) - g_modelos.begin();
        if (m >= mksm_controle::kModelos)
            return 0; // shortcut: o 9º modelo diferente na mesma sessão usa os botões dos outros controles
        if (m == static_cast<std::ptrdiff_t>(g_modelos.size()))
            g_modelos.push_back(nome);
        return static_cast<int>(m) + 1;
    }

    // SDL_GameControllerButton de cada GAMEPAD_BUTTON_* (na ordem do raylib); L2 e R2 são eixos na SDL.
    constexpr int kBotaoSdl[GAMEPAD_BUTTON_RIGHT_THUMB + 1] = {-1, 11, 14, 12, 13, 3, 1, 0, 2, 9, -1, 10, -1, 4, 5, 6, 7, 8};
    bool botaoSdl(void *controle, int botao)
    {
        if (botao == GAMEPAD_BUTTON_LEFT_TRIGGER_2 || botao == GAMEPAD_BUTTON_RIGHT_TRIGGER_2)
            return sdl.GameControllerGetAxis(controle, botao == GAMEPAD_BUTTON_LEFT_TRIGGER_2 ? 4 : 5) > 18022; // 55% do curso, como o raylib
        return sdl.GameControllerGetButton(controle, kBotaoSdl[botao]) != 0;
    }

    // Um controle que o GLFW não conhece (muitos USB genéricos) não manda botão nenhum: ganha o desenho mais comum entre os 365 que
    // ele conhece, pelo número de botões. Se algum ficar trocado, a aba Controles conserta (todos os botões chegam).
    std::string desenhoDoGenerico(const char *guid, int botoes, int chapeus, int eixos)
    {
        struct { const char *nome; int ate12, com13, mais; } constexpr kDesenho[] = {
            {"a", 2, 1, 0}, {"b", 1, 2, 1}, {"x", 3, 0, 3}, {"y", 0, 3, 4}, {"leftshoulder", 4, 4, 6}, {"rightshoulder", 5, 5, 7}, {"lefttrigger", 6, 6, 8},
            {"righttrigger", 7, 7, 9}, {"back", 8, 8, 10}, {"start", 9, 9, 11}, {"leftstick", 10, 10, 13}, {"rightstick", 11, 11, 14}};
        std::string s = std::string(guid) + ",USB,";
        for (const auto &d : kDesenho)
            if (const int b = botoes >= 14 ? d.mais : botoes == 13 ? d.com13 : d.ate12; b < botoes)
                s += std::string(d.nome) + ":b" + std::to_string(b) + ",";
        if (chapeus > 0)
            s += "dpup:h0.1,dpright:h0.2,dpdown:h0.4,dpleft:h0.8,";
        if (eixos >= 2)
            s += "leftx:a0,lefty:a1,";
        if (eixos >= 4)
            s += "rightx:a2,righty:a" + std::to_string(std::min(eixos, 6) - 1) + ",";
        return s;
    }

    template <typename Botao, typename Eixo>
    void guarda(Vaga &v, const char *nome, Botao botao, Eixo eixo)
    {
        uint32_t bits = 0u;
        for (int b = GAMEPAD_BUTTON_LEFT_FACE_UP; b <= GAMEPAD_BUTTON_RIGHT_THUMB; ++b)
            bits |= botao(b) ? 1u << b : 0u;
        for (int e = 0; e < 4; ++e)
            v.eixo[e].store(eixo(e), std::memory_order_relaxed);
        v.antes.store(v.agora.load(std::memory_order_relaxed), std::memory_order_relaxed);
        v.agora.store(bits, std::memory_order_relaxed);
        v.nome.store(nome, std::memory_order_relaxed);
    }

    const Vaga *vaga(int n) { return n >= 0 && n < kVagas && g_vagas[n].ligado.load(std::memory_order_relaxed) ? &g_vagas[n] : nullptr; }
}

void mksm_controle::atualiza()
{
    static const bool temSdl = iniciaSdl();
    static std::vector<void *> lidos; // os controles que a SDL lê
    // SDL_Event (56 bytes): tipo, hora e, nestes dois, o controle: a posição na lista quando chega, o número dele quando sai
    for (uint32_t evento[32]; temSdl && sdl.PollEvent(evento);)
        if (evento[0] == 0x653u) // SDL_CONTROLLERDEVICEADDED (também para os já ligados ao abrir o jogo)
        {
            if (void *const c = sdl.GameControllerOpen(static_cast<int>(evento[2])); c && std::find(lidos.begin(), lidos.end(), c) == lidos.end())
                lidos.push_back(c);
        }
        else if (evento[0] == 0x654u) // SDL_CONTROLLERDEVICEREMOVED
            if (void *const c = sdl.GameControllerFromInstanceID(static_cast<int32_t>(evento[2])))
                std::erase(lidos, c), sdl.GameControllerClose(c);

    const bool usaSdl = !lidos.empty() && !ds4WindowsAberto(); // a cada quadro: ele pode abrir ou fechar no meio do jogo
    struct Fonte { const void *id; int glfw; }; // glfw -1 = lido pela SDL
    std::vector<Fonte> fontes;
    static std::set<std::string> genericos; // os que o GLFW não conhece
    static uint8_t visto[kVagas]; // quadros desde que apareceu (até 3)
    static bool usado[kVagas];
    for (int g = 0; g < kVagas; ++g)
    {
        const char *const guid = IsGamepadAvailable(g) ? glfwGetJoystickGUID(g) : nullptr;
        if (!guid)
        {
            visto[g] = 0, usado[g] = false;
            continue;
        }
        if (usaSdl && std::any_of(lidos.begin(), lidos.end(), [guid](void *c) { return sdl.GameControllerGetVendor(c) == numeroDoGuid(guid + 8) &&
                                                                                       sdl.GameControllerGetProduct(c) == numeroDoGuid(guid + 16); }))
            continue; // o mesmo controle, visto pelo DirectInput
        if (!glfwJoystickIsGamepad(g) && genericos.insert(guid).second)
        {
            int botoes = 0, chapeus = 0, eixos = 0;
            glfwGetJoystickButtons(g, &botoes), glfwGetJoystickHats(g, &chapeus), glfwGetJoystickAxes(g, &eixos);
            const std::string desenho = desenhoDoGenerico(guid, botoes - 4 * chapeus, chapeus, eixos); // o GLFW conta cada chapéu como 4 botões
            glfwUpdateGamepadMappings(desenho.c_str());
            if (diag)
                registra("desconhecido, entra no primeiro botão: %s (%d botões, %d chapéus, %d eixos)", desenho.c_str(), botoes - 4 * chapeus, chapeus, eixos);
        }
        if (!glfwJoystickIsGamepad(g))
            continue;
        // Desconhecido: só entra quando apertam um botão nele. O Windows também lista como controle partes de mouses, teclados e pedais,
        // com o eixo parado num canto: o personagem andaria sozinho. Um botão preso parece apertado nos primeiros quadros: não conta.
        if (visto[g] < 3)
            ++visto[g];
        for (int b = GAMEPAD_BUTTON_LEFT_FACE_UP; visto[g] == 3 && !usado[g] && b <= GAMEPAD_BUTTON_RIGHT_THUMB; ++b)
            usado[g] = IsGamepadButtonPressed(g, b);
        if (usado[g] || !genericos.contains(guid))
            fontes.push_back({guid, g});
    }
    for (void *const c : lidos)
        if (usaSdl)
            fontes.push_back({c, -1});

    // Cada um fica na vaga dele até ser desligado: um controle que chega não troca o de quem já está jogando.
    for (Vaga &v : g_vagas)
        if (v.controle && std::none_of(fontes.begin(), fontes.end(), [&v](const Fonte &f) { return f.id == v.controle; }))
        {
            v.controle = nullptr;
            v.ligado.store(false, std::memory_order_relaxed);
            for (int i = 0; i < 2; ++i) // o agora e o antes
                guarda(v, "", [](int) { return false; }, [](int) { return 0.0f; });
        }
    for (const Fonte &f : fontes)
    {
        Vaga *v = std::find_if(g_vagas, g_vagas + kVagas, [&f](const Vaga &x) { return x.controle == f.id; });
        if (v == g_vagas + kVagas)
            v = std::find_if(g_vagas, g_vagas + kVagas, [](const Vaga &x) { return !x.controle; });
        if (v == g_vagas + kVagas)
            continue; // mais de quatro
        if (v->controle != f.id)
        {
            v->controle = f.id;
            v->modelo.store(f.glfw >= 0 ? modeloDoGuid(static_cast<const char *>(f.id)) : 0, std::memory_order_relaxed);
            if (diag)
                registra("vaga %d: %s", static_cast<int>(v - g_vagas), f.glfw >= 0 ? static_cast<const char *>(f.id) : "lido pela SDL2");
        }
        if (const int g = f.glfw; g >= 0)
            guarda(*v, GetGamepadName(g), [g](int b) { return IsGamepadButtonDown(g, b); }, [g](int e) { return GetGamepadAxisMovement(g, e); });
        else
        {
            void *const c = const_cast<void *>(f.id);
            guarda(*v, "", [c](int b) { return botaoSdl(c, b); }, [c](int e) { return sdl.GameControllerGetAxis(c, e) / 32767.0f; });
        }
        v->ligado.store(true, std::memory_order_relaxed);
    }
}

bool mksm_controle::ligado(int n) { return vaga(n) != nullptr; }
bool mksm_controle::apertado(int n, int botao)
{
    const Vaga *const v = vaga(n);
    return v && (v->agora.load(std::memory_order_relaxed) >> botao & 1u);
}
bool mksm_controle::apertouAgora(int n, int botao)
{
    const Vaga *const v = vaga(n);
    return v && ((v->agora.load(std::memory_order_relaxed) & ~v->antes.load(std::memory_order_relaxed)) >> botao & 1u);
}
float mksm_controle::eixo(int n, int qual)
{
    const Vaga *const v = vaga(n);
    return v && qual >= 0 && qual < 4 ? v->eixo[qual].load(std::memory_order_relaxed) : 0.0f;
}
int mksm_controle::modelo(int n)
{
    const Vaga *const v = vaga(n);
    return v ? v->modelo.load(std::memory_order_relaxed) : 0;
}
const char *mksm_controle::nomeDoModelo(int m) { return m >= 1 && m <= static_cast<int>(g_modelos.size()) ? g_modelos[m - 1].c_str() : nullptr; }
const char *mksm_controle::nome(int n)
{
    const Vaga *const v = vaga(n);
    return v ? v->nome.load(std::memory_order_relaxed) : "";
}
#endif
