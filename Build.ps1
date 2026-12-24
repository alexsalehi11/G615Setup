#Requires -Version 7
[CmdletBinding()]
param(
    [ValidateSet('Auto','320','321')][string]$Bios='Auto',
    [Parameter(Mandatory)][string]$ZigPath,
    [Parameter(Mandatory)][string]$Edk2Path
)
$ErrorActionPreference = 'Stop'
$compiler = (Resolve-Path -LiteralPath $ZigPath).ProviderPath
$headers = Join-Path (Resolve-Path -LiteralPath $Edk2Path).ProviderPath 'MdePkg/Include'
if (!(Test-Path -LiteralPath "$headers/Uefi.h")) { throw 'Expected the EDK II source root.' }
$root = Join-Path $PSScriptRoot 'src'
if ($Bios -eq 'Auto') {
    $source = @("$root/dispatch.c", "$root/adapter320.c", "$root/adapter321.c")
} else {
    $target = Join-Path $root $Bios
    $source = Join-Path $target 'runtime_app.c'
    if (!(Select-String -LiteralPath "$target/identity.h" -SimpleMatch ('"G615JPR.'+$Bios+'"') -Quiet)) { throw 'Unexpected target identity.' }
}
$folder = Join-Path $PSScriptRoot "build/$Bios"
[void][IO.Directory]::CreateDirectory($folder)
$version = if ($Bios -eq '320') { 'v13' } else { 'v14' }
$image = if ($Bios -eq 'Auto') { Join-Path $folder 'BOOTX64.EFI' } else { Join-Path $folder "G615Runtime-$version.efi" }
$epoch = $env:SOURCE_DATE_EPOCH
try {
    $env:SOURCE_DATE_EPOCH = '1797206400'
    & $compiler cc -target x86_64-uefi-msvc -Os -ffreestanding -fno-stack-protector -mno-red-zone -nostdlib '-Wl,-e,EfiMain' '-Wl,--subsystem,efi_application' -std=c11 -fshort-wchar -Wall -Wextra -Werror -Wno-unused-function -I $headers -I "$headers/X64" -I $root $source -o $image
    if ($LASTEXITCODE) { throw 'Compilation failed' }
} finally { $env:SOURCE_DATE_EPOCH = $epoch }
$b = [IO.File]::ReadAllBytes($image)
$pe = [BitConverter]::ToInt32($b,60)
if ([BitConverter]::ToUInt16($b,0) -ne 0x5a4d -or [BitConverter]::ToUInt32($b,$pe) -ne 0x4550 -or
    [BitConverter]::ToUInt16($b,$pe+4) -ne 0x8664 -or [BitConverter]::ToUInt16($b,$pe+92) -ne 10) {
    throw 'Expected an x64 UEFI application.'
}
[pscustomobject]@{ Bios=$Bios; Path=$image; SHA256=(Get-FileHash -LiteralPath $image).Hash }
