#ifdef _WIN32
#define MKSM_CONTROLE_CPP
#include "mksm_controle.h"
#include <algorithm>
#include <atomic>
#include <cstdint>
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
}

namespace
{
    constexpr int kVagas = 4; // o mesmo limite do raylib
    struct Vaga               // a janela escreve, a GameThread lê
    {
        std::atomic<bool> ligado{false};
        std::atomic<uint32_t> agora{0u}, antes{0u}; // um bit por GAMEPAD_BUTTON_*
        std::atomic<float> eixo[4]{};
        std::atomic<const char *> nome{""};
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

    // SDL_GameControllerButton de cada GAMEPAD_BUTTON_* (na ordem do raylib); L2 e R2 são eixos na SDL.
    constexpr int kBotaoSdl[GAMEPAD_BUTTON_RIGHT_THUMB + 1] = {-1, 11, 14, 12, 13, 3, 1, 0, 2, 9, -1, 10, -1, 4, 5, 6, 7, 8};
    bool botaoSdl(void *controle, int botao)
    {
        if (botao == GAMEPAD_BUTTON_LEFT_TRIGGER_2 || botao == GAMEPAD_BUTTON_RIGHT_TRIGGER_2)
            return sdl.GameControllerGetAxis(controle, botao == GAMEPAD_BUTTON_LEFT_TRIGGER_2 ? 4 : 5) > 18022; // 55% do curso, como o raylib
        return sdl.GameControllerGetButton(controle, kBotaoSdl[botao]) != 0;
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
    int n = 0;
    for (int g = 0; g < kVagas && n < kVagas; ++g)
    {
        const char *const guid = IsGamepadAvailable(g) ? glfwGetJoystickGUID(g) : nullptr;
        if (!guid || !glfwJoystickIsGamepad(g)) // sem mapa no GLFW nenhum botão chega: não ocupa a vez de um que funciona
            continue;
        if (usaSdl && std::any_of(lidos.begin(), lidos.end(), [guid](void *c) { return sdl.GameControllerGetVendor(c) == numeroDoGuid(guid + 8) &&
                                                                                       sdl.GameControllerGetProduct(c) == numeroDoGuid(guid + 16); }))
            continue; // o mesmo controle, visto pelo DirectInput
        guarda(g_vagas[n], GetGamepadName(g), [g](int b) { return IsGamepadButtonDown(g, b); }, [g](int e) { return GetGamepadAxisMovement(g, e); });
        g_vagas[n++].ligado.store(true, std::memory_order_relaxed);
    }
    for (size_t i = 0; usaSdl && i < lidos.size() && n < kVagas; ++i)
    {
        void *const c = lidos[i];
        guarda(g_vagas[n], "", [c](int b) { return botaoSdl(c, b); }, [c](int e) { return sdl.GameControllerGetAxis(c, e) / 32767.0f; });
        g_vagas[n++].ligado.store(true, std::memory_order_relaxed);
    }
    for (; n < kVagas; ++n)
    {
        g_vagas[n].ligado.store(false, std::memory_order_relaxed);
        guarda(g_vagas[n], "", [](int) { return false; }, [](int) { return 0.0f; });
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
const char *mksm_controle::nome(int n)
{
    const Vaga *const v = vaga(n);
    return v ? v->nome.load(std::memory_order_relaxed) : "";
}
#endif
