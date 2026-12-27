@echo off
chcp 65001 >nul
echo ============================================================
echo   BIEN DICH HE THONG QUAN LY NHA HANG (SFML GRAPHICS - WIN)
echo ============================================================

where g++ >nul 2>nul
if errorlevel 1 (
    echo [LOI] Khong tim thay trinh bien dich g++ trong PATH!
    echo Hay cai MSYS2 / MinGW64 (UCRT64) va them thu muc bin vao PATH.
    pause
    exit /b 1
)

echo [1/2] Dang bien dich voi thu vien SFML tinh di kem (sfml/lib-win64)...
g++ -std=c++17 -O2 -DSFML_STATIC -DWIN32_LEAN_AND_MEAN -DNOMINMAX -Isfml/include *.cpp -o quanlycuahang.exe -Wl,--start-group sfml/lib-win64/libsfml-graphics-s.a sfml/lib-win64/libsfml-window-s.a sfml/lib-win64/libsfml-system-s.a sfml/lib-win64/libfreetype.a sfml/lib-win64/libharfbuzz.a -Wl,--end-group -lopengl32 -lgdi32 -lwinmm -luser32 -ladvapi32
if not errorlevel 1 goto :THANH_CONG

echo.
echo [Thong bao] Thu chuyen sang thu vien SFML cai tren he thong (MSYS2)...
g++ -std=c++17 -O2 *.cpp -o quanlycuahang.exe -lsfml-graphics -lsfml-window -lsfml-system
if not errorlevel 1 goto :THANH_CONG

echo.
echo [LOI] Bien dich that bai!
echo  - Neu ban dung MSYS2, hay mo "MSYS2 UCRT64" va chay:
echo      pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-sfml
echo    roi chay lai file build_win.bat nay.
pause
exit /b 1

:THANH_CONG
echo [2/2] Bien dich thanh cong: quanlycuahang.exe
if /I "%~1"=="no-run" exit /b 0
echo Dang khoi dong chuong trinh...
start "" "quanlycuahang.exe"
