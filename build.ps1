param(
    [string]$Target = "all",
    [switch]$RunTests
)

$ErrorActionPreference = "Stop"

$ProjectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$SrcCommon = Join-Path $ProjectRoot "src\common"
$SrcP1 = Join-Path $ProjectRoot "src\problem1"
$SrcP2 = Join-Path $ProjectRoot "src\problem2"
$SrcP3 = Join-Path $ProjectRoot "src\extra_credit"
$TestsDir = Join-Path $ProjectRoot "tests"
$GlutDir = Join-Path $ProjectRoot "third_party\glut"
$BinDir = Join-Path $ProjectRoot "build\bin"

New-Item -ItemType Directory -Force -Path $BinDir | Out-Null

function Find-Compiler32 {
    $candidates = @(
        "i686-w64-mingw32-g++.exe",
        "i686-w64-mingw32-clang++.exe"
    )
    foreach ($name in $candidates) {
        $cmd = Get-Command $name -ErrorAction SilentlyContinue
        if ($cmd) { return $cmd.Source }
    }

    $wingetRoot = Join-Path $env:LOCALAPPDATA "Microsoft\WinGet\Packages"
    if (Test-Path $wingetRoot) {
        $found = Get-ChildItem -LiteralPath $wingetRoot -Recurse -Filter "i686-w64-mingw32-g++.exe" -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($found) { return $found.FullName }
    }

    $extraDirs = @(
        (Join-Path $env:LOCALAPPDATA "Programs\llvm-mingw"),
        "C:\llvm-mingw\bin",
        "C:\mingw32\bin",
        "C:\msys64\mingw32\bin"
    )
    foreach ($dir in $extraDirs) {
        if (Test-Path $dir) {
            $found = Get-ChildItem -LiteralPath $dir -Recurse -Filter "i686-w64-mingw32-g++.exe" -ErrorAction SilentlyContinue | Select-Object -First 1
            if ($found) { return $found.FullName }
        }
    }

    throw "32-bit C++ compiler (i686-w64-mingw32-g++.exe) not found. Install MartinStorsjo.LLVM-MinGW.UCRT or add its bin folder to PATH."
}

$Compiler = Find-Compiler32
Write-Host "Using 32-bit compiler: $Compiler" -ForegroundColor Cyan

# Ensure runtime GLUT DLL is next to the built executables
Copy-Item -LiteralPath (Join-Path $GlutDir "glut32.dll") -Destination (Join-Path $BinDir "glut32.dll") -Force

$CommonFlags = @(
    "-std=c++17",
    "-O2",
    "-static",
    "-Wall",
    "-Wextra",
    "-pedantic",
    "-I$SrcCommon",
    "-isystem",
    $GlutDir
)

$GlutCompileFlags = @(
    "-D_STDCALL_SUPPORTED",
    "-DGLUT_DISABLE_ATEXIT_HACK",
    "-DGLUT_NO_LIB_PRAGMA"
)

$GlutLinkFlags = @(
    (Join-Path $GlutDir "glut32.lib"),
    "-lopengl32",
    "-lglu32",
    "-lwinmm",
    "-lgdi32"
)

function Invoke-Compile {
    param(
        [string]$Name,
        [string[]]$Sources,
        [string[]]$ExtraIncludeDirs,
        [string[]]$CompileFlags,
        [string[]]$LinkFlags,
        [string]$OutExe
    )
    Write-Host "Building $Name..." -ForegroundColor Yellow
    $argsList = @()
    $argsList += $CommonFlags
    foreach ($inc in $ExtraIncludeDirs) { $argsList += "-I$inc" }
    $argsList += $CompileFlags
    $argsList += $Sources
    $argsList += "-o"
    $argsList += $OutExe
    $argsList += $LinkFlags

    & $Compiler @argsList
    if ($LASTEXITCODE -ne 0) {
        throw "Compilation failed for $Name (exit code $LASTEXITCODE)."
    }
    Write-Host "Built: $OutExe" -ForegroundColor Green
}

$CommonGuiSources = @(
    (Join-Path $SrcCommon "Canvas.cpp"),
    (Join-Path $SrcCommon "Grid2D.cpp"),
    (Join-Path $SrcCommon "GridCanvas.cpp"),
    (Join-Path $SrcCommon "CircleAlgorithms.cpp")
)

if ($Target -eq "all" -or $Target -eq "tests") {
    $TestExe = Join-Path $BinDir "test_algorithms.exe"
    Invoke-Compile -Name "Unit Tests" `
        -Sources @((Join-Path $SrcCommon "Grid2D.cpp"), (Join-Path $SrcCommon "CircleAlgorithms.cpp"), (Join-Path $TestsDir "test_algorithms.cpp")) `
        -ExtraIncludeDirs @() `
        -CompileFlags @() `
        -LinkFlags @() `
        -OutExe $TestExe
    if ($RunTests) {
        Write-Host "Running Unit Tests..." -ForegroundColor Cyan
        & $TestExe
        if ($LASTEXITCODE -ne 0) { throw "Unit tests failed." }
    }
}

if ($Target -eq "all" -or $Target -eq "problem1") {
    $P1Exe = Join-Path $BinDir "Problem1_CircleRasterization.exe"
    Invoke-Compile -Name "Problem 1 (Circle Rasterization)" `
        -Sources ($CommonGuiSources + @((Join-Path $SrcP1 "Problem1Canvas.cpp"), (Join-Path $SrcP1 "main_problem1.cpp"))) `
        -ExtraIncludeDirs @($SrcP1) `
        -CompileFlags $GlutCompileFlags `
        -LinkFlags $GlutLinkFlags `
        -OutExe $P1Exe
}

if ($Target -eq "all" -or $Target -eq "problem2") {
    $P2Exe = Join-Path $BinDir "Problem2_BestFitCircle.exe"
    Invoke-Compile -Name "Problem 2 (Best-Fit Circle)" `
        -Sources ($CommonGuiSources + @((Join-Path $SrcP2 "Problem2Canvas.cpp"), (Join-Path $SrcP2 "main_problem2.cpp"))) `
        -ExtraIncludeDirs @($SrcP2) `
        -CompileFlags $GlutCompileFlags `
        -LinkFlags $GlutLinkFlags `
        -OutExe $P2Exe
}

if ($Target -eq "all" -or $Target -eq "extra_credit") {
    $P3Exe = Join-Path $BinDir "Problem3_BestFitEllipse.exe"
    Invoke-Compile -Name "Extra Credit (Best-Fit Ellipse)" `
        -Sources ($CommonGuiSources + @((Join-Path $SrcP3 "Problem3Canvas.cpp"), (Join-Path $SrcP3 "main_problem3.cpp"))) `
        -ExtraIncludeDirs @($SrcP3) `
        -CompileFlags $GlutCompileFlags `
        -LinkFlags $GlutLinkFlags `
        -OutExe $P3Exe
}

Write-Host "Build completed successfully." -ForegroundColor Green
