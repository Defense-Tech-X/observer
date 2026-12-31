$ErrorActionPreference = 'Stop'
$ObserverRoot = Split-Path -Parent $PSScriptRoot

function Get-VsInstallPath {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path $vswhere)) { return $null }
    $path = & $vswhere -latest -products * `
        -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
        -property installationPath 2>$null
    if ($LASTEXITCODE -ne 0 -or [string]::IsNullOrWhiteSpace($path)) { return $null }
    return $path.Trim()
}

function Import-VsDevEnvironment {
    $install = Get-VsInstallPath
    if (-not $install) { throw 'MSVC Build Tools not found.' }
    $vsdevcmd = Join-Path $install 'Common7\Tools\VsDevCmd.bat'
    if (-not (Test-Path $vsdevcmd)) { throw 'VsDevCmd.bat not found.' }

    $marker = '__VSDEVCMD_ENV_START__'
    $output = & cmd.exe /c "call `"$vsdevcmd`" -arch=amd64 -host_arch=amd64 -no_logo && echo $marker && set"
    if ($LASTEXITCODE -ne 0) { throw "VsDevCmd failed with exit code $LASTEXITCODE" }

    $dump = $false
    $lastName = $null
    foreach ($raw in $output) {
        $line = [string]$raw
        if (-not $dump) {
            if ($line.Trim() -eq $marker) { $dump = $true }
            continue
        }
        if ($line -match '^([A-Za-z0-9_().]+)=(.*)$') {
            $lastName = $matches[1]
            [System.Environment]::SetEnvironmentVariable($lastName, $matches[2], 'Process')
        } elseif ($lastName) {
            $previous = [System.Environment]::GetEnvironmentVariable($lastName, 'Process')
            [System.Environment]::SetEnvironmentVariable($lastName, "$previous$line", 'Process')
        }
    }
}

if (-not (Get-Command node -ErrorAction SilentlyContinue)) {
    throw 'Node.js is not on PATH.'
}

Import-VsDevEnvironment

if (-not $env:VSCMD_VER) {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $version = & $vswhere -latest -products * -property installationVersion
    if ($LASTEXITCODE -ne 0 -or [string]::IsNullOrWhiteSpace($version)) {
        throw 'Visual Studio installationVersion was not reported.'
    }
    $env:VSCMD_VER = $version.Trim()
}

Set-Location $ObserverRoot
# Prefer *.cmd: PowerShell may resolve npm/npx to unsigned npm.ps1 and block it.
$npmCmd = Get-Command npm.cmd -ErrorAction SilentlyContinue
if (-not $npmCmd) { throw 'npm.cmd not found on PATH.' }
$npxCmd = Get-Command npx.cmd -ErrorAction SilentlyContinue
if (-not $npxCmd) { throw 'npx.cmd not found on PATH.' }

& $npmCmd.Source install --no-fund --no-audit --ignore-scripts
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& $npxCmd.Source node-gyp rebuild
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$addon = Join-Path $ObserverRoot 'build\Release\vision_observer.node'
if (-not (Test-Path $addon)) {
    throw "node-gyp did not produce $addon"
}
Write-Host "Built $addon"
