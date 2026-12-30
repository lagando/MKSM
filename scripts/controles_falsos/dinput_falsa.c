// dinput8.dll de mentira: até dois controles USB comuns, como o GLFW os lê no Windows.
// FALSO_DI1 e FALSO_DI2="0079:0006/12/1/5|L@0-999,b2@30-30.3,h4@32-32.2,a0+@34-35": fabricante:produto/botões/chapéus/eixos|roteiro;
// b<n> = botão, h1 h2 h4 h8 = direcional para cima, direita, baixo, esquerda, a<n>+ ou a<n>- = eixo no máximo.
// FALSO_AVISA="35,58": os segundos em que o Windows avisa que ligaram um aparelho. Sem o aviso, um controle ligado no meio do jogo não
// aparece: o GLFW só procura de novo quando ele chega (vale também para o de Xbox do xinput_falsa.c).
#define DIRECTINPUT_VERSION 0x0800
#define CINTERFACE
#define INITGUID
#include "roteiro.h"
#include <dinput.h>
#include <dbt.h>
typedef struct { int existe, botoes, chapeus, eixos; unsigned fabricante, produto; char r[8192]; } Aparelho;
static Aparelho aparelhos[2];
static IDirectInputDevice8WVtbl vtAparelho;
static IDirectInputDevice8W devs[2] = {{&vtAparelho}, {&vtAparelho}};
#define NUMERO(d) ((int)((d) - devs))

// A ordem dos eixos em cada quantidade. Com 5, o Z vem repetido, como nos chips DragonRise (0079:0006).
static int qualEixo(int eixos, int k)
{
    static const int ordem[7][6] = {{0}, {0}, {0, 1}, {0, 1, 2}, {0, 1, 2, 5}, {0, 1, 2, 2, 5}, {0, 1, 2, 3, 4, 5}};
    return ordem[eixos][k];
}
static ULONG WINAPI devConta(IDirectInputDevice8W *d) { (void)d; return 1; }
static HRESULT WINAPI devOk(IDirectInputDevice8W *d) { (void)d; return DI_OK; }
static HRESULT WINAPI devPropriedade(IDirectInputDevice8W *d, REFGUID g, LPCDIPROPHEADER h) { (void)d, (void)g, (void)h; return DI_OK; }
static HRESULT WINAPI devFormato(IDirectInputDevice8W *d, LPCDIDATAFORMAT f) { (void)d, (void)f; return DI_OK; }
static HRESULT WINAPI devCapacidades(IDirectInputDevice8W *d, LPDIDEVCAPS c)
{
    const Aparelho *a = &aparelhos[NUMERO(d)];
    c->dwAxes = a->eixos, c->dwButtons = a->botoes, c->dwPOVs = a->chapeus;
    return DI_OK;
}
static void objeto(LPDIENUMDEVICEOBJECTSCALLBACKW cb, LPVOID u, const GUID *guid, DWORD tipo)
{
    DIDEVICEOBJECTINSTANCEW o = {sizeof o};
    o.guidType = *guid, o.dwType = tipo;
    cb(&o, u);
}
static HRESULT WINAPI devObjetos(IDirectInputDevice8W *d, LPDIENUMDEVICEOBJECTSCALLBACKW cb, LPVOID u, DWORD opcoes)
{
    const GUID *guid[6] = {&GUID_XAxis, &GUID_YAxis, &GUID_ZAxis, &GUID_RxAxis, &GUID_RyAxis, &GUID_RzAxis};
    const Aparelho *a = &aparelhos[NUMERO(d)];
    (void)opcoes;
    for (int k = 0; k < a->eixos; ++k)
        objeto(cb, u, guid[qualEixo(a->eixos, k)], DIDFT_ABSAXIS | DIDFT_MAKEINSTANCE(k));
    for (int k = 0; k < a->botoes; ++k)
        objeto(cb, u, &GUID_Button, DIDFT_PSHBUTTON | DIDFT_MAKEINSTANCE(k));
    for (int k = 0; k < a->chapeus; ++k)
        objeto(cb, u, &GUID_POV, DIDFT_POV | DIDFT_MAKEINSTANCE(k));
    return DI_OK;
}
static int tem(const Aparelho *a, char tipo, int n, const char *sinal)
{
    char k[16];
    snprintf(k, sizeof k, "%c%d%s", tipo, n, sinal);
    return vale(a->r, k);
}
static HRESULT WINAPI devEstado(IDirectInputDevice8W *d, DWORD tamanho, LPVOID saida)
{
    const Aparelho *a = &aparelhos[NUMERO(d)];
    DIJOYSTATE s;
    memset(&s, 0, sizeof s);
    if (!vale(a->r, "L"))
        return DIERR_INPUTLOST;
    for (int e = 0; e < a->eixos; ++e)
        if (tem(a, 'a', e, "+") || tem(a, 'a', e, "-"))
            (&s.lX)[qualEixo(a->eixos, e)] = tem(a, 'a', e, "+") ? 32767 : -32768;
    for (int h = 0; h < 4; ++h)
        s.rgdwPOV[h] = (DWORD)-1;
    for (int h = 0; h < 4 && a->chapeus; ++h)
        if (tem(a, 'h', 1 << h, ""))
            s.rgdwPOV[0] = 9000 * h;
    for (int b = 0; b < a->botoes && b < 32; ++b)
        s.rgbButtons[b] = tem(a, 'b', b, "") ? 0x80 : 0;
    memcpy(saida, &s, tamanho < sizeof s ? tamanho : sizeof s);
    return DI_OK;
}

