# Environment check + LocalDB instance + database/tables creation.
# Safe to run more than once (idempotent).
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')
$failed = $false

Write-Host ""
Write-Host "=== GameServer test environment setup ==="
Write-Host ""

# 1. OS ----------------------------------------------------------------------
if ([Environment]::Is64BitOperatingSystem) { Ok "64-bit Windows" } else { Bad "64-bit Windows is required"; $failed = $true }

# 2. Binaries ------------------------------------------------------------------
foreach ($n in 'LoginServer', 'GameServer', 'DummyClient') {
    $exe = Join-Path $Root "Binary\Release\$n.exe"
    if (Test-Path $exe) { Ok "$n.exe found" }
    else { Bad "Binary\Release\$n.exe not found -> run Build.bat, or use the release zip"; $failed = $true }
}
$redisExe = Join-Path $Root 'Redis-x64-5.0.14.1\redis-server.exe'
if (Test-Path $redisExe) { Ok "redis-server.exe found" } else { Bad "Redis-x64-5.0.14.1\redis-server.exe not found"; $failed = $true }

# 3. Visual C++ runtime ----------------------------------------------------------
$rt = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\x64' -ErrorAction SilentlyContinue
if ($rt -and $rt.Installed -eq 1) {
    if ($rt.Major -eq 14 -and $rt.Minor -lt 50) {
        Warn "VC++ runtime $($rt.Major).$($rt.Minor) is older than the toolset used to build (v145 = 14.5x). Update it: https://aka.ms/vs/17/release/vc_redist.x64.exe"
    } else { Ok "VC++ runtime $($rt.Major).$($rt.Minor)" }
} else {
    Warn "VC++ x64 runtime not found. Install: https://aka.ms/vs/17/release/vc_redist.x64.exe"
}

# 4. ODBC Driver 18 ----------------------------------------------------------------
$odbc = Get-ItemProperty 'HKLM:\SOFTWARE\ODBC\ODBCINST.INI\ODBC Drivers' -ErrorAction SilentlyContinue
if ($odbc -and $odbc.'ODBC Driver 18 for SQL Server' -eq 'Installed') { Ok "ODBC Driver 18 for SQL Server" }
else {
    Bad "'ODBC Driver 18 for SQL Server' is not installed. Download: https://aka.ms/downloadmsodbcsql  (or: winget install Microsoft.msodbcsql.18)"
    $failed = $true
}

# 5. Config --------------------------------------------------------------------------
$cfg = Get-ServerConfig
$dbHost = [string]$cfg.database.host
$dbName = [string]$cfg.database.name
if ($dbName -notmatch '^[A-Za-z0-9_]+$') { Bad "database.name in server.json may only contain letters, digits and underscore"; exit 1 }
Ok "server.json: host=$dbHost  database=$dbName"

# 6. LocalDB instance ------------------------------------------------------------------
if ($dbHost -match '^\(localdb\)\\(.+)$') {
    $inst = $Matches[1]
    $ldb = Find-SqlLocalDb
    if (-not $ldb) {
        Bad "SQL Server LocalDB is not installed. Install 'SQL Server Express LocalDB' (SqlLocalDB.msi) from https://www.microsoft.com/sql-server/sql-server-downloads  (Express -> Download media -> LocalDB), or use Visual Studio's 'Data storage and processing' workload."
        $failed = $true
    } else {
        $existing = @(& $ldb info)
        if ($existing -notcontains $inst) {
            Info "Creating LocalDB instance '$inst' ..."
            & $ldb create $inst | Out-Null
        }
        & $ldb start $inst | Out-Null
        if ($LASTEXITCODE -eq 0) { Ok "LocalDB instance '$inst' is running" } else { Bad "Could not start LocalDB instance '$inst'"; $failed = $true }
    }
} else {
    Info "database.host is not LocalDB; assuming the SQL Server instance '$dbHost' is already running."
}

if ($failed) {
    Write-Host ""
    Bad "Fix the items above and run 1_Setup.bat again."
    exit 1
}

# 7. Database + tables ------------------------------------------------------------------
Add-Type -AssemblyName System.Data
function New-ConnString([string]$db) {
    if ([int]$cfg.database.trustedConnection -ne 0) {
        return "Server=$dbHost;Database=$db;Integrated Security=True;Connect Timeout=30"
    }
    return "Server=$dbHost;Database=$db;User ID=$($cfg.database.user);Password=$($cfg.database.password);Connect Timeout=30"
}
function Invoke-Sql([string]$connStr, [string]$sql) {
    $conn = New-Object System.Data.SqlClient.SqlConnection($connStr)
    try {
        $conn.Open()
        $cmd = $conn.CreateCommand()
        $cmd.CommandText = $sql
        $cmd.CommandTimeout = 60
        [void]$cmd.ExecuteNonQuery()
    } finally { $conn.Dispose() }
}

try {
    Invoke-Sql (New-ConnString 'master') "IF DB_ID(N'$dbName') IS NULL CREATE DATABASE [$dbName];"
    Ok "Database '$dbName' is ready"

    $schemaPath = Join-Path $Root 'Database\Schema.sql'
    $schema = Get-Content -Raw -Path $schemaPath -Encoding UTF8
    $batches = [regex]::Split($schema, '(?im)^\s*GO\s*$') | Where-Object { $_.Trim().Length -gt 0 }
    foreach ($b in $batches) { Invoke-Sql (New-ConnString $dbName) $b }
    Ok "Tables are ready (Database\Schema.sql: $($batches.Count) batches)"
} catch {
    Bad "Database setup failed: $($_.Exception.Message)"
    exit 1
}

# 8. Connect exactly the way the servers do (ODBC Driver 18) ------------------------------
# The servers build this string in DBManager::Init. If this test fails the servers will fail too.
if ([int]$cfg.database.trustedConnection -ne 0) {
    $odbcStr = "Driver={ODBC Driver 18 for SQL Server};Server=$dbHost;database=$dbName;Trusted_Conntection=Yes;"
} else {
    $odbcStr = "Driver={ODBC Driver 18 for SQL Server};Server=$dbHost;database=$dbName;UID=$($cfg.database.user);PID=$($cfg.database.password);"
}
function Test-Odbc([string]$cs) {
    $c = New-Object System.Data.Odbc.OdbcConnection($cs)
    try {
        $c.Open()
        $cmd = $c.CreateCommand(); $cmd.CommandText = 'SELECT COUNT(*) FROM Accounts'
        [void]$cmd.ExecuteScalar()
        return $null
    } catch { return $_.Exception.Message } finally { $c.Dispose() }
}
$err = Test-Odbc $odbcStr
if ($null -eq $err) {
    Ok "ODBC connection test (same connection string as the servers) passed"
} else {
    Warn "ODBC connection test failed: $err"
    $alt = "Driver={ODBC Driver 18 for SQL Server};Server=$dbHost;database=$dbName;Trusted_Connection=Yes;TrustServerCertificate=Yes;"
    $err2 = Test-Odbc $alt
    if ($null -eq $err2) {
        Warn "It works with 'Trusted_Connection=Yes;TrustServerCertificate=Yes;'. DBManager::Init in LoginServer/GameServer needs that connection string (see the README troubleshooting section)."
    } else {
        Bad "Also failed with TrustServerCertificate: $err2"
    }
    exit 1
}

Write-Host ""
Ok "Setup finished. Next: 2_Start.bat"
