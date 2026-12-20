@echo off
setlocal
cd /d "%~dp0"
py -3 -B tools\portboard\board.py serve --open
if errorlevel 1 pause
