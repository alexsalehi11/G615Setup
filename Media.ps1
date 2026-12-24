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
        if(([IO.File]::GetAttributes($file) -band [IO.FileAttributes]::ReparsePoint) -or (Get-FileHash -LiteralPath $file).Hash -ne $Image.SHA256){
            throw 'Another bootloader is already present. Use a separate empty USB drive.'
        }
    }
    [void][IO.Directory]::CreateDirectory((Join-Path $folder 'G615-Logs'))
    [void][IO.Directory]::CreateDirectory((Split-Path $file))
    if(![IO.File]::Exists($file)){[IO.File]::Copy($Image.Path,$file,$false)}
    if((Get-FileHash -LiteralPath $file).Hash -ne $Image.SHA256){throw 'Destination verification failed.'}
}
