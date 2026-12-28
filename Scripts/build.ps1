param(
    [string]$Target = "RevefErocEditor",
    [string]$Platform = "Win64",
    [string]$Configuration = "Development",
    [string]$EnginePath = "",
    [switch]$GenerateProjectFiles
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
$uproject = Join-Path $repoRoot "RevefEroc.uproject"

if (-not $EnginePath) {
    $builds = Get-ItemProperty -Path "HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds" -ErrorAction SilentlyContinue
    if ($builds -and $builds."5.9") {
        $EnginePath = $builds."5.9"
    }
}

if (-not $EnginePath) {
    throw "Could not locate UE 5.9 installation. Pass -EnginePath explicitly."
}

$buildBat = Join-Path $EnginePath "Engine\Build\BatchFiles\Build.bat"
if (-not (Test-Path $buildBat)) {
    throw "Build.bat not found at: $buildBat"
}

if ($GenerateProjectFiles) {
    $dotnetExe = Join-Path $EnginePath "Engine\Binaries\ThirdParty\DotNet\10.0\win-x64\dotnet.exe"
    $ubtDll = Join-Path $EnginePath "Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.dll"
    if ((Test-Path $dotnetExe) -and (Test-Path $ubtDll)) {
        Write-Host "Generating VSCode project files..."
        & $dotnetExe $ubtDll -projectfiles -vscode "-project=$uproject" -game -rocket
        if ($LASTEXITCODE -ne 0) {
            throw "Project file generation failed with exit code $LASTEXITCODE"
        }
    } else {
        Write-Warning "Bundled dotnet.exe or UnrealBuildTool.dll not found; skipping project file generation."
    }
}

Write-Host "Building $Target $Platform $Configuration..."
& $buildBat $Target $Platform $Configuration "-Project=$uproject" -WaitMutex -FromMsBuild
if ($LASTEXITCODE -ne 0) {
    throw "Build failed with exit code $LASTEXITCODE"
}

Write-Host "Build succeeded: $Target $Platform $Configuration"
