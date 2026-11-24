# wg_real.ps1 — boot our server with the SHIPPED config (WEB_GATE 127.0.0.1:6601, the real WebGate)
$proj = "C:\serverside_re\channelchatting\ChannelChattingServer"
$srv = Start-Process -FilePath "$proj\build\ChannelChattingServer.exe" -WorkingDirectory "$proj\build" -PassThru
Start-Sleep -Seconds 6
"--- our server's webgate lines (real 6601) ---"
Get-Content "$proj\build\log\ChannelChattingServer.log" | Select-Object -Last 400 | Select-String -Pattern "WebGate" | Select-String -Pattern "tick" -NotMatch | Select-Object -Last 6
"--- TCP state on 6601 ---"
netstat -ano 2>$null | findstr "6601" | Select-Object -First 5
Stop-Process -Id $srv.Id -Force -ErrorAction SilentlyContinue
"stopped"
