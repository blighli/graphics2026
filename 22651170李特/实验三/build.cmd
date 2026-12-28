@echo off
setlocal
cd /d "%~dp0"
if not defined GLFW_ROOT if exist glfw\lib\libglfw3.a set "GLFW_ROOT=glfw"
if not defined GLFW_ROOT set "GLFW_ROOT=..\..\..\graphics2026-tutorial\glfw"
if not exist build mkdir build
if not exist glfw\lib\libglfw3.a if exist "%GLFW_ROOT%\..\build" for %%I in ("%GLFW_ROOT%\..\build") do set "TMP=%%~fI"
set "TEMP=%TMP%"
g++ -pipe -std=c++17 -O1 -Wall main.cpp -I "%GLFW_ROOT%\include" -L "%GLFW_ROOT%\lib" -static -lglfw3 -lglu32 -lopengl32 -lgdi32 -o build\SkyMart.exe
if errorlevel 1 exit /b 1
echo Built build\SkyMart.exe


