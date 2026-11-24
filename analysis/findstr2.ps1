foreach ($p in @("C:\serverside_re\channelchatting\ChannelChattingServer\build\ChannelChattingServer.exe",
                  "C:\serverside_re\channelchatting\ChannelChattingServer\build-test\ChannelChattingServer.exe")) {
    $b = [System.IO.File]::ReadAllBytes($p)
    $needle = [System.Text.Encoding]::ASCII.GetBytes("WGCONN")
    $found = $false
    for ($i = 0; $i + $needle.Length -le $b.Length; $i++) {
        $m = $true
        for ($j = 0; $j -lt $needle.Length; $j++) { if ($b[$i+$j] -ne $needle[$j]) { $m = $false; break } }
        if ($m) { $found = $true; break }
    }
    Write-Output "$p : WGCONN=$found size=$($b.Length)"
}
