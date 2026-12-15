@echo off
rem Instala os lutadores novos (veja LEIA.txt)
cd /d "%~dp0"
set PY=
where py >nul 2>nul && set PY=py -3
if not defined PY where python >nul 2>nul && set PY=python
if not defined PY (
  echo Falta o Python 3: instale em https://www.python.org/downloads/ marcando "Add python.exe to PATH" e rode de novo.
  pause
  exit /b 1
)
%PY% -c "import numpy, PIL" 2>nul || %PY% -m pip install --user numpy pillow
%PY% adicionar.py %*
pause
