@echo off
cd /d "%~dp0"
set "PY=py -3"
py -3 --version >nul 2>&1
if errorlevel 1 set "PY=python"
%PY% --version || goto failed
if not exist .flash-env\Scripts\python.exe %PY% -m venv .flash-env
if not exist .flash-env\Scripts\python.exe goto failed
.flash-env\Scripts\python.exe -m pip install esptool==4.8.1 || goto failed
.flash-env\Scripts\python.exe flash.py || goto failed
pause
exit /b 0
:failed
echo Check the error above. See README.md for setup and recovery.
pause
exit /b 1
