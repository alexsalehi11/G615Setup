#Requires -Version 7
[CmdletBinding()]
param([string]$ZigPath,[string]$Edk2Path,[switch]$Download,[switch]$NonInteractive,[ValidatePattern('^[A-Za-z]$')][string]$UsbDrive)
$ErrorActionPreference='Stop'
if([Security.Principal.WindowsPrincipal]::new([Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)){
    throw 'Run setup as a standard user. Setup never requires elevation.'
}
. "$PSScriptRoot/Tools.ps1"
if(!$NonInteractive -and !$Download -and (!$ZigPath -or !$Edk2Path)){
    $Download=(Read-Host 'Allow checksum-verified Zig and EDK II downloads if missing? [Y/N]') -eq 'Y'
}
$tools=Get-G615BuildTools -ZigPath $ZigPath -Edk2Path $Edk2Path -Download:$Download
$image=& "$PSScriptRoot/Build.ps1" @tools
. "$PSScriptRoot/Media.ps1"
$folder=Join-Path $PSScriptRoot ('build/Media-'+$image.SHA256.Substring(0,12))
New-G615Media $folder $image
Write-Host "Verified USB layout: $folder"
if(!$NonInteractive -and !$UsbDrive){
    $available=@([IO.DriveInfo]::GetDrives()|Where-Object {$_.DriveType -eq 'Removable' -and $_.IsReady -and $_.DriveFormat -eq 'FAT32'})
    if($available.Count){
        Write-Host ('Removable FAT32 candidates: '+($available.Name -join ', '))
        $answer=(Read-Host 'Drive letter to copy to, or Enter to keep just the folder').Trim().TrimEnd(':')
        if(!$answer){return}
        if($answer -notmatch '^[A-Za-z]$'){throw 'Expected one drive letter.'}
        $UsbDrive=$answer
    }
}
if($UsbDrive){
    if($NonInteractive){throw 'Physical USB copying requires interactive confirmation.'}
    $drive=[IO.DriveInfo]::new($UsbDrive+':\')
    if(!$drive.IsReady -or $drive.DriveType -ne 'Removable' -or $drive.DriveFormat -ne 'FAT32'){throw 'Choose a removable FAT32 volume.'}
    $part=Get-Partition -DriveLetter $UsbDrive
    $disk=Get-Disk -Number $part.DiskNumber
    if($disk.BusType -ne 'USB' -or $disk.IsSystem -or $disk.IsBoot -or $disk.IsReadOnly){throw 'Expected a writable non-system USB disk.'}
    if((Read-Host "Copy G615Setup to $($drive.Name) $($drive.VolumeLabel)? Type COPY to confirm") -cne 'COPY'){return}
    if((Get-Partition -DriveLetter $UsbDrive).DiskNumber -ne $part.DiskNumber){throw 'Device changed.'}
    New-G615Media $drive.RootDirectory.FullName $image
    Write-Host 'Copy verified. No formatting, boot order or security changes.'
}
