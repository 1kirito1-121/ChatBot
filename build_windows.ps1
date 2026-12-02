param(
    [string]$QtRoot = $env:QT_ROOT,
    [ValidateSet("Debug", "Release")]
    [string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"
$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$buildDirectory = Join-Path $projectRoot "build-windows"
$packageDirectory = Join-Path $buildDirectory "package"

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    throw "CMake not found. Install CMake and Visual Studio 2022 C++ Build Tools."
}

if ([string]::IsNullOrWhiteSpace($QtRoot)) {
    $qtRoots = @()
    if (Test-Path "C:\Qt") {
        $qtRoots = Get-ChildItem "C:\Qt" -Directory |
            Sort-Object Name -Descending |
            ForEach-Object { Join-Path $_.FullName "msvc2022_64" }
    }
    $QtRoot = $qtRoots | Where-Object {
        (Test-Path (Join-Path $_ "lib\cmake\Qt6Widgets\Qt6WidgetsConfig.cmake")) -and
        (Test-Path (Join-Path $_ "lib\cmake\Qt6Network\Qt6NetworkConfig.cmake")) -and
        (Test-Path (Join-Path $_ "lib\cmake\Qt6Test\Qt6TestConfig.cmake"))
    } | Select-Object -First 1
}

if ([string]::IsNullOrWhiteSpace($QtRoot)) {
    throw "Qt 6 MSVC 2022 x64 not found. Install Qt 6 with Widgets, Network, and Test, or pass -QtRoot C:\Qt\<version>\msvc2022_64."
}

$requiredQtFiles = @(
    "lib\cmake\Qt6Widgets\Qt6WidgetsConfig.cmake",
    "lib\cmake\Qt6Network\Qt6NetworkConfig.cmake",
    "lib\cmake\Qt6Test\Qt6TestConfig.cmake",
    "bin\windeployqt.exe"
)
foreach ($relativePath in $requiredQtFiles) {
    if (-not (Test-Path (Join-Path $QtRoot $relativePath))) {
        throw "Qt component not found: $(Join-Path $QtRoot $relativePath)"
    }
}

$QtRoot = (Resolve-Path $QtRoot).Path
$env:QT_ROOT = $QtRoot
$env:PATH = "$(Join-Path $QtRoot 'bin');$env:PATH"
if (-not [string]::IsNullOrWhiteSpace($QtRoot)) {
    Write-Host "Using Qt kit: $QtRoot"
}

$configureArguments = @("-S", $projectRoot, "-B", $buildDirectory)
if (-not [string]::IsNullOrWhiteSpace($QtRoot)) {
    $configureArguments += "-DCMAKE_PREFIX_PATH=$QtRoot"
}

& cmake @configureArguments
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& cmake --build $buildDirectory --config $Configuration --parallel
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& ctest --test-dir $buildDirectory -C $Configuration --output-on-failure
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& cmake --install $buildDirectory --config $Configuration --prefix $packageDirectory
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$application = Join-Path $packageDirectory "chat_bot.exe"
if (-not (Test-Path $application)) {
    throw "Build completed, but executable was not found: $application"
}

$deployMode = if ($Configuration -eq "Debug") { "--debug" } else { "--release" }
$deployTool = Join-Path $QtRoot "bin\windeployqt.exe"
& $deployTool $deployMode --compiler-runtime --no-translations $application
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "Windows package created at: $packageDirectory"
Write-Host "Run: $application"