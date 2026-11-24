# Build and run the READ-side packet differential test against the original binary.
# Usage: run_readtest.ps1 [-Trials N]
$ErrorActionPreference = "Stop"
$trials = 300
for ($i = 0; $i -lt $args.Count; $i++) { if ([string]$args[$i] -eq "-Trials") { $i++; $trials = [int]$args[$i] } }
$an = "C:\serverside_re\channelchatting\analysis"
& "C:\Program Files\Python311\python.exe" "$an\gen_packets2.py" | Out-Null
& "C:\Program Files\Python311\python.exe" "$an\gen_readdifftest.py"

# rva of the original CRT heap initialiser and heap handle, from the link map
function RvaOf([string]$symbol) {
    $row = Select-String -Path "$an\ChannelChattingServer.map" -Pattern ("^\s+[0-9a-f]{4}:[0-9a-f]{8}\s+" + [regex]::Escape($symbol) + "\s+([0-9a-f]{16})") | Select-Object -First 1
    if (-not $row) { throw "symbol $symbol not found in map" }
    return ('{0:x}' -f ([Convert]::ToInt64($row.Matches[0].Groups[1].Value, 16) - 0x140000000))
}
$rvaHeapInit = RvaOf "_heap_init"
$rvaCrtheap  = RvaOf "_crtheap"

$out = powershell -NoProfile -ExecutionPolicy Bypass -File "$an\compile_check.ps1" -Link -OutDir "$an\difftest\objr" "$an\difftest\readtest_main.cpp" "C:\serverside_re\channelchatting\ChannelChattingServer\src\protocol\Packets.cpp" 2>&1 |
    ForEach-Object { "$_".Replace("C:\serverside_re\channelchatting\", "") }
$diag = @($out | Where-Object { $_ -match "error|warning" })
if ($LASTEXITCODE -ne 0 -or $diag.Count -gt 0) { "BUILD FAILED (cl exit $LASTEXITCODE)"; $diag | Select-Object -First 20; exit 1 }
& "$an\difftest\objr\test.exe" "$an\ChannelChattingServer.exe" $trials $rvaHeapInit $rvaCrtheap 2>&1 | ForEach-Object { "$_" }
exit $LASTEXITCODE
