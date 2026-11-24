# manual run: build client, start server, run client, stop server
$an = "C:\serverside_re\channelchatting\analysis"
$proj = "C:\serverside_re\channelchatting\ChannelChattingServer"
cmd /c "$proj\build.bat" | Select-String -Pattern "BUILD OK|BUILD FAILED|error" | Select-Object -First 3
$msvc = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207"
$wininc = "C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0"
$winlib = "C:\Program Files (x86)\Windows Kits\10\Lib\10.0.26100.0"
$clArgs = @("$an\e2e_full.cpp", "$proj\src\protocol\TwoFish.cpp", "/Fe:$an\objs\e2e_full.exe", "/nologo", "/EHsc", "/std:c++17", "/O2", "/I$msvc\include", "/I$wininc\ucrt", "/I$wininc\um", "/I$wininc\shared", "/I$an", "/link", "/LIBPATH:$msvc\lib\x64", "/LIBPATH:$winlib\ucrt\x64", "/LIBPATH:$winlib\um\x64", "ws2_32.lib")
& "$msvc\bin\Hostx64\x64\cl.exe" @clArgs 2>&1 | Select-String -Pattern "error" | Select-Object -First 5
$dir = "$proj\build"
$p = Start-Process -FilePath "$dir\ChannelChattingServer.exe" -WorkingDirectory $dir -PassThru
Start-Sleep -Milliseconds 800
& "$an\objs\e2e_full.exe"
"e2e exit: $LASTEXITCODE"
Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
