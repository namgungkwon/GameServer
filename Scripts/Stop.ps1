# Stop everything started by Start.ps1.
. (Join-Path $PSScriptRoot 'Common.ps1')

foreach ($n in 'DummyClient', 'GameServer', 'LoginServer') {
    $procs = Get-Process -Name $n -ErrorAction SilentlyContinue
    if ($procs) { $procs | Stop-Process -Force; Ok "$n stopped" } else { Info "$n is not running" }
}

# Only stop the Redis instance that Start.ps1 launched (never a Redis the user runs on their own).
$pidFile = Join-Path (Join-Path $env:TEMP 'GameServerRedis') 'redis.pid'
if (Test-Path $pidFile) {
    $id = [int](Get-Content $pidFile)
    $p = Get-Process -Id $id -ErrorAction SilentlyContinue
    if ($p -and $p.ProcessName -eq 'redis-server') { $p | Stop-Process -Force; Ok "Redis stopped" }
    Remove-Item $pidFile -Force
} else {
    Info "No Redis started by 2_Start.bat was found"
}
