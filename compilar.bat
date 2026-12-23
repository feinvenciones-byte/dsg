@echo off
cd /d "%~dp0"
cmake -B build -A x64 || goto error
cmake --build build --config Release || goto error
echo.
echo LISTO. El plugin esta en build\Expericiencia_artefacts\Release\VST3
pause
exit /b 0
:error
echo Hubo un error. Copia el texto de arriba y envialo para revisarlo.
pause
exit /b 1
