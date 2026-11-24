$dump = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207\bin\Hostx64\x64\dumpbin.exe"
Write-Output "=== OURS: dll imports ==="
& $dump /imports "C:\serverside_re\channelchatting\ChannelChattingServer\build\ChannelChattingServer.exe" 2>$null | Select-String "\.dll" | Select-Object -First 12
Write-Output "=== ORIGINAL: CRT imports (empty = static CRT) ==="
& $dump /imports "D:\service\ChannelChattingServer\ChannelChattingServer.exe" 2>$null | Select-String "msvcp|vcruntime|ucrtbase|api-ms" | Select-Object -First 6
Write-Output "=== ORIGINAL: all dll imports count ==="
(& $dump /imports "D:\service\ChannelChattingServer\ChannelChattingServer.exe" 2>$null | Select-String "\.dll" | Measure-Object).Count
Write-Output "=== OURS: all dll imports count ==="
(& $dump /imports "C:\serverside_re\channelchatting\ChannelChattingServer\build\ChannelChattingServer.exe" 2>$null | Select-String "\.dll" | Measure-Object).Count