static ULONG WINAPI diConta(IDirectInput8W *i) { (void)i; return 1; }
static HRESULT WINAPI diCria(IDirectInput8W *i, REFGUID g, LPDIRECTINPUTDEVICE8W *d, LPUNKNOWN u) { (void)i, (void)u; *d = &devs[g->Data1 & 1]; return DI_OK; }
static HRESULT WINAPI diLista(IDirectInput8W *i, DWORD tipo, LPDIENUMDEVICESCALLBACKW cb, LPVOID u, DWORD opcoes)
{
    (void)i, (void)tipo, (void)opcoes;
    for (int k = 0; k < 2; ++k)
        if (aparelhos[k].existe && vale(aparelhos[k].r, "L"))
        {
            DIDEVICEINSTANCEW v = {sizeof v};
            v.guidInstance.Data1 = 0xFA150000u + (unsigned)k;
            v.guidProduct.Data1 = MAKELONG(aparelhos[k].fabricante, aparelhos[k].produto);
            memcpy(v.guidProduct.Data4 + 2, "PIDVID", 6);
            wcscpy(v.tszInstanceName, L"USB Joystick");
            cb(&v, u);
        }
    return DI_OK;
}
static IDirectInput8WVtbl vtDi;
static IDirectInput8W di = {&vtDi};

// O aviso tem de sair da thread da janela: mandado de outra, o Windows o descarta.
static char avisos[512], *proximo = avisos;
static BOOL CALLBACK achaJanela(HWND h, LPARAM p)
{
    DWORD processo;
    char nome[64];
    GetWindowThreadProcessId(h, &processo);
    GetWindowTextA(h, nome, sizeof nome);
    if (processo == GetCurrentProcessId() && !strcmp(nome, "GLFW message window"))
        *(HWND *)p = h;
    return TRUE;
}
static VOID CALLBACK avisa(HWND w, UINT m, UINT_PTR id, DWORD x)
{
    (void)w, (void)m, (void)id, (void)x;
    if (!*proximo || hora() < atof(proximo))
        return;
    char *virgula = strchr(proximo, ',');
    proximo = virgula ? virgula + 1 : proximo + strlen(proximo);
    HWND janela = 0;
    DEV_BROADCAST_DEVICEINTERFACE_W d = {sizeof d, DBT_DEVTYP_DEVICEINTERFACE};
    EnumWindows(achaJanela, (LPARAM)&janela);
    if (janela)
        SendMessageW(janela, WM_DEVICECHANGE, DBT_DEVICEARRIVAL, (LPARAM)&d);
}

EXPORTA HRESULT WINAPI DirectInput8Create(HINSTANCE h, DWORD versao, REFIID r, LPVOID *saida, LPUNKNOWN u)
{
    (void)h, (void)versao, (void)r, (void)u;
    for (int k = 0; k < 2; ++k)
    {
        static char b[8300];
        Aparelho *a = &aparelhos[k];
        if (!GetEnvironmentVariableA(k ? "FALSO_DI2" : "FALSO_DI1", b, sizeof b) || !strchr(b, '|'))
            continue;
        a->existe = sscanf(b, "%x:%x/%d/%d/%d", &a->fabricante, &a->produto, &a->botoes, &a->chapeus, &a->eixos) == 5 && a->eixos <= 6;
        snprintf(a->r, sizeof a->r, "%s", strchr(b, '|') + 1);
    }
    vtAparelho.AddRef = vtAparelho.Release = devConta;
    vtAparelho.Acquire = vtAparelho.Unacquire = vtAparelho.Poll = devOk;
    vtAparelho.GetCapabilities = devCapacidades, vtAparelho.EnumObjects = devObjetos, vtAparelho.SetProperty = devPropriedade;
    vtAparelho.SetDataFormat = devFormato, vtAparelho.GetDeviceState = devEstado;
    vtDi.AddRef = vtDi.Release = diConta, vtDi.CreateDevice = diCria, vtDi.EnumDevices = diLista;
    *saida = &di;
    GetEnvironmentVariableA("FALSO_AVISA", avisos, sizeof avisos);
    SetTimer(0, 0, 50, avisa);
    return DI_OK;
}
