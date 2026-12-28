param(
    [string]$EnginePath = ""
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
$uproject = Join-Path $repoRoot "RevefEroc.uproject"
$pyScript = Join-Path $PSScriptRoot "init_screens.py"

if (-not $EnginePath) {
    $builds = Get-ItemProperty -Path "HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds" -ErrorAction SilentlyContinue
    if ($builds -and $builds."5.9") {
        $EnginePath = $builds."5.9"
    }
}

if (-not $EnginePath) {
    throw "Could not locate UE 5.9 installation. Pass -EnginePath explicitly."
}

$editorCmd = Join-Path $EnginePath "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
if (-not (Test-Path $editorCmd)) {
    throw "UnrealEditor-Cmd.exe not found at: $editorCmd"
}

Write-Host "Running global screen initializer via UE 5.9..."
& $editorCmd $uproject "-ExecutePythonScript=$pyScript" -unattended -nop4 -nosplash -NullRHI -stdout -FullStdOutLogOutput
if ($LASTEXITCODE -ne 0) {
    throw "UnrealEditor-Cmd exited with code $LASTEXITCODE"
}
Write-Host "Done."
