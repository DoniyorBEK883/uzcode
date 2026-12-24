@echo off
chcp 65001 >nul
setlocal
title UZCODE 2.0 o'rnatish
echo.
echo   ===== UZCODE 2.0 - o'zbekcha dasturlash tili =====
echo.
if not exist "%~dp0uzcode.exe" goto nusxa_xato
set "DIR=%LOCALAPPDATA%\UZCODE"
if not exist "%DIR%" mkdir "%DIR%"
copy /y "%~dp0uzcode.exe" "%DIR%\uzcode.exe" >nul
if errorlevel 1 goto nusxa_xato
rem eski 1.x fayllari
del /q "%DIR%\uzcode.py" "%DIR%\uzcode.bat" >nul 2>nul
echo [1/3] O'rnatildi: %DIR%
powershell -NoProfile -Command "$d=$env:DIR; $k=[Microsoft.Win32.Registry]::CurrentUser.OpenSubKey('Environment',$true); $p=[string]$k.GetValue('Path','','DoNotExpandEnvironmentNames'); if(($p -split ';') -notcontains $d){$k.SetValue('Path',($p.TrimEnd(';')+';'+$d).TrimStart(';'),'ExpandString')}; [Environment]::SetEnvironmentVariable('UZCODE_HOME',$d,'User')"
echo [2/3] PATH yangilandi
reg add "HKCU\Software\Classes\.uz" /ve /d "UZCODE.Dastur" /f >nul
reg add "HKCU\Software\Classes\UZCODE.Dastur" /ve /d "UZCODE dasturi" /f >nul
reg add "HKCU\Software\Classes\UZCODE.Dastur\shell\open\command" /ve /d "cmd.exe /k \"\"%DIR%\uzcode.exe\" \"%%1\"\"" /f >nul
echo [3/3] .uz fayllar UZCODE bilan bog'landi
where code >nul 2>nul
if errorlevel 1 goto tayyor
if exist "%~dp0uzcode-vscode.vsix" call code --install-extension "%~dp0uzcode-vscode.vsix" --force >nul 2>nul
echo [+] VS Code kengaytmasi o'rnatildi
:tayyor
echo.
echo   TAYYOR! Yangi terminal oching va yozing:
echo       uzcode --versiya
echo       uzcode dastur.uz
echo.
pause
exit /b 0
:nusxa_xato
echo [X] uzcode.exe topilmadi yoki nusxalanmadi. Arxivni to'liq oching va ochiq UZCODE oynalarini yoping.
pause
exit /b 1
