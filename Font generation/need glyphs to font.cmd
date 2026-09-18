@REM 32-126,1040-1103,1105 обычный набор русских, англ. и других часто используемых символов
@echo OFF
chcp 1251
cd /d %~dp0

set "cheader=../include/myfont.h"
set "includeU8G2_str=#include ^<U8g2lib.h%^>"

for /f "delims=" %%i in ('python "get font glyphs.py" "need glyphs RU NORMAL.txt" 1') do set pyres=%%i
echo %includeU8G2_str% > %cheader%
bdfconv.exe -m "%pyres%" -f 1 -n u8g2_6x13_custom_cyrillic_minimal -o myfont.h 6x13.bdf
type myfont.h >> %cheader%

for /f "delims=" %%i in ('python "get font glyphs.py" "need glyphs EN SMALL.txt" 1') do set pyres=%%i
bdfconv.exe -m "%pyres%" -f 1 -n u8g2_micro_custom_minimal -o myfont.h micro.bdf
type myfont.h >> %cheader%
del myfont.h