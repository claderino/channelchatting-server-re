REM ============================================================================
REM build.bat — build the reconstructed ChannelChattingServer with MSVC.
REM Output: build\ChannelChattingServer.exe
REM ============================================================================
setlocal EnableDelayedExpansion
set "MSVC=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207"
set "WININC=C:\Program Files (x86)\Windows Kits\10\Include"
for /f "delims=" %%v in ('dir /b /ad "%WININC%\10.0.*" /o-n') do if not defined SDKVER set "SDKVER=%%v"
set "UCRT=%WININC%\%SDKVER%\ucrt"
set "UM=%WININC%\%SDKVER%\um"
set "SHARED=%WININC%\%SDKVER%\shared"
set "WINLIB=C:\Program Files (x86)\Windows Kits\10\Lib\%SDKVER%"
set "SRC=%~dp0src"
set "OUT=%~dp0build"
if not exist "%OUT%" mkdir "%OUT%"

REM collect every .cpp under src (except the empty size probe)
set "CPPFILES="
for /r "%SRC%" %%f in (*.cpp) do (
  if /i not "%%~nxf"=="_size_probe.cpp" set "CPPFILES=!CPPFILES! "%%f""
)

"%MSVC%\bin\Hostx64\x64\cl.exe" /nologo /EHsc /std:c++17 /O2 /W3 /utf-8 /D_CRT_SECURE_NO_WARNINGS ^
  /I"%MSVC%\include" /I"%UCRT%" /I"%UM%" /I"%SHARED%" /I"%SRC%" ^
  %CPPFILES% ^
  /Fe:"%OUT%\ChannelChattingServer.exe" ^
  /link /LIBPATH:"%MSVC%\lib\x64" /LIBPATH:"%WINLIB%\ucrt\x64" /LIBPATH:"%WINLIB%\um\x64" ^
  ws2_32.lib winhttp.lib wininet.lib advapi32.lib version.lib user32.lib
if errorlevel 1 ( echo BUILD FAILED & exit /b 1 )
if not exist "%OUT%\ChannelChattingServer.xml" copy /y "%~dp0config\ChannelChattingServer.xml" "%OUT%\" >nul
echo BUILD OK: %OUT%\ChannelChattingServer.exe
