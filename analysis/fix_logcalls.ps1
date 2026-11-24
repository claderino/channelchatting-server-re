# Convert wide-log macro calls with narrow string literals to the Log*A variants.
$ErrorActionPreference = "Stop"
$files = @(
    "C:\serverside_re\channelchatting\ChannelChattingServer\src\chat\ChatServer.cpp",
    "C:\serverside_re\channelchatting\ChannelChattingServer\src\servers\Servers.cpp",
    "C:\serverside_re\channelchatting\ChannelChattingServer\src\framework\ServerFramework.cpp",
    "C:\serverside_re\channelchatting\ChannelChattingServer\src\aux\AuxClients.cpp"
)
foreach ($f in $files) {
    $c = [System.IO.File]::ReadAllText($f)
    $c = [regex]::Replace($c, 'Log(Info|Notice|Error|Warning|Debug|Trace)\("', 'Log${1}A("')
    [System.IO.File]::WriteAllText($f, $c, (New-Object System.Text.UTF8Encoding($false)))
    "converted $f"
}
