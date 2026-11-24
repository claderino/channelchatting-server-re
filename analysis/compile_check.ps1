# Compile-check helper for the reconstruction (not the project build script).
# Usage: compile_check.ps1 [-Link] [-OutDir <dir>] <source files...> [/D<define> ...]
$ErrorActionPreference = "Stop"
$link = $false
$outDir = "C:\serverside_re\channelchatting\analysis\obj"
$sources = @(); $defines = @()
for ($i = 0; $i -lt $args.Count; $i++) {
    $a = [string]$args[$i]
    if ($a -eq "-Link") { $link = $true }
    elseif ($a -eq "-OutDir") { $i++; $outDir = [string]$args[$i] }
    elseif ($a.StartsWith("/D")) { $defines += $a }
    else { $sources += $a }
}
$msvc = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207"
$wininc = "C:\Program Files (x86)\Windows Kits\10\Include"
$ucrt = (Get-ChildItem "$wininc\10.0.*\ucrt" | Select-Object -First 1).FullName
$um = (Get-ChildItem "$wininc\10.0.*\um" | Select-Object -First 1).FullName
$shared = (Get-ChildItem "$wininc\10.0.*\shared" | Select-Object -First 1).FullName
$winlib = "C:\Program Files (x86)\Windows Kits\10\Lib"
$ucrtlib = (Get-ChildItem "$winlib\10.0.*\ucrt\x64" | Select-Object -First 1).FullName
$umlib = (Get-ChildItem "$winlib\10.0.*\um\x64" | Select-Object -First 1).FullName
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
Get-ChildItem $outDir -Filter *.obj -ErrorAction SilentlyContinue | Remove-Item -Force
$cl = "$msvc\bin\Hostx64\x64\cl.exe"
$common = @("/nologo", "/EHsc", "/std:c++17", "/W3", "/Zc:wchar_t", "/utf-8", "/Fo$outDir\") + $defines + @(
    "/I$msvc\include", "/I$ucrt", "/I$um", "/I$shared", "/IC:\serverside_re\channelchatting\ChannelChattingServer\src")
if ($link) {
    & $cl @common @sources "/Fe$outDir\test.exe" /link "/LIBPATH:$msvc\lib\x64" "/LIBPATH:$ucrtlib" "/LIBPATH:$umlib"
} else {
    & $cl @common /c @sources
}
exit $LASTEXITCODE
