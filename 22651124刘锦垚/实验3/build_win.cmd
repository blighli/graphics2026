@echo off
setlocal
pushd "%~dp0" || exit /b 1
if exist "C:\msys64\ucrt64\bin\g++.exe" set "PATH=C:\msys64\ucrt64\bin;%PATH%"
where g++.exe >nul 2>nul
if errorlevel 1 (
    echo Install MSYS2 UCRT64 GCC and GLFW first. See README.md.
    goto failed
)
if not exist "build-win\assets\" mkdir "build-win\assets" || goto failed
if not exist "build-win\shaders\" mkdir "build-win\shaders" || goto failed
echo Building Qinglan 24...
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -static -s -mwindows src\main.cpp src\model.cpp src\renderer.cpp -o build-win\qinglan.exe -lglfw3 -lopengl32 -lgdi32 -lshell32
if errorlevel 1 goto failed
copy /Y "assets\qinglan.*" "build-win\assets\" >nul || goto failed
copy /Y "shaders\*.vert" "build-win\shaders\" >nul || goto failed
copy /Y "shaders\*.frag" "build-win\shaders\" >nul || goto failed
echo Ready: build-win\qinglan.exe
popd
exit /b 0
:failed
echo Build failed.
popd
exit /b 1
