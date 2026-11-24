# np_real.ps1 — NP login against the REAL WebGate on 6601 (shipped config, untouched)
$an = "C:\serverside_re\channelchatting\analysis"
$proj = "C:\serverside_re\channelchatting\ChannelChattingServer"
$msvc = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207"
$wininc = "C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0"
$winlib = "C:\Program Files (x86)\Windows Kits\10\Lib\10.0.26100.0"
& "$msvc\bin\Hostx64\x64\cl.exe" "$an\np_test.cpp" /Fe:$an\objs\np_test.exe /nologo /EHsc /std:c++17 /O2 /I"$msvc\include" /I"$wininc\ucrt" /I"$wininc\um" /I"$wininc\shared" /link "/LIBPATH:$msvc\lib\x64" "/LIBPATH:$winlib\ucrt\x64" "/LIBPATH:$winlib\um\x64" ws2_32.lib 2>&1 | Select-String -Pattern "error" | Select-Object -First 3

$srv = Start-Process -FilePath "$proj\build\ChannelChattingServer.exe" -WorkingDirectory "$proj\build" -PassThru
# wait until 10241 is listening
$up = $false
for ($i = 0; $i -lt 40; $i++) {
    $c = New-Object System.Net.Sockets.TcpClient
    try { $c.Connect("127.0.0.1", 10241); $c.Close(); $up = $true; break } catch { Start-Sleep -Milliseconds 250 }
}
"server up=$up"
Start-Sleep -Seconds 2   # let the webgate client connect to the real WebGate first
& "$an\objs\np_test.exe"
"np_test exit: $LASTEXITCODE"
Start-Sleep -Seconds 1
"--- server NP/webgate lines ---"
Get-Content "$proj\build\log\ChannelChattingServer.log" | Select-Object -Last 500 | Select-String -Pattern "NP_LOGIN|LoginToken|AUTH|LOGIN_RESULT|WebGate" | Select-String -Pattern "tick" -NotMatch | Select-Object -Last 10
Stop-Process -Id $srv.Id -Force -ErrorAction SilentlyContinue
