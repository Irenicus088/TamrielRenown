param(
    [switch]$DeployToSkyrim,
    [string]$SkyrimPath = "C:\Program Files (x86)\Steam\steamapps\common\Skyrim Special Edition"
)

$ErrorActionPreference = "Stop"
$RepoRoot  = Resolve-Path (Join-Path $PSScriptRoot "..")
$SuiteRoot = "C:\Users\ALLAHINASLANI MERT\.gemini\antigravity\scratch\skyrim-se-combat-suite"
$MsvcRoot  = "C:\msvc-portable"
$EnvJson   = Join-Path $MsvcRoot "msvc_env.json"

$envData  = Get-Content $EnvJson -Raw | ConvertFrom-Json
$userPath = [Environment]::GetEnvironmentVariable("Path", "User")
$machPath = [Environment]::GetEnvironmentVariable("Path", "Machine")
$env:PATH    = "$($envData.binDir);$($envData.sdkBinDir);$userPath;$machPath;$env:PATH"
$env:INCLUDE = ($envData.includes -join ";")
$env:LIB     = ($envData.libs -join ";")

$RcExe = (Join-Path $envData.sdkBinDir "rc.exe") -replace "\\", "/"
$MtExe = (Join-Path $envData.sdkBinDir "mt.exe") -replace "\\", "/"
$ClExe = (Join-Path $envData.binDir "cl.exe") -replace "\\", "/"

$DepsInstall = Join-Path $SuiteRoot "extern\deps-install"
$PrebuiltDir = Join-Path $SuiteRoot "extern\commonlib-prebuilt\commonlibsse-ng-prebuilt-v16.12.0-all-msvc-cmake"
$BuildDir    = Join-Path $RepoRoot "build\release"

Write-Host "=== Configuring TamrielRenown (Release x64 - CommonLibSSE-NG v16.12.0) ===" -ForegroundColor Cyan
& cmake -G Ninja -S $RepoRoot -B $BuildDir `
    "-DCMAKE_BUILD_TYPE=Release" `
    "-DCMAKE_C_COMPILER=$ClExe" `
    "-DCMAKE_CXX_COMPILER=$ClExe" `
    "-DCMAKE_RC_COMPILER=$RcExe" `
    "-DCMAKE_MT=$MtExe" `
    "-DCMAKE_PREFIX_PATH=$DepsInstall" `
    "-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL" `
    "-DCOMMONLIB_PREBUILT_DIR=$PrebuiltDir" `
    "-DENABLE_SKYRIM_SE=ON" `
    "-DENABLE_SKYRIM_AE=ON" `
    "-DENABLE_SKYRIM_VR=ON"
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }

Write-Host "`n=== Compiling TamrielRenown.dll ===" -ForegroundColor Cyan
& cmake --build $BuildDir --parallel
if ($LASTEXITCODE -ne 0) { throw "CMake build failed" }

$dll = Join-Path $RepoRoot "dist\Data\SKSE\Plugins\TamrielRenown.dll"
Write-Host "`n[OK] Built TamrielRenown.dll ($([Math]::Round((Get-Item $dll).Length / 1KB, 1)) KB)" -ForegroundColor Green

if ($DeployToSkyrim -and (Test-Path (Join-Path $SkyrimPath "Data"))) {
    $running = Get-Process -Name "SkyrimSE" -ErrorAction SilentlyContinue
    if ($running) {
        Write-Host "[SKIP DEPLOY] SkyrimSE.exe is currently running!" -ForegroundColor Yellow
    } else {
        Copy-Item -Recurse -Force (Join-Path $RepoRoot "dist\Data\*") (Join-Path $SkyrimPath "Data")
        Write-Host "[DEPLOYED] Copied dist\Data\* to $SkyrimPath\Data" -ForegroundColor Green
    }
}
