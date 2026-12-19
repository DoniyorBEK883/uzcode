@echo off
chcp 65001 >nul
setlocal
title UZCODE o'rnatish
echo.
echo   ===== UZCODE 1.1 - o'zbekcha dasturlash tili =====
echo.

rem --- 1. Python'ni topish ---
set "PY="
for /f "delims=" %%i in ('python -c "import sys;print(sys.executable)" 2^>nul') do set "PY=%%i"
if not defined PY for /f "delims=" %%i in ('py -3 -c "import sys;print(sys.executable)" 2^>nul') do set "PY=%%i"
if not defined PY goto python_yoq
"%PY%" -c "import sys; sys.exit(0 if sys.version_info >= (3, 9) else 1)"
if errorlevel 1 goto python_eski
echo [1/4] Python topildi: %PY%

rem --- 2. Fayllarni nusxalash ---
set "DIR=%LOCALAPPDATA%\UZCODE"
if not exist "%DIR%" mkdir "%DIR%"
copy /y "%~dp0uzcode.py" "%DIR%\uzcode.py" >nul
if errorlevel 1 goto nusxa_xato
> "%DIR%\uzcode.bat" echo @echo off
>> "%DIR%\uzcode.bat" echo "%PY%" "%%~dp0uzcode.py" %%*
echo [2/4] O'rnatildi: %DIR%

rem --- 3. PATH ga qo'shish (uzcode buyrug'i hamma joyda ishlashi uchun) ---
powershell -NoProfile -ExecutionPolicy Bypass -Command "$d='%DIR%'; $p=[Environment]::GetEnvironmentVariable('Path','User'); if(-not $p){$p=''}; if(($p -split ';') -notcontains $d){[Environment]::SetEnvironmentVariable('Path', ($p.TrimEnd(';') + ';' + $d).TrimStart(';'), 'User')}"
echo [3/4] PATH yangilandi

rem --- 4. .uz fayllarni ikki marta bosib ishga tushirish ---
reg add "HKCU\Software\Classes\.uz" /ve /d "UZCODE.Dastur" /f >nul
reg add "HKCU\Software\Classes\UZCODE.Dastur" /ve /d "UZCODE dasturi" /f >nul
reg add "HKCU\Software\Classes\UZCODE.Dastur\shell\open\command" /ve /d "cmd.exe /k \"\"%DIR%\uzcode.bat\" \"%%1\"\"" /f >nul
echo [4/4] .uz fayllar UZCODE bilan bog'landi

rem --- VS Code kengaytmasi (bo'lsa) ---
where code >nul 2>nul
if errorlevel 1 goto tayyor
if exist "%~dp0uzcode-vscode.vsix" call code --install-extension "%~dp0uzcode-vscode.vsix" --force >nul 2>nul
echo [+] VS Code uchun UZCODE ranglash kengaytmasi o'rnatildi

:tayyor
echo.
echo   TAYYOR! Yangi terminal oching va yozing:
echo       uzcode --versiya
echo       uzcode dastur.uz
echo.
pause
exit /b 0

:python_yoq
echo [X] Python topilmadi.
echo     https://www.python.org/downloads/ saytidan Python 3 ni o'rnating.
echo     O'rnatishda "Add python.exe to PATH" belgisini qo'yishni unutmang!
pause
exit /b 1

:python_eski
echo [X] Python versiyasi eski. Python 3.9 yoki yangisi kerak.
pause
exit /b 1

:nusxa_xato
echo [X] uzcode.py topilmadi. ornatish.bat va uzcode.py bitta papkada bo'lishi kerak.
pause
exit /b 1
