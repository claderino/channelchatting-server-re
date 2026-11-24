# wg_debug3.ps1 — patch build config WEB_GATE port to 16601, run server from build/, fakewg, observe
$an = "C:\serverside_re\channelchatting\analysis"
$proj = "C:\serverside_re\channelchatting\ChannelChattingServer"
$cfg = "$proj\build\ChannelChattingServer.xml"
$orig = Get-Content $cfg -Raw
try {
    $patched = $orig -replace 'PORT="6601"', 'PORT="16601"'
    Set-Content -Path $cfg -Value $patched -NoNewline

    $wg = Start-Process -FilePath "$an\objs\fakewg.exe" -PassThru -RedirectStandardOutput "$an\fakewg.out"
    Start-Sleep -Milliseconds 800
    $srv = Start-Process -FilePath "$proj\build\ChannelChattingServer.exe" -WorkingDirectory "$proj\build" -PassThru
    Start-Sleep -Seconds 8
    "--- fakewg ---"; Get-Content "$an\fakewg.out" -ErrorAction SilentlyContinue | Select-Object -Last 25
    "--- server webgate ---"
    Get-Content "$proj\build\log\ChannelChattingServer.log" | Select-Object -Last 400 | Select-String -Pattern "WebGate|WGCONN" | Select-String -Pattern "tick" -NotMatch | Select-Object -Last 8
    Stop-Process -Id $srv.Id, $wg.Id -Force -ErrorAction SilentlyContinue
} finally {
    Set-Content -Path $cfg -Value $orig -NoNewline
}
