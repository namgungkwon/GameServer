# Start Redis -> LoginServer -> GameServer -> DummyClient (each in its own console window).
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')

$cfg = Get-ServerConfig
$loginPort = [int]$cfg.loginServer.port
$gamePort  = [int]$cfg.gameServer.port
$redisPort = [int]$cfg.redis.port

function Need-File([string]$p, [string]$hint) {
    if (-not (Test-Path $p)) { Bad "$p not found. $hint"; exit 1 }
}
$bin = Join-Path $Root 'Binary\Release'
Need-File (Join-Path $bin 'LoginServer.exe') 'Run Build.bat or use the release zip.'
Need-File (Join-Path $bin 'GameServer.exe')  'Run Build.bat or use the release zip.'
Need-File (Join-Path $bin 'DummyClient.exe') 'Run Build.bat or use the release zip.'

if ((Test-Port $loginPort) -or (Test-Port $gamePort)) {
    Bad "Port $loginPort or $gamePort is already in use. Run 3_Stop.bat first (or close the old server windows)."
    exit 1
}

# 1. Redis --------------------------------------------------------------------------------
$dataDir = Join-Path $env:TEMP 'GameServerRedis'
New-Item -ItemType Directory -Force -Path $dataDir | Out-Null
if (Test-Port $redisPort) {
    Ok "Redis already listening on $redisPort (using it)"
} else {
    $redisExe = Join-Path $Root 'Redis-x64-5.0.14.1\redis-server.exe'
    Need-File $redisExe 'The Redis folder is part of the repository.'
    # No snapshots / no AOF: tokens are short-lived and nothing should be written into the repository folder.
    $redisArgs = @('--port', "$redisPort", '--save', '""', '--appendonly', 'no', '--dir', ('"{0}"' -f $dataDir))
    $p = Start-Process -FilePath $redisExe -ArgumentList $redisArgs -WorkingDirectory $dataDir -WindowStyle Minimized -PassThru
    Set-Content -Path (Join-Path $dataDir 'redis.pid') -Value $p.Id
    if (Wait-Port $redisPort 15) { Ok "Redis started (port $redisPort)" } else { Bad "Redis did not start"; exit 1 }
}

# 2. LoginServer ----------------------------------------------------------------------------
# NOTE: the servers load ../GameServer/server.json and ../GameData/*.json relative to the working directory,
#       so each one must be started with its own project folder as the working directory.
Info "Starting LoginServer ..."
$env:PATH = (Join-Path $Root 'LoginServer') + ';' + $env:PATH   # hiredis.dll / redis++.dll live next to the project
Start-Process -FilePath (Join-Path $bin 'LoginServer.exe') -WorkingDirectory (Join-Path $Root 'LoginServer') | Out-Null
if (Wait-Port $loginPort 60) { Ok "LoginServer is listening on $loginPort" }
else { Bad "LoginServer did not open port $loginPort in 60s. Check LoginServer\server.log and the server window."; exit 1 }

# 3. GameServer -----------------------------------------------------------------------------
Info "Starting GameServer ..."
$env:PATH = (Join-Path $Root 'GameServer') + ';' + $env:PATH
Start-Process -FilePath (Join-Path $bin 'GameServer.exe') -WorkingDirectory (Join-Path $Root 'GameServer') | Out-Null
if (Wait-Port $gamePort 90) { Ok "GameServer is listening on $gamePort" }
else { Bad "GameServer did not open port $gamePort in 90s. Check GameServer\server.log and the server window."; exit 1 }

# 4. DummyClient ----------------------------------------------------------------------------
$dummyDir = Join-Path $Root 'DummyClient'
New-Item -ItemType Directory -Force -Path $dummyDir | Out-Null
Info "Starting DummyClient ..."
Start-Process -FilePath (Join-Path $bin 'DummyClient.exe') -WorkingDirectory $dummyDir | Out-Null

Write-Host ""
Ok "All started."
Write-Host ""
Write-Host "In the DummyClient window:"
Write-Host "   type  add   then Enter,  then a number (e.g. 50)  then Enter   -> 50 dummy clients log in, create a character and move around"
Write-Host "   type  q     then Enter                                          -> quit the dummy client"
Write-Host "In the LoginServer / GameServer windows: type  q  then Enter to shut down."
Write-Host "Stop everything:  3_Stop.bat"
