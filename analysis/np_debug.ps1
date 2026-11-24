# np_debug.ps1 — fakewg + server (patched port) + np_test
$an = "C:\serverside_re\channelchatting\analysis"
$proj = "C:\serverside_re\channelchatting\ChannelChattingServer"
$msvc = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207"
$wininc = "C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0"
$winlib = "C:\Program Files (x86)\Windows Kits\10\Lib\10.0.26100.0"
& "$msvc\bin\Hostx64\x64\cl.exe" "$an\np_test.cpp" /Fe:$an\objs\np_test.exe /nologo /EHsc /std:c++17 /O2 /I"$msvc\include" /I"$wininc\ucrt" /I"$wininc\um" /I"$wininc\shared" /link "/LIBPATH:$msvc\lib\x64" "/LIBPATH:$winlib\ucrt\x64" "/LIBPATH:$winlib\um\x64" ws2_32.lib 2>&1 | Select-String -Pattern "error" | Select-Object -First 3

$cfg = "$proj\build\ChannelChattingServer.xml"
$orig = Get-Content $cfg -Raw
try {
    Set-Content -Path $cfg -Value ($orig -replace 'PORT="6601"', 'PORT="16601"') -NoNewline
    $wg = Start-Process -FilePath "$an\objs\fakewg.exe" -PassThru -RedirectStandardOutput "$an\fakewg.out"
    Start-Sleep -Milliseconds 800
    $srv = Start-Process -FilePath "$proj\build\ChannelChattingServer.exe" -WorkingDirectory "$proj\build" -PassThru
    Start-Sleep -Seconds 3
    & "$an\objs\np_test.exe"
    "np_test exit: $LASTEXITCODE"
    Start-Sleep -Seconds 1
    "--- fakewg ---"; Get-Content "$an\fakewg.out" -ErrorAction SilentlyContinue | Select-String -Pattern "LINE|BODY|REPLY|connected|gone" | Select-Object -Last 12
    "--- server NP/webgate lines ---"
    Get-Content "$proj\build\log\ChannelChattingServer.log" | Select-Object -Last 400 | Select-String -Pattern "NP_LOGIN|LoginToken|AUTH|LOGIN_RESULT|WebGate|connected" | Select-String -Pattern "tick" -NotMatch | Select-Object -Last 8
    "--- server alive? ---"; Get-Process -Id $srv.Id -ErrorAction SilentlyContinue | Select-Object Id, ProcessName
    Stop-Process -Id $srv.Id, $wg.Id -Force -ErrorAction SilentlyContinue
} finally {
    Set-Content -Path $cfg -Value $orig -NoNewline
}
