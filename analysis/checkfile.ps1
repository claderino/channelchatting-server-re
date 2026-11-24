$files = [System.IO.Directory]::GetFiles("C:\serverside_re\channelchatting\ChannelChattingServer\src\aux")
foreach ($f in $files) {
    $name = [System.IO.Path]::GetFileName($f)
    $hex = [System.BitConverter]::ToString([System.Text.Encoding]::UTF8.GetBytes($name))
    Write-Output "$hex  $f"
}
# try reading the file directly
try {
    $b = [System.IO.File]::ReadAllBytes("C:\serverside_re\channelchatting\ChannelChattingServer\src\aux\AuxClients.cpp")
    Write-Output "read OK: $($b.Length) bytes"
} catch { Write-Output "read FAILED: $($_.Exception.Message)" }
