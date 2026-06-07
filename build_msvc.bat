@echo off
REM Compila com MSVC (cl.exe) - requer Visual Studio ou Build Tools instalado
REM Execute este .bat de dentro do "Developer Command Prompt for VS"

echo Compilando Tetris com MSVC cl.exe...
cl /O2 /W3 /EHsc tetris.cpp /link /SUBSYSTEM:WINDOWS /ENTRY:WinMainCRTStartup gdi32.lib user32.lib kernel32.lib /OUT:tetris.exe

if %ERRORLEVEL% == 0 (
    echo.
    echo Compilado com sucesso! Execute: tetris.exe
) else (
    echo.
    echo ERRO. Execute este script dentro do Developer Command Prompt do Visual Studio.
    echo Ou instale as Build Tools: https://aka.ms/vs/17/release/vs_BuildTools.exe
)
pause
