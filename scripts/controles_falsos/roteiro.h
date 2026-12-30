// Comum às três DLLs de mentira, que fazem o jogo achar que há controles ligados (scripts/teste_controles.py; ARQUITETURA.md §6).
// Roteiro: "item@de-até,item@de-até", em segundos desde que o jogo abriu (o mesmo relógio nas três). O item L é "ligado".
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define EXPORTA __declspec(dllexport)

static double hora(void)
{
    FILETIME abriu, x, agora;
    GetProcessTimes(GetCurrentProcess(), &abriu, &x, &x, &x);
    GetSystemTimeAsFileTime(&agora);
    return (((LONGLONG)agora.dwHighDateTime << 32 | agora.dwLowDateTime) - ((LONGLONG)abriu.dwHighDateTime << 32 | abriu.dwLowDateTime)) / 1e7;
}

// O item vale agora?
static int vale(const char *roteiro, const char *item)
{
    const double t = hora();
    const size_t n = strlen(item);
    for (const char *p = roteiro; *p; p = strchr(p, ','), p = p ? p + 1 : "")
        if (!strncmp(p, item, n) && p[n] == '@')
        {
            const char *ate = strchr(p + n, '-');
            if (ate && t >= atof(p + n + 1) && t < atof(ate + 1))
                return 1;
        }
    return 0;
}
