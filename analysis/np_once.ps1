$proj = "C:\serverside_re\channelchatting\ChannelChattingServer"
$an = "C:\serverside_re\channelchatting\analysis"
$srv = Start-Process -FilePath "$proj\build\ChannelChattingServer.exe" -WorkingDirectory "$proj\build" -PassThru
Start-Sleep -Seconds 2
netstat -ano 2>$null | findstr ":10241 " | Select-Object -First 2
& "$an\objs\np_test.exe"
"exit=$LASTEXITCODE"
Stop-Process -Id $srv.Id -Force -ErrorAction SilentlyContinue
