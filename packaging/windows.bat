@echo off
rem Usage: packaging\windows.bat [build-directory [destination]]
setlocal
if defined PYTHON goto custom_python
py -3 --version >nul 2>nul
if not errorlevel 1 goto python_launcher
python -c "import sys; sys.exit(sys.version_info[0] != 3)" >nul 2>nul
if not errorlevel 1 goto python_command
echo cxasm package: Python 3 is required; set PYTHON to its executable path 1>&2
exit /b 1

:custom_python
set "CX_PYTHON=%PYTHON:"=%"
"%CX_PYTHON%" "%~dp0package_cxasm.py" --platform windows %*
exit /b %errorlevel%

:python_launcher
py -3 "%~dp0package_cxasm.py" --platform windows %*
exit /b %errorlevel%

:python_command
python "%~dp0package_cxasm.py" --platform windows %*
exit /b %errorlevel%
