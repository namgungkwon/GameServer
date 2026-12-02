# Build SDIServerCore, LoginServer, GameServer and DummyClient (Release|x64).
# Requires Visual Studio with the "Desktop development with C++" workload (toolset v145 = Visual Studio 2026).
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')

# Prebuilt third-party libraries (protobuf/abseil/hiredis/redis++) are NOT in git (too large).
$need = @('Libraries\Libs\Protobuf\Release\libprotobuf.lib', 'Libraries\Libs\Redis\Release\redis++.lib', 'Libraries\Libs\Redis\Release\hiredis.lib')
$missing = $need | Where-Object { -not (Test-Path (Join-Path $Root $_)) }
if ($missing) {
    Bad "Prebuilt libraries are missing:"
    $missing | ForEach-Object { Write-Host "   $_" }
    Write-Host "Download GameServer-Libs.zip from the GitHub Releases page and extract it into the repository root"
    Write-Host "(it contains Libraries\Libs\...). Then run Build.bat again."
    exit 1
}

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path $vswhere)) { Bad "Visual Studio is not installed (vswhere.exe not found)."; exit 1 }
$msbuild = & $vswhere -latest -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (-not $msbuild) { Bad "MSBuild not found. Install the 'Desktop development with C++' workload."; exit 1 }
Ok "MSBuild: $msbuild"

# $(SolutionDir) is used by the .vcxproj files (include/lib/output paths). It is only defined automatically when
# building through the solution, so pass it explicitly. The doubled backslash keeps the quote intact.
$sd = "/p:SolutionDir=$Root\\"

# SDIServerCore first: the other projects link against its .lib via #pragma comment.
foreach ($proj in 'SDIServerCore\SDIServerCore.vcxproj', 'LoginServer\LoginServer.vcxproj', 'GameServer\GameServer.vcxproj', 'DummyClient\DummyClient.vcxproj') {
    Info "Building $proj ..."
    & $msbuild (Join-Path $Root $proj) /nologo /v:m /m "/p:Configuration=Release" "/p:Platform=x64" $sd
    if ($LASTEXITCODE -ne 0) { Bad "Build failed: $proj"; exit 1 }
}
Write-Host ""
Ok "Build finished. Output: Binary\Release\*.exe   Next: 1_Setup.bat"
