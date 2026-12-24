function New-G615Media([string]$Root,$Image) {
    if ((Get-FileHash -LiteralPath $Image.Path).Hash -ne $Image.SHA256) {throw 'Source changed.'}
    $folder=[IO.Path]::GetFullPath($Root)
    foreach($child in '.','EFI','EFI/BOOT','G615-Logs'){
        $dir=Join-Path $folder $child
        if (Test-Path -LiteralPath $dir) {
            $item=Get-Item -LiteralPath $dir -Force
            if(!$item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Unexpected folder type.'}
        }
    }
    $file=Join-Path $folder 'EFI/BOOT/BOOTX64.EFI'
    if(Test-Path -LiteralPath $file){
        if([IO.File]::GetAttributes($file) -band [IO.FileAttributes]::ReparsePoint){throw 'Unexpected loader link.'}
        $old=(Get-FileHash -LiteralPath $file).Hash
        if($old -ne $Image.SHA256){
            # Only the verified Auto image shipped by the previous source releases.
            if($old -ne '5AE05257D3B4345981B1362B6ADB3A5059184AF1433E4BAAA9F0B7FB054187E4'){
                throw 'Another bootloader is already present. Use a separate empty USB drive.'
            }
            $backup=$file+'.'+[guid]::NewGuid().ToString('N')+'.bak'
            $temp=$backup+'.tmp'
            [IO.File]::Copy($file,$backup,$false)
            [IO.File]::Copy($Image.Path,$temp,$false)
            try{
                if((Get-FileHash -LiteralPath $backup).Hash -ne $old -or
                   (Get-FileHash -LiteralPath $temp).Hash -ne $Image.SHA256 -or
                   (Get-FileHash -LiteralPath $file).Hash -ne $old){throw 'Media changed during upgrade.'}
                [IO.File]::Move($temp,$file,$true)
                Write-Host "Previous launcher saved to $backup"
            }finally{if([IO.File]::Exists($temp)){[IO.File]::Delete($temp)}}
        }
    }
    [void][IO.Directory]::CreateDirectory((Join-Path $folder 'G615-Logs'))
    [void][IO.Directory]::CreateDirectory((Split-Path $file))
    if(![IO.File]::Exists($file)){[IO.File]::Copy($Image.Path,$file,$false)}
    if((Get-FileHash -LiteralPath $file).Hash -ne $Image.SHA256){throw 'Destination verification failed.'}
}
