param(
    [string]$BuildDirectory = 'cmake-build-debug',
    [ValidateSet('auto','gl','cpu')][string]$Backend = 'auto',
    [switch]$Demo,
    [switch]$NoOverlay
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$build = if ([System.IO.Path]::IsPathRooted($BuildDirectory)) { $BuildDirectory } else { Join-Path $root $BuildDirectory }
$exe = Join-Path $build 'GameLL.exe'
if (!(Test-Path $exe)) { $exe = Join-Path $build 'Release\GameLL.exe' }
if (!(Test-Path $exe)) { throw "GameLL.exe not found in $build" }
$oldRate = $env:GAMELL_SMOKE_FPS
$oldRoot = $env:GAMELL_ROOT
$oldBackend = $env:GAMELL_3D_BACKEND
$oldOverlay = $env:GAMELL_3D_OVERLAY
Push-Location $root
try {
    $env:GAMELL_ROOT = $root
    $env:GAMELL_3D_BACKEND = $Backend
    $env:GAMELL_3D_OVERLAY = if ($NoOverlay) { $null } else { '1' }
    $arguments = @('--map','HYBRID')
    if ($Demo) {
        $env:GAMELL_SMOKE_FPS = '30'
        $names = 'idle','walk','run','crouch','crouch_walk','aim','shoot','reload','melee','hurt','death','interact','auto'
        $script = ('game:10,' + (($names | ForEach-Object { "clip:${_}:48" }) -join ','))
        $arguments += @('--smoke',$script)
    }
    $process = Start-Process -FilePath $exe -ArgumentList $arguments -PassThru -Wait
    if ($process.ExitCode) { throw "GameLL exited with code $($process.ExitCode)" }
} finally {
    $env:GAMELL_SMOKE_FPS = $oldRate
    $env:GAMELL_ROOT = $oldRoot
    $env:GAMELL_3D_BACKEND = $oldBackend
    $env:GAMELL_3D_OVERLAY = $oldOverlay
    Pop-Location
}
