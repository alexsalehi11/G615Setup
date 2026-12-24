# Fixed USB data volumes support copying only. Formatting needs a single removable partition.
function Get-G615Usb([ValidatePattern('^[A-Za-z]$')][string]$Letter,[switch]$Erase){
    $p=@(Get-Partition -DriveLetter $Letter -ErrorAction Stop)
    if($p.Count -ne 1){throw 'Ambiguous partition.'}
    $d=@(Get-Disk -Number $p[0].DiskNumber -ErrorAction Stop)
    $v=@(Get-Volume -DriveLetter $Letter -ErrorAction Stop)
    if($v.Count -ne 1 -or $d.Count -ne 1){throw 'Ambiguous drive.'}
    $p=$p[0];$d=$d[0];$v=$v[0]
    $data=($d.PartitionStyle -eq 'GPT' -and $p.GptType -eq '{ebd0a0a2-b9e5-4433-87c0-68b6b72699c7}') -or
          ($d.PartitionStyle -eq 'MBR' -and $p.MbrType -in 6,7,11,12,14)
    if(!$data -or $d.BusType -ne 'USB' -or $d.IsSystem -or $d.IsBoot -or $d.IsOffline -or $d.IsReadOnly -or
       $p.IsBoot -or $p.IsSystem -or $p.IsHidden -or $p.IsReadOnly -or $v.DriveType -notin 'Removable','Fixed' -or
       !$v.UniqueId -or !$d.UniqueId -or $v.HealthStatus -ne 'Healthy' -or $v.Size -le 0){
        throw 'Select a healthy USB data volume, never a system, hidden or recovery volume.'
    }
    if($Erase){
        # Fixed USB disks may be external SSDs. Permit a verified copy only.
        if($v.DriveType -ne 'Removable'){throw 'Fixed USB storage supports copy only. Use an existing FAT32 volume.'}
        if($d.NumberOfPartitions -ne 1 -or $v.Size -gt 32GB -or $v.Size -lt 512MB -or
           $v.FileSystem -notin 'FAT32','FAT','exFAT','NTFS'){throw 'Use a single 512 MiB to 32 GiB data partition.'}
        if($env:SystemDrive -eq ($Letter+':') -or $PSScriptRoot.StartsWith($Letter+':',[StringComparison]::OrdinalIgnoreCase)){
            throw 'Run the installer from another drive.'
        }
    }elseif($v.FileSystem -ne 'FAT32'){throw 'Use FAT32 or prepare the stick with G615Setup first.'}
    $id=($d.UniqueId,$d.Number,$p.PartitionNumber,$p.Offset,$p.Size,$v.UniqueId -join '|')
    [pscustomobject]@{Id=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($id)))
        Volume=$v; Description=("{0}: {1} {2} ({3:N2} GiB), disk {4}" -f $Letter,$d.FriendlyName,$v.FileSystemLabel,($v.Size/1GB),$d.Number)}
}
function Invoke-G615Admin([string]$ScriptName,[string[]]$Values){
    $exe=Join-Path $PSHOME 'pwsh.exe'
    $file=Join-Path $PSScriptRoot $ScriptName
    $isAdmin=[Security.Principal.WindowsPrincipal]::new([Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
    if($isAdmin){
        & $exe -NoProfile -File $file @Values
        if($LASTEXITCODE){throw 'Administrative step stopped.'}
        return
    }
    $proc=Start-Process -FilePath $exe -ArgumentList (@('-NoProfile','-File',('"'+$file+'"'))+$Values) -Verb RunAs -Wait -PassThru
    if($proc.ExitCode -ne 0){throw 'Administrative step stopped. Check the target before retrying.'}
}
