#Requires -Version 7
[CmdletBinding()]
param([string]$ZigPath,[string]$Edk2Path,[switch]$Download,[switch]$NonInteractive,[ValidatePattern('^[A-Za-z]$')][string]$UsbDrive)
$ErrorActionPreference='Stop'
if([Security.Principal.WindowsPrincipal]::new([Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)){
    throw 'Run setup as a standard user. Only the optional format step requests elevation.'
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
if($NonInteractive){
    if($UsbDrive){throw 'USB installation is interactive only.'}
    return
}
. "$PSScriptRoot/Usb.ps1"
$action=Read-Host '[C] Copy to FAT32 USB, [F] quick format USB then copy, Enter for local files only'
if(!$action -and $UsbDrive){$action='C'}
if($action -notin 'C','F'){return}
Get-Volume | Where-Object DriveType -eq Removable | Format-Table DriveLetter,FileSystemLabel,FileSystem,Size
if(!$UsbDrive){$UsbDrive=(Read-Host 'USB letter').Trim().TrimEnd(':')}
$target=Get-G615Usb $UsbDrive -Erase:($action -eq 'F')
if($action -eq 'F'){
    Write-Warning "Erase all files on $($target.Description), including any G615UV installation?"
    if((Read-Host 'Type FORMAT to request the administrator confirmation') -cne 'FORMAT'){return}
    Invoke-G615Admin 'FormatUsb.ps1' @($UsbDrive,$target.Id)
}
if((Read-Host "Install G615Setup on $($target.Description)? Type COPY") -cne 'COPY'){return}
if((Get-G615Usb $UsbDrive).Id -ne $target.Id){throw 'USB changed.'}
New-G615Media ($UsbDrive+':\') $image
Write-Host 'G615Setup verified. To add G615UV, choose USB in its setup without reformatting.'
