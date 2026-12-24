#Requires -Version 7
[CmdletBinding()]
param([Parameter(Mandatory)][string]$ZigPath,[Parameter(Mandatory)][string]$Edk2Path)
$ErrorActionPreference='Stop'
$src=Join-Path $PSScriptRoot 'src'
$out=Join-Path $PSScriptRoot 'build/tests'
[void][IO.Directory]::CreateDirectory($out)
function Invoke-HostCheck([string]$Test,[string]$IncludePath,[string]$Expected) {
    $exe=Join-Path $out "$Test.exe"
    & $ZigPath cc -std=c11 -I $IncludePath "$PSScriptRoot/tests/$Test.c" -o $exe
    if ($LASTEXITCODE) { throw "Failed to compile $Test" }
    if ($Expected) { & $exe $Expected } else { & $exe }
    if ($LASTEXITCODE) { throw "$Test failed: $LASTEXITCODE" }
}
Invoke-HostCheck oem_parser_check $src
Invoke-HostCheck portable $src
foreach($bios in '320','321') {
    Invoke-HostCheck identity_check "$src/$bios" "G615JPR.$bios"
    $image=& "$PSScriptRoot/Build.ps1" -Bios $bios -ZigPath $ZigPath -Edk2Path $Edk2Path
    $bytes=[IO.File]::ReadAllBytes($image.Path)
    $strings=[Text.Encoding]::Unicode.GetString($bytes)
    foreach($line in "G615JPR BIOS $bios - choose a BIOS interface",'1 - Hidden BIOS menus','2 - Normal ASUS BIOS','0 - Exit USB') {
        if (!$strings.Contains($line)) { throw "Missing menu text: $line" }
    }
    if ($strings.Contains('3 - Run optional G615UV') -ne ($bios -eq '321')) {throw 'Unexpected USB integration menu'}
    "BIOS $bios - x64 EFI menu validated - $($image.SHA256)"
}

$auto=& "$PSScriptRoot/Build.ps1" -ZigPath $ZigPath -Edk2Path $Edk2Path
$text=[Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes($auto.Path))
foreach ($version in '320','321') {
    if (!$text.Contains("G615JPR BIOS $version - choose a BIOS interface")) {throw "Missing target $version"}
}
"Auto x64 image validated - $($auto.SHA256)"
