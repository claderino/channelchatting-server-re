# Full end-to-end check: build, start server, run smoketest against port 10241, probe all ports, stop.
$ErrorActionPreference = "Stop"
$an = "C:\serverside_re\channelchatting\analysis"
$proj = "C:\serverside_re\channelchatting\ChannelChattingServer"

cmd /c "$proj\build.bat" | Select-String -Pattern "BUILD OK|BUILD FAILED|error" | Select-Object -First 5

# build the smoketest client directly with full include paths (single line: PS backtick continuation is unreliable here)
$msvc = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207"
$wininc = "C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0"
$winlib = "C:\Program Files (x86)\Windows Kits\10\Lib\10.0.26100.0"
$clArgs = @("$an\smoketest.cpp", "/Fe:$an\objs\smoketest.exe", "/nologo", "/EHsc", "/std:c++17", "/O2", "/I$msvc\include", "/I$wininc\ucrt", "/I$wininc\um", "/I$wininc\shared", "/link", "/LIBPATH:$msvc\lib\x64", "/LIBPATH:$winlib\ucrt\x64", "/LIBPATH:$winlib\um\x64", "ws2_32.lib")
& "$msvc\bin\Hostx64\x64\cl.exe" @clArgs 2>&1 | Select-String -Pattern "error" | Select-Object -First 5

$dir = "$proj\build"
$p = Start-Process -FilePath "$dir\ChannelChattingServer.exe" -WorkingDirectory $dir -PassThru
$up = $false
for ($i = 0; $i -lt 12; $i++) { Start-Sleep -Milliseconds 250; $p.Refresh(); if (-not $p.HasExited) { $up = $true; break } }
if (-not $up) { "server EXITED code=$($p.ExitCode)"; exit 1 }
"server RUNNING pid=$($p.Id)"
foreach ($port in @(10241, 10254, 20241, 10255, 10261)) {
    $c = New-Object System.Net.Sockets.TcpClient
    try { $c.Connect("127.0.0.1", $port); "  port $port : LISTENING"; $c.Close() } catch { "  port $port : closed" }
}
"--- smoketest (C2S_VERSION_INFO -> expect S2C 0x4031) ---"
& "$an\objs\smoketest.exe" 10241
Stop-Process -Id $p.Id -Force
"stopped"
