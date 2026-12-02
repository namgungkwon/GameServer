# For the repository owner: create the zip you upload to GitHub Releases.
#   GameServer-Windows-x64.zip : ready-to-run package (no build needed)
#   GameServer-Libs.zip        : Libraries\Libs (only needed to build from source)
# Run from the repository root after a Release|x64 build:  powershell -File Scripts\MakeRelease.ps1
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')
$stage = Join-Path $env:TEMP 'GameServer_release_stage'
$out   = Join-Path $Root 'ReleaseOut'
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Force -Path $stage, $out | Out-Null

function Copy-To([string]$rel, [string]$destRel) {
    $src = Join-Path $Root $rel
    if (-not (Test-Path $src)) { Bad "missing: $rel"; exit 1 }
    $dst = Join-Path $stage $destRel
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $dst) | Out-Null
    Copy-Item $src $dst -Recurse -Force
}

foreach ($n in 'LoginServer', 'GameServer', 'DummyClient') { Copy-To "Binary\Release\$n.exe" "Binary\Release\$n.exe" }
foreach ($d in 'LoginServer', 'GameServer') { foreach ($f in 'hiredis.dll', 'redis++.dll') { Copy-To "$d\$f" "$d\$f" } }
Copy-To 'GameServer\server.sample.json' 'GameServer\server.sample.json'
New-Item -ItemType Directory -Force -Path (Join-Path $stage 'DummyClient') | Out-Null
Copy-To 'GameData' 'GameData'
Copy-To 'Database' 'Database'
Copy-To 'Scripts' 'Scripts'
foreach ($b in '1_Setup.bat', '2_Start.bat', '3_Stop.bat', 'README.md') { Copy-To $b $b }
Remove-Item (Join-Path $stage 'Scripts\MakeRelease.ps1') -Force
# Redis: only what is needed to run it (no pdb, no dump.rdb, no benchmark tools).
foreach ($f in 'redis-server.exe', 'redis-cli.exe', 'redis.windows.conf', 'README.txt', 'EventLog.dll') {
    Copy-To "Redis-x64-5.0.14.1\$f" "Redis-x64-5.0.14.1\$f"
}
$zip = Join-Path $out 'GameServer-Windows-x64.zip'
if (Test-Path $zip) { Remove-Item $zip -Force }
# tar.exe (built into Windows 10 1803+) writes proper '/' separators; Compress-Archive in Windows PowerShell 5.1 does not.
tar.exe -a -c -f $zip -C $stage .
Ok "Created $zip"

$libs = Join-Path $Root 'Libraries\Libs'
if (Test-Path $libs) {
    $libZip = Join-Path $out 'GameServer-Libs.zip'
    if (Test-Path $libZip) { Remove-Item $libZip -Force }
    # keep the "Libraries\Libs\..." layout inside the zip so it can be extracted into the repository root
    $tmp = Join-Path $env:TEMP 'GameServer_libs_stage'
    if (Test-Path $tmp) { Remove-Item $tmp -Recurse -Force }
    New-Item -ItemType Directory -Force -Path (Join-Path $tmp 'Libraries') | Out-Null
    Copy-Item $libs (Join-Path $tmp 'Libraries\Libs') -Recurse
    tar.exe -a -c -f $libZip -C $tmp Libraries
    Ok "Created $libZip  (check the size; GitHub allows up to 2 GB per release asset)"
}
