$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
        throw 'Visual Studio の x64 Native Tools Command Prompt から実行してください。'
    }
    New-Item -ItemType Directory -Force -Path build | Out-Null
    Push-Location build
    try {
        & cl.exe /nologo /LD /EHsc /MT /std:c++17 ..\src\CrmThumbNative.cpp /link /OUT:CrmThumbNative.dll advapi32.lib
        if ($LASTEXITCODE -ne 0) { throw 'コンパイルに失敗しました。' }
    } finally { Pop-Location }
} finally { Pop-Location }
