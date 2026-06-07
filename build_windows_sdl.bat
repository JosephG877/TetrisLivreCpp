@echo off
REM build_windows_sdl.bat — compila a versao SDL2 no Windows com MinGW
REM
REM Prerequisitos:
REM   1. MinGW-w64 instalado (https://winlibs.com ou scoop install gcc)
REM   2. SDL2 dev libs para MinGW — baixe os 3 pacotes em:
REM        https://github.com/libsdl-org/SDL/releases        (SDL2-devel-*-mingw.zip)
REM        https://github.com/libsdl-org/SDL_mixer/releases  (SDL2_mixer-devel-*-mingw.zip)
REM        https://github.com/libsdl-org/SDL_ttf/releases    (SDL2_ttf-devel-*-mingw.zip)
REM   3. Extraia todos em C:\SDL2 (de forma que C:\SDL2\include\SDL2\SDL.h exista)
REM   4. Copie os .dll de C:\SDL2\bin\ para a pasta do .exe apos compilar

set SDL2=C:\SDL2

echo Compilando tetris (SDL2)...
g++ -O2 -std=c++17 ^
    -I%SDL2%\include ^
    -L%SDL2%\lib ^
    -o tetris_sdl.exe tetris_sdl.cpp ^
    -lSDL2 -lSDL2main -lSDL2_mixer -lSDL2_ttf ^
    -mwindows -static-libgcc -static-libstdc++

if %ERRORLEVEL% == 0 (
    echo.
    echo Sucesso! Execute: tetris_sdl.exe
    echo Lembre-se de copiar os .dll do SDL2 para esta pasta.
) else (
    echo.
    echo FALHOU. Verifique se o SDL2 esta em %SDL2% e o g++ esta no PATH.
)
pause
