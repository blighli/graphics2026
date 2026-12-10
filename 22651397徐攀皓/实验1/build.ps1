param([Parameter(Mandatory=$true)][string]$GlfwRoot)
$ErrorActionPreference = 'Stop'
$GlfwRoot = (Resolve-Path -LiteralPath $GlfwRoot).Path
$outDir = Join-Path $PSScriptRoot 'build'
New-Item -ItemType Directory -Path $outDir -Force | Out-Null
foreach ($program in @('square', 'cube')) {
    & gcc '-std=c11' '-Wall' '-Wextra' '-Wpedantic' '-O2' '-static-libgcc' '-mwindows' `
        (Join-Path $PSScriptRoot "$program/main.c") `
        "-I$GlfwRoot/include" "-L$GlfwRoot/lib-mingw-w64" `
        '-lglfw3' '-lopengl32' '-lgdi32' '-lm' `
        '-o' (Join-Path $outDir "$program.exe")
    if ($LASTEXITCODE -ne 0) { throw "Build failed: $program" }
}
Write-Host "Built square.exe and cube.exe in $outDir"
