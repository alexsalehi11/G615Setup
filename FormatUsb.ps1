#Requires -Version 7
#Requires -RunAsAdministrator
param([Parameter(Mandatory)][ValidatePattern('^[A-Za-z]$')]$Letter,
      [Parameter(Mandatory)][ValidatePattern('^[0-9A-F]{64}$')]$Expected)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/Usb.ps1"
try{
    $target=Get-G615Usb $Letter -Erase
    if($target.Id -ne $Expected){throw 'USB changed.'}
    Write-Warning "Quick format erases ALL files on $($target.Description). Back up everything first."
    if((Read-Host "Type ERASE $Letter to confirm") -cne "ERASE $Letter"){throw 'Cancelled.'}
    $encrypted=@(Get-CimInstance -Namespace root/cimv2/Security/MicrosoftVolumeEncryption -ClassName Win32_EncryptableVolume -Filter ("DriveLetter='{0}:'" -f $Letter))
    if($encrypted.Count -gt 1 -or ($encrypted.Count -and $encrypted[0].ConversionStatus -ne 0)){throw 'Encrypted or unknown volume.'}
    $current=Get-G615Usb $Letter -Erase
    if($current.Id -ne $Expected){throw 'USB changed.'}
    $null=Format-Volume -InputObject $current.Volume -FileSystem FAT32 -NewFileSystemLabel G615 -Confirm:$true
    if((Get-G615Usb $Letter).Id -ne $Expected){throw 'Verify the newly formatted volume manually.'}
}catch{Write-Warning $_.Exception.Message;[void](Read-Host 'Press Enter to close');exit 1}
