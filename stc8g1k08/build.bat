REM ============================================
REM 如果你的 Keil C51 不在 D:\STC\Keil_C51，
REM 请修改下面 KEIL_C51 这一行的路径再运行。
REM ============================================
@echo off
chcp 936 >nul
rem ===========================================================================
rem  STC8G1K08 + WS2812B 灯带工程 -- 一键编译 (不打开 Keil 图形界面)
rem  产物: .\list\WS2812.hex   (烧录用这个文件)
rem ===========================================================================
setlocal
set "KEIL_C51=D:\STC\Keil_C51"

if not exist "%KEIL_C51%\UV4\UV4.exe" (
  echo [错误] 找不到 Keil C51: %KEIL_C51%\UV4\UV4.exe
  pause
  exit /b 1
)

echo 正在编译 WS2812 工程 ...
"%KEIL_C51%\UV4\UV4.exe" -b "%~dp0WS2812.uvproj" -o "%~dp0build.log"

echo.
echo ---------------- 编译日志 ----------------
type "%~dp0build.log"
echo ----------------------------------------
echo.

if exist "%~dp0list\WS2812.hex" (
  echo [成功] 已生成: %~dp0list\WS2812.hex
) else (
  echo [失败] 没有生成 hex, 请看上面的日志
)
pause
