@echo off
REM Compila com MinGW (g++) - requer g++ instalado e no PATH
REM Instalar via: https://winlibs.com  ou  scoop install gcc  ou  MSYS2

echo Compilando Tetris com MinGW g++...
g++ -O2 -std=c++17 -mwindows -o tetris.exe tetris.cpp -lgdi32 -luser32 -lkernel32

if %ERRORLEVEL% == 0 (
    echo.
    echo Compilado com sucesso! Execute: tetris.exe
) else (
    echo.
    echo ERRO na compilacao. Verifique se o g++ esta instalado e no PATH.
    echo Alternativa: use o build_msvc.bat se tiver o Visual Studio instalado.
)
pause
