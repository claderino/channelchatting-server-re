# manual webgate debug: build fakewg, start server (test config, port 16601), run fakewg, watch
$an = "C:\serverside_re\channelchatting\analysis"
$proj = "C:\serverside_re\channelchatting\ChannelChattingServer"
$msvc = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207"
$wininc = "C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0"
$winlib = "C:\Program Files (x86)\Windows Kits\10\Lib\10.0.26100.0"
& "$msvc\bin\Hostx64\x64\cl.exe" "$an\fakewg.cpp" /Fe:$an\objs\fakewg.exe /nologo /EHsc /std:c++17 /O2 /I"$msvc\include" /I"$wininc\ucrt" /I"$wininc\um" /I"$wininc\shared" /link "/LIBPATH:$msvc\lib\x64" "/LIBPATH:$winlib\ucrt\x64" "/LIBPATH:$winlib\um\x64" ws2_32.lib 2>&1 | Select-String -Pattern "error" | Select-Object -First 3

$tdir = "$proj\build-test"
if (-not (Test-Path "$tdir\log")) { New-Item -ItemType Directory -Path "$tdir\log" -Force | Out-Null }
Copy-Item "$proj\build\ChannelChattingServer.exe" "$tdir\ChannelChattingServer.exe" -Force
$xml = Get-Content "$proj\build\ChannelChattingServer.xml" -Raw
$xml = $xml -replace 'PORT="6601"', 'PORT="16601"'
Set-Content -Path "$tdir\ChannelChattingServer.xml" -Value $xml -NoNewline

$wg = Start-Process -FilePath "$an\objs\fakewg.exe" -PassThru
Start-Sleep -Milliseconds 500
$srv = Start-Process -FilePath "$tdir\ChannelChattingServer.exe" -WorkingDirectory $tdir -PassThru
Start-Sleep -Seconds 8
"--- server webgate lines ---"
Get-Content "$tdir\log\ChannelChattingServer.log" | Select-Object -Last 300 | Select-String -Pattern "WebGate" | Select-Object -Last 8
Stop-Process -Id $srv.Id, $wg.Id -Force -ErrorAction SilentlyContinue
