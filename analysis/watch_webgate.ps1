$dir = "C:\serverside_re\channelchatting\ChannelChattingServer\build"
$p = Start-Process -FilePath "$dir\ChannelChattingServer.exe" -WorkingDirectory $dir -PassThru
Start-Sleep -Seconds 6
Get-Content "$dir\log\ChannelChattingServer.log" | Select-Object -Last 400 | Select-String -Pattern "WebGate" | Select-Object -Last 6
Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
"stopped"
