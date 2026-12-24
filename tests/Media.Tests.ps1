#Requires -Version 7
$ErrorActionPreference='Stop'
. "$PSScriptRoot/../Media.ps1"
$dir=[IO.Directory]::CreateTempSubdirectory('MediaCheck-').FullName
$mock=Join-Path $dir 'sample'
$boot=Join-Path $dir 'EFI/BOOT/BOOTX64.EFI'
try {
    [IO.File]::WriteAllText($mock,'test image')
    $image=[pscustomobject]@{Path=$mock;SHA256=(Get-FileHash -LiteralPath $mock).Hash}
    New-G615Media $dir $image
    New-G615Media $dir $image
    if(!(Test-Path -LiteralPath "$dir/G615-Logs" -PathType Container)){throw 'No log directory.'}
    [IO.File]::WriteAllText($boot,'other loader')
    $blocked=$false
    try {New-G615Media $dir $image} catch {$blocked=$_.Exception.Message -like 'Another bootloader*'}
    if(!$blocked -or [IO.File]::ReadAllText($boot) -ne 'other loader'){throw 'Overwrite guard failed.'}
    'PASS: fresh folder, repeat copy, preserve foreign bootloader'
} finally {
    foreach($f in $mock,$boot){[IO.File]::Delete($f)}
    foreach($d in 'EFI/BOOT','EFI','G615-Logs','.'){ $path=Join-Path $dir $d; if([IO.Directory]::Exists($path)){[IO.Directory]::Delete([IO.Path]::GetFullPath($path))} }
}
