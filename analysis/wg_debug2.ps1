$an = "C:\serverside_re\channelchatting\analysis"
$proj = "C:\serverside_re\channelchatting\ChannelChattingServer"
$wg = Start-Process -FilePath "$an\objs\fakewg.exe" -PassThru -RedirectStandardOutput "$an\fakewg.out" -RedirectStandardError "$an\fakewg.err"
Start-Sleep -Seconds 1
"--- fakewg out ---"; Get-Content "$an\fakewg.out" -ErrorAction SilentlyContinue
"--- port 16601 ---"; netstat -ano 2>$null | findstr "16601" | Select-Object -First 3
$tdir = "$proj\build-test"
$srv = Start-Process -FilePath "$tdir\ChannelChattingServer.exe" -WorkingDirectory $tdir -PassThru
Start-Sleep -Seconds 6
"--- fakewg out after server ---"; Get-Content "$an\fakewg.out" -ErrorAction SilentlyContinue | Select-Object -Last 20
"--- server webgate lines ---"
Get-Content "$tdir\log\ChannelChattingServer.log" | Select-Object -Last 300 | Select-String -Pattern "WebGate" | Select-Object -Last 6
Stop-Process -Id $srv.Id, $wg.Id -Force -ErrorAction SilentlyContinue
