# Print one function of the symbolized disassembly, compactly: no byte columns,
# addresses shown as rva in hex. Usage: showfn.ps1 <regex matching the function label line> [maxLines]
$ErrorActionPreference = "Stop"
$pat = [string]$args[0]
$max = if ($args.Count -gt 1) { [int]$args[1] } else { 900 }
$f = "C:\serverside_re\channelchatting\analysis\disasm_readable.txt"
$m = Select-String -Path $f -Pattern $pat | Where-Object { $_.Line -notmatch "^\s+[0-9A-F]{16}:" } | Select-Object -First 1
if (-not $m) { "no function label matches: $pat"; exit 1 }
$ln = $m.LineNumber
"=== disasm line $ln : $($m.Line.Trim())"
$lines = Get-Content $f | Select-Object -Skip $ln -First $max
$n = 0
foreach ($l in $lines) {
    if ($l -match "^\s*([0-9A-F]{16}):\s*((?:[0-9A-F]{2} )+)\s*(.*)$") {
        $addr = [Convert]::ToInt64($Matches[1], 16) - 0x140000000
        $ins = $Matches[3]
        if ($ins -eq "int         3" -or $ins -match "^int\s+3$") { continue }
        $ins = $ins -replace "0000000140([0-9A-F]{8})h?", { "0x" + ($args[0].Groups[1].Value.TrimStart("0").ToLower()) }
        $ins = $ins -replace "class |struct |__ptr64|__cdecl|const ", ""
        "{0:x6}: {1}" -f $addr, $ins
        $n++
    }
    elseif ($l.Length -gt 0 -and -not [char]::IsWhiteSpace($l[0])) { break }   # next label starts at column 0
}
"(instructions printed: $n)"
