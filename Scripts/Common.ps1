# Common helpers. Dot-sourced by the other scripts. (ASCII only on purpose)
$script:Root = Split-Path -Parent $PSScriptRoot

function Info($m) { Write-Host "[INFO] $m" }
function Ok($m)   { Write-Host "[ OK ] $m" -ForegroundColor Green }
function Warn($m) { Write-Host "[WARN] $m" -ForegroundColor Yellow }
function Bad($m)  { Write-Host "[FAIL] $m" -ForegroundColor Red }

function Get-ServerConfig {
    $path = Join-Path $script:Root 'GameServer\server.json'
    if (-not (Test-Path $path)) {
        $sample = Join-Path $script:Root 'GameServer\server.sample.json'
        if (Test-Path $sample) {
            Copy-Item $sample $path
            Info "GameServer\server.json was missing -> created from server.sample.json"
        } else {
            throw "GameServer\server.json not found (and no server.sample.json)."
        }
    }
    return (Get-Content -Raw -Path $path | ConvertFrom-Json)
}

function Test-Port([int]$Port) {
    $c = New-Object System.Net.Sockets.TcpClient
    try {
        $iar = $c.BeginConnect('127.0.0.1', $Port, $null, $null)
        if ($iar.AsyncWaitHandle.WaitOne(300) -and $c.Connected) { return $true }
        return $false
    } catch { return $false } finally { $c.Close() }
}

function Wait-Port([int]$Port, [int]$Seconds) {
    $end = (Get-Date).AddSeconds($Seconds)
    while ((Get-Date) -lt $end) {
        if (Test-Port $Port) { return $true }
        Start-Sleep -Milliseconds 500
    }
    return $false
}

function Find-SqlLocalDb {
    $cmd = Get-Command 'sqllocaldb.exe' -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    $hits = Get-ChildItem -Path "$env:ProgramFiles\Microsoft SQL Server\*\Tools\Binn\SqlLocalDB.exe" -ErrorAction SilentlyContinue |
            Sort-Object FullName -Descending
    if ($hits) { return $hits[0].FullName }
    return $null
}
