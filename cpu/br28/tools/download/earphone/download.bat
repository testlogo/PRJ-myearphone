@echo off

cd %~dp0






copy ..\..\anc_coeff.bin .
copy ..\..\anc_gains.bin .
copy ..\..\br28loader.bin .
copy ..\..\ota.bin .
if not %KEY_FILE_PATH%A==A set KEY_FILE=-key %KEY_FILE_PATH%

if %PROJ_DOWNLOAD_PATH%A==A set PROJ_DOWNLOAD_PATH=..\..\..\..\..\..\output
copy %PROJ_DOWNLOAD_PATH%\*.bin .	
if exist %PROJ_DOWNLOAD_PATH%\tone_en.cfg copy %PROJ_DOWNLOAD_PATH%\tone_en.cfg .	
if exist %PROJ_DOWNLOAD_PATH%\tone_zh.cfg copy %PROJ_DOWNLOAD_PATH%\tone_zh.cfg .
if exist sdk_config.h del sdk_config.h
if exist sdk_config.c del sdk_config.c

if %TONE_EN_ENABLE%A==1A (
    if not exist tone_en.cfg copy ..\..\tone.cfg tone_en.cfg
    set TONE_FILES=tone_en.cfg
)
if %TONE_ZH_ENABLE%A==1A (
    set TONE_FILES=%TONE_FILES% tone_zh.cfg
)

if %FORMAT_VM_ENABLE%A==1A set FORMAT=-format vm
if %FORMAT_ALL_ENABLE%A==1A set FORMAT=-format all

if not %RCSP_EN%A==A (
   ..\..\json_to_res.exe ..\..\json.txt
    set CONFIG_DATA=config.dat
)

@REM @echo on
@REM set TIMEOUT_SECONDS=12

@REM :: 1. 组合烧录参数 (注意：变量名用双引号包裹防止空格失效)
@REM set "MY_ARGS=../../isd_config.ini -tonorflash -dev br28 -boot 0x120000 -div8 -wait 300 -uboot ../../uboot.boot -app ../../app.bin -tone %TONE_FILES% -res ALIGN_DIR cfg_tool.bin ../../p11_code.bin stream.bin %CONFIG_DATA% %KEY_FILE% -uboot_compress %FORMAT% -output-fw jl_isd.fw -output-ufw update.ufw"

@REM :: 2. 调用 PowerShell 执行并监控超时
@REM PowerShell -Command "$p = Start-Process -FilePath '../../isd_download.exe' -ArgumentList ' %MY_ARGS% ' -PassThru -NoNewWindow; try { $p | Wait-Process -Timeout %TIMEOUT_SECONDS% -ErrorAction Stop } catch { Stop-Process -Id $p.Id -Force; Write-Host 'isd_download.exe timeout, killed!' -ForegroundColor Red; exit 1 }"
@REM if %ERRORLEVEL% neq 0 (
@REM     echo Download failed or timed out.
@REM     exit /b 1
@REM )
@REM @echo off
@echo off
set TIMEOUT_SECONDS=12

:: 1. 组合烧录参数
set "MY_ARGS=../../isd_config.ini -tonorflash -dev br28 -boot 0x120000 -div8 -wait 300 -uboot ../../uboot.boot -app ../../app.bin -tone %TONE_FILES% -res ALIGN_DIR cfg_tool.bin ../../p11_code.bin stream.bin %CONFIG_DATA% %KEY_FILE% -uboot_compress %FORMAT% -output-fw jl_isd.fw -output-ufw update.ufw"

:: 2. 核心：用双引号包裹整个 PowerShell 指令，并将内部引号转义
PowerShell -Command "& { $p = Start-Process -FilePath '../../isd_download.exe' -ArgumentList ' %MY_ARGS% ' -PassThru -NoNewWindow -RedirectStandardOutput 'stdout.tmp'; try { $p | Wait-Process -Timeout %TIMEOUT_SECONDS% -ErrorAction Stop; $out = Get-Content 'stdout.tmp' -Raw; Remove-Item 'stdout.tmp' -ErrorAction SilentlyContinue; Write-Host $out; if ($out -match 'deviceOffline') { exit 1 } exit $p.ExitCode } catch { Stop-Process -Id $p.Id -Force; Remove-Item 'stdout.tmp' -ErrorAction SilentlyContinue; exit 1 } }"

:: 3. 暂存下载状态
set DOWNLOAD_RESULT=%ERRORLEVEL%

:: ============================================================
:: 4. 统一清理阶段 (必经之路)
:: ============================================================
:: 清理生成的临时资源文件
if exist *.mp3 del *.mp3 
if exist *.PIX del *.PIX
if exist *.TAB del *.TAB
if exist *.res del *.res
if exist *.sty del *.sty

:: 将生成的固件拷贝到输出目录
copy update.ufw %PROJ_DOWNLOAD_PATH%\update.ufw
copy jl_isd.bin %PROJ_DOWNLOAD_PATH%\jl_isd.bin
copy jl_isd.fw %PROJ_DOWNLOAD_PATH%\jl_isd.fw

if %UPDATE_COMPRESS_ENABLE%A==1A (
    ..\..\isd_download.exe -make-upgrade-bin -ufw update.ufw -output db_update.bin
    ..\..\ufw_maker.exe -chip AC710N -enc -res db_update.bin -output update-com.ufw
    copy update-com.ufw %PROJ_DOWNLOAD_PATH%\update-com.ufw
)

@rem 烧录指令说明
@rem -format vm         //擦除 VM 区域
@rem -format cfg        //擦除 BT CFG 区域
@rem -format 0x3f0-2    //表示从第 0x3f0 个 sector 开始擦除 2 个 sector(第一个参数为16进制或10进制均可，第二个参数必须是10进制)
:: 延时
ping /n 2 127.1>null
IF EXIST null del null

:: ============================================================
:: 5. 最终判定：拦截或放行 reboot
:: ============================================================
if %DOWNLOAD_RESULT% neq 0 (
    echo [ABORT] Download failed or device offline. Reboot task blocked.
    exit /b 1
)

echo [SUCCESS] Download finished. Starting reboot...
exit /b 0