# Build and run the packet differential test.
# Usage: run_difftest.ps1 [-Trials N] [-Quiet]
$ErrorActionPreference = "Stop"
$trials = 300; $quiet = $false
for ($i = 0; $i -lt $args.Count; $i++) {
    if ([string]$args[$i] -eq "-Trials") { $i++; $trials = [int]$args[$i] }
    if ([string]$args[$i] -eq "-Quiet") { $quiet = $true }
}
$an = "C:\serverside_re\channelchatting\analysis"
& "C:\Program Files\Python311\python.exe" "$an\gen_packets2.py" | Out-Null
& "C:\Program Files\Python311\python.exe" "$an\gen_difftest.py" | Select-Object -First 1
$out = powershell -NoProfile -ExecutionPolicy Bypass -File "$an\compile_check.ps1" -Link -OutDir "$an\difftest\obj" "$an\difftest\difftest_main.cpp" "C:\serverside_re\channelchatting\ChannelChattingServer\src\protocol\Packets.cpp" 2>&1 |
    ForEach-Object { "$_".Replace("C:\serverside_re\channelchatting\", "") }
$diag = @($out | Where-Object { $_ -match "error|warning" })
if ($LASTEXITCODE -ne 0 -or $diag.Count -gt 0) { "BUILD FAILED (cl exit $LASTEXITCODE)"; $diag | Select-Object -First 20; exit 1 }
$lines = & "$an\difftest\obj\test.exe" "$an\ChannelChattingServer.exe" $trials 2>&1 | ForEach-Object { "$_" }
$code = $LASTEXITCODE
if ($quiet) { $lines | Where-Object { $_ -match "FAIL|first failure|               |classes," -and $_ -notmatch " ok " } } else { $lines }
exit $code
