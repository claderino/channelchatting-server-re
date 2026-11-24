# Start the reconstructed server, probe the five listener ports with raw TCP, then stop it.
$ErrorActionPreference = "Stop"
$dir = "C:\serverside_re\channelchatting\ChannelChattingServer\build"
$p = Start-Process -FilePath "$dir\ChannelChattingServer.exe" -WorkingDirectory $dir -PassThru
$up = $false
for ($i = 0; $i -lt 12; $i++) {
    Start-Sleep -Milliseconds 250
    $p.Refresh()
    if (-not $p.HasExited) { $up = $true; break }
}
if (-not $up) {
    "EXITED code=$($p.ExitCode)"
} else {
    "RUNNING pid=$($p.Id); probing listeners:"
    foreach ($port in @(10241, 10254, 20241, 10255, 10261)) {
        $c = New-Object System.Net.Sockets.TcpClient
        try { $c.Connect("127.0.0.1", $port); "  port $port : LISTENING"; $c.Close() }
        catch { "  port $port : closed" }
    }
    Stop-Process -Id $p.Id -Force
    "stopped"
}
