$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
if (!(Test-Path vendor)) {
    Expand-Archive -LiteralPath vendor.zip -DestinationPath .
}
gcc -O2 -Ivendor -c vendor/glad.c -o glad.o
if ($LASTEXITCODE) { throw 'GLAD compilation failed' }
g++ -std=c++17 -O2 -Ivendor -Ivendor/include Recovery.cpp glad.o vendor/lib-mingw-w64/libglfw3.a -lgdi32 -lopengl32 -static -mwindows -o Recovery.exe
if ($LASTEXITCODE) { throw 'Recovery compilation failed' }
