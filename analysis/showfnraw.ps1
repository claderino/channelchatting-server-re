# Print one function of the symbolized disassembly with raw bytes kept, so calls
# and lea targets on continuation lines can be resolved manually.
# Usage: showfnraw.ps1 <regex> [maxLines]
$ErrorActionPreference = "Stop"
$pat = [string]$args[0]
$max = if ($args.Count -gt 1) { [int]$args[1] } else { 900 }
$f = "C:\serverside_re\channelchatting\analysis\disasm_readable.txt"
$m = Select-String -Path $f -Pattern $pat | Where-Object { $_.Line -notmatch "^\s+[0-9A-F]{16}:" } | Select-Object -First 1
if (-not $m) { "no match: $pat"; exit 1 }
$ln = $m.LineNumber
"=== disasm line $ln : $($m.Line.Trim())"
$n = 0
Get-Content $f | Select-Object -Skip $ln -First $max | ForEach-Object {
    $l = $_
    if ($l -match "^\s*([0-9A-F]{16}):\s*((?:[0-9A-F]{2} )+)\s*(.*)$") {
        $addr = [Convert]::ToInt64($Matches[1], 16) - 0x140000000
        "{0:x6}: [{1}] {2}" -f $addr, $Matches[2].Trim(), $Matches[3]
        $n++
    }
    elseif ($l -match "^\s{20,}[0-9A-F]{2}\s*$") {
        "        ^ cont: $($l.Trim())"
    }
    elseif ($l.Length -gt 0 -and -not [char]::IsWhiteSpace($l[0])) { "<< next label: $l"; break }
}
"($n instructions)"
