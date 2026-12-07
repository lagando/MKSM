# Build de desenvolvimento no Windows: os passos 2 a 5 do instalar_windows.ps1, sem montar a pasta portátil e sem
# apagar o kit nem o PS2Recomp, para recompilar só o que mudou. Precisa de extraido_full\SLUS_210.87.
param([string]$Alvo = 'ps2EntryRunner')
$ErrorActionPreference = 'Stop'
$Raiz = Split-Path -Parent $PSScriptRoot
Set-Location $Raiz
$Jobs = [Math]::Max(1, [Environment]::ProcessorCount)
function Rode($exe, [string[]]$argumentos) {
    & $exe @argumentos
    if ($LASTEXITCODE -ne 0) { throw "falhou: $exe $($argumentos -join ' ')" }
}
$kit = Join-Path $Raiz 'ferramentas\mingw64\bin'
$env:PATH = "$kit;$env:SystemRoot\System32;$env:SystemRoot;$env:SystemRoot\System32\WindowsPowerShell\v1.0"

New-Item -ItemType Directory -Force extraido | Out-Null
Copy-Item extraido_full\SLUS_210.87 extraido\ -Force
if (-not (Test-Path PS2Recomp)) { Copy-Item vendor\PS2Recomp PS2Recomp -Recurse }
$B = 'PS2Recomp\out\build'
New-Item -ItemType Directory -Force $B | Out-Null
if (-not (Test-Path "$B\build.ninja")) {
    Rode dlltool @('-d', 'vendor\vulkan-1.def', '-y', "$B\libvulkan-1.a")
    $opcoes = @('-S', 'PS2Recomp', '-B', $B, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=None',
        '-DCMAKE_C_COMPILER=gcc', '-DCMAKE_CXX_COMPILER=g++', '-DCMAKE_CXX_FLAGS=-msse4.1 -O1 -g0',
        '-DCMAKE_EXE_LINKER_FLAGS=-static', '-DPS2X_NATIVE_ARCH=OFF', '-DPS2X_OPTIMIZE_RUNTIME_LIB=ON',
        '-DPS2X_BUILD_ANALYZER=OFF', '-DPS2X_BUILD_STUDIO=OFF', '-DPS2X_BUILD_TEST=OFF', '-DPS2X_SHOW_WINDOWS_CONSOLE=OFF',
        "-DPS2X_VULKAN_LIBRARY=$((Resolve-Path "$B\libvulkan-1.a").Path)",
        "-DPS2X_GS_SHADER_PREBUILT_DIR=$((Resolve-Path 'vendor\gs_shaders').Path)",
        "-DPS2X_FFMPEG_URL=$((Resolve-Path 'vendor\ffmpeg.zip').Path -replace '\\', '/')", '-DFETCHCONTENT_FULLY_DISCONNECTED=ON')
    if (Test-Path 'vendor\pgo\*.gcda') {
        $opcoes += '-DPS2X_PGO=usar'
        $opcoes += "-DPS2X_PGO_DIR=$((Resolve-Path 'vendor\pgo').Path -replace '\\', '/')"
    }
    foreach ($d in Get-ChildItem vendor\deps -Directory) {
        $opcoes += "-DFETCHCONTENT_SOURCE_DIR_$($d.Name.ToUpper())=$($d.FullName)"
    }
    Rode cmake $opcoes
}
if (-not (Test-Path 'PS2Recomp\ps2xRuntime\src\runner\.mksm_ok')) {
    Rode cmake @('--build', $B, '-j', $Jobs, '--target', 'ps2_recomp')
    Rode "$B\ps2xRecomp\ps2_recomp.exe" @('sm.toml')
    Copy-Item output\*.cpp PS2Recomp\ps2xRuntime\src\runner\ -Force
    Copy-Item output\*.h PS2Recomp\ps2xRuntime\include\ -Force
    New-Item PS2Recomp\ps2xRuntime\src\runner\.mksm_ok -ItemType File -Force | Out-Null
}
Rode cmake @('--build', $B, '-j', $Jobs, '--target', $Alvo)
Write-Host "OK: $B\ps2xRuntime\ps2EntryRunner.exe"
