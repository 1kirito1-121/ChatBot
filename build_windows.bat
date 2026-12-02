@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0build_windows.ps1" %*
set "build_exit_code=%ERRORLEVEL%"
if not "%build_exit_code%"=="0" (
    echo.
    echo Windows build failed with exit code %build_exit_code%.
) else (
    echo.
    echo Windows build completed. Open build-windows\package\chat_bot.exe
)
pause
exit /b %build_exit_code%