@echo off
REM Compila ExtraccionEditor y deja la ventana abierta al terminar
call "F:\Programs\UnrealEngine\UE_5.8\Engine\Build\BatchFiles\Build.bat" ExtraccionEditor Win64 Development -Project="%~dp0Extraccion.uproject" -WaitMutex -FromMSBuild
set BUILD_RESULT=%ERRORLEVEL%
echo.
if %BUILD_RESULT%==0 (echo === BUILD OK ===) else (echo === BUILD FALLIDO - codigo %BUILD_RESULT% ===)
pause
exit /b %BUILD_RESULT%
