@echo off
cd /d "%~dp0"
g++ -std=c++11 -O2 Experimentos.cpp Grafo.cpp NumeroMinimoClics.cpp ProximidadTematica.cpp RelacionesTematicas.cpp ConexionesPrincipales.cpp -o experimentos.exe
if errorlevel 1 exit /b 1
echo Compilacion correcta.
