$dump = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207\bin\Hostx64\x64\dumpbin.exe"
Write-Output "=== ORIGINAL imports ==="
& $dump /imports "D:\service\ChannelChattingServer\ChannelChattingServer.exe" 2>$null | Select-String "\.dll" | Select-Object -Unique
Write-Output "=== ORIGINAL sections ==="
& $dump /headers "D:\service\ChannelChattingServer\ChannelChattingServer.exe" 2>$null | Select-String -Pattern "\.text|\.rdata|\.data|\.rsrc|\.pdata|Size of" | Select-Object -First 10
Write-Output "=== OURS sections ==="
& $dump /headers "C:\serverside_re\channelchatting\ChannelChattingServer\build\ChannelChattingServer.exe" 2>$null | Select-String -Pattern "\.text|\.rdata|\.data|\.rsrc|\.pdata|Size of" | Select-Object -First 10
