#Requires -Version 7
$ErrorActionPreference='Stop'
. "$PSScriptRoot/Usb.ps1"
function Get-Partition {param($DriveLetter) $partition}
function Get-Disk {param($Number) $disk}
function Get-Volume {param($DriveLetter) $volume}
function Reject([scriptblock]$Action){
    try{& $Action}catch{return}
    throw 'Invalid target accepted'
}
$partition=[pscustomobject]@{DiskNumber=5;MbrType=12;PartitionNumber=1;Offset=1MB;Size=8GB;IsHidden=$false}
$disk=[pscustomobject]@{Number=5;UniqueId='example';NumberOfPartitions=1;PartitionStyle='MBR';BusType='USB';IsSystem=$false}
$volume=[pscustomobject]@{DriveType='Removable';UniqueId='fake';HealthStatus='Healthy';Size=8GB;FileSystem='FAT32'}
$volume.DriveType='Fixed'
$null=Get-G615Usb Z
Reject {Get-G615Usb Z -Erase}
$disk.BusType='NVMe'
Reject {Get-G615Usb Z}
$disk.BusType='USB'
$volume.DriveType='Removable'
$before=Get-G615Usb Z
if((Get-G615Usb Z -Erase).Id -ne $before.Id){throw 'Inconsistent identity'}
$disk.UniqueId='replacement'
if((Get-G615Usb Z).Id -eq $before.Id){throw 'Changed drive accepted'}
$disk.IsSystem=$true
Reject {Get-G615Usb Z -Erase}
$disk.IsSystem=$false
$volume.FileSystem='NTFS'
Reject {Get-G615Usb Z}
$disk.NumberOfPartitions=2
Reject {Get-G615Usb Z -Erase}
$disk.NumberOfPartitions=1
$volume.Size=64GB
Reject {Get-G615Usb Z -Erase}
$volume.Size=8GB
$partition.IsHidden=$true
Reject {Get-G615Usb Z -Erase}
$partition.IsHidden=$false
$disk.BusType='NVMe'
Reject {Get-G615Usb Z -Erase}
Reject {Get-G615Usb 'Z:\'}
'PASS: synthetic USB identity, format eligibility and refusal checks'
