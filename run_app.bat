@echo off
cd /d "%~dp0"
if not exist build\edit_distance.dll call build_windows.bat
where pyw >nul 2>nul && (start "" pyw app\gui.py & exit /b)
where pythonw >nul 2>nul && (start "" pythonw app\gui.py & exit /b)
python app\gui.py
