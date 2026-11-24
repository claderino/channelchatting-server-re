$p = "C:\serverside_re\channelchatting\ChannelChattingServer\build\ChannelChattingServer.exe"
$b = [System.IO.File]::ReadAllBytes($p)
foreach ($s in @("WGCONN", "WGTHRD", "failed to connect NP WebGate", "is connected")) {
    $needle = [System.Text.Encoding]::ASCII.GetBytes($s)
    $found = $false
    for ($i = 0; $i + $needle.Length -le $b.Length; $i++) {
        $m = $true
        for ($j = 0; $j -lt $needle.Length; $j++) { if ($b[$i+$j] -ne $needle[$j]) { $m = $false; break } }
        if ($m) { $found = $true; break }
    }
    Write-Output "$s : $found"
}
