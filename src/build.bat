@echo off
setlocal

where gcc >nul 2>nul
if errorlevel 1 (
    echo [!] gcc не найден в PATH.
    echo     Установите w64devkit и добавьте его bin в PATH.
    pause
    exit /b 1
)

set SRC=main.c utils.c player.c map.c entity.c adventure.c save.c daily.c

for %%F in (%SRC%) do (
    if not exist %%F (
        echo [!] Не найден файл: %%F
        pause
        exit /b 1
    )
)

echo [*] Сборка (только стандартная библиотека C)...
gcc -std=c11 -Wall -Wextra -O2 -static ^
    -finput-charset=UTF-8 -fexec-charset=UTF-8 ^
    %SRC% -o farmer.exe

if errorlevel 1 (
    echo.
    echo [!] Сборка не удалась. Смотрите ошибки выше.
    pause
    exit /b 1
)

echo.
echo [+] Готово: farmer.exe
echo     Запуск: farmer.exe
echo     С сохранением: farmer.exe save.txt
pause
endlocal