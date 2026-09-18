@echo off
echo В файлах .cpp:
<nul set /p text="- количество непустых строк: "
findstr /D:"src;include" "." "*.cpp" | find /c /v ""
echo В файлах .h:
<nul set /p text="- количество непустых строк: "
findstr /D:"src;include" "." "*.h" | find /c /v ""
pause
exit