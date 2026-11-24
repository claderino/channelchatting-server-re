# Full e2e: build server, build e2e client, start server, run client, show log tail, stop.
$ErrorActionPreference = "Continue"
$an = "C:\serverside_re\channelchatting\analysis"
$proj = "C:\serverside_re\channelchatting\ChannelChattingServer"
$msvc = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207"
$wininc = "C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0"
$winlib = "C:\Program Files (x86)\Windows Kits\10\Lib\10.0.26100.0"

cmd /c "$proj\build.bat" | Select-String -Pattern "BUILD OK|BUILD FAILED|error" | Select-Object -First 5

$clArgs = @("$an\e2e_full.cpp", "$proj\src\protocol\TwoFish.cpp", "/Fe:$an\objs\e2e_full.exe",
  "/nologo", "/EHsc", "/std:c++17", "/O2",
  "/I$msvc\include", "/I$wininc\ucrt", "/I$wininc\um", "/I$wininc\shared", "/I$an",
  "/link", "/LIBPATH:$msvc\lib\x64", "/LIBPATH:$winlib\ucrt\x64", "/LIBPATH:$winlib\um\x64", "ws2_32.lib")
& "$msvc\bin\Hostx64\x64\cl.exe" @clArgs 2>&1 | Tee-Object -FilePath "$an\e2e_client_build.txt" | Select-String -Pattern "error" | Select-Object -First 8
if (Select-String -Path "$an\e2e_client_build.txt" -Pattern "error" -Quiet) { "E2E CLIENT BUILD FAILED"; exit 1 }
if (-not (Test-Path "$an\objs\e2e_full.exe")) { "E2E CLIENT BUILD FAILED"; exit 1 }

$dir = "$proj\build"
$p = Start-Process -FilePath "$dir\ChannelChattingServer.exe" -WorkingDirectory $dir -PassThru
$up = $false
for ($i = 0; $i -lt 16; $i++) { Start-Sleep -Milliseconds 250; $p.Refresh(); if (-not $p.HasExited) { $up = $true; break } }
if (-not $up) { "server EXITED code=$($p.ExitCode)"; exit 1 }
"server RUNNING pid=$($p.Id)"
"--- e2e_full ---"
& "$an\objs\e2e_full.exe" | Tee-Object -FilePath "$an\e2e_last.txt"
"e2e exit: $LASTEXITCODE"
Start-Sleep -Milliseconds 300
"--- server log tail ---"
Get-Content "$dir\log\ChannelChattingServer.log" -Tail 25
Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
"stopped"
