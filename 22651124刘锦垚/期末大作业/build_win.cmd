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
echo Building Qinglan Post...
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -static -s -mwindows src\main.cpp src\game.cpp src\rail.cpp src\dispatch.cpp src\model.cpp src\mesh.cpp src\land.cpp src\stock.cpp src\track.cpp src\villages.cpp src\scene.cpp src\camera.cpp src\renderer.cpp src\ui.cpp src\sound.cpp -o build-win\mailrail.exe -lglfw3 -lopengl32 -lgdiplus -lwinmm -lgdi32 -lshell32 -lole32
if errorlevel 1 goto failed
copy /Y "assets\qinglan.*" "build-win\assets\" >nul || goto failed
copy /Y "shaders\*.vert" "build-win\shaders\" >nul || goto failed
copy /Y "shaders\*.frag" "build-win\shaders\" >nul || goto failed
echo Ready: build-win\mailrail.exe
popd
exit /b 0
:failed
echo Build failed.
popd
exit /b 1
