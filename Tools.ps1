#Requires -Version 7
function Get-G615BuildTools {
    param([string]$ZigPath,[string]$Edk2Path,[switch]$Download)
    $ErrorActionPreference='Stop'
    $tools=Join-Path $PSScriptRoot 'build/tools'
    function Expand-PinnedArchive($Name,$Url,$Hash,$Subtree) {
        $dest=Join-Path $tools $Name
        if ([IO.Directory]::Exists($dest)) {return}
        if (!$Download){throw 'Supply both tool paths or select the verified download option.'}
        [void][IO.Directory]::CreateDirectory($tools)
        $zip=Join-Path $tools ([guid]::NewGuid().ToString('N')+'.zip')
        $tmp=$zip+'.unpacked'
        try {
            Write-Host "Downloading and checking $Name..."
            $ProgressPreference='SilentlyContinue'
            Invoke-WebRequest -Uri $Url -OutFile $zip -MaximumRetryCount 2
            if((Get-FileHash -LiteralPath $zip).Hash -ne $Hash){throw "Unexpected $Name checksum. No files extracted."}
            $archive=[IO.Compression.ZipFile]::OpenRead($zip)
            try {
                foreach($entry in $archive.Entries) {
                    if (!$entry.Name -or !$entry.FullName.StartsWith($Subtree,[StringComparison]::Ordinal)) {continue}
                    $path=[IO.Path]::GetFullPath((Join-Path $tmp $entry.FullName))
                    if(!$path.StartsWith($tmp+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Unexpected archive path.'}
                    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($path))
                    [IO.Compression.ZipFileExtensions]::ExtractToFile($entry,$path,$false)
                }
            } finally {$archive.Dispose()}
            [IO.Directory]::Move($tmp,$dest)
        } finally {if([IO.File]::Exists($zip)){[IO.File]::Delete($zip)}}
    }
    if(!$ZigPath){$ZigPath=$env:G615_ZIG}
    if(!$Edk2Path){$Edk2Path=$env:G615_EDK2}
    if(!$ZigPath){
        Expand-PinnedArchive 'zig-0.13.0' 'https://files.pythonhosted.org/packages/e0/0c/66f4710aedf5544e15779ff9c6e770322986e15daf9299b1a4df0be19e09/ziglang-0.13.0-py3-none-win_amd64.whl' 'B64B2AA936EBBFEECFBB2611DF331A5474EDEBE1246B98C2F56D6AE4D58B71FC' 'ziglang/'
        $ZigPath=Join-Path $tools 'zig-0.13.0/ziglang/zig.exe'
        if((Get-FileHash -LiteralPath $ZigPath).Hash -ne '2E44AF5BBF7A72EF8CBDAE370284687C95D65A19AFFA469D2AD0364D905B8E84'){throw 'Cached Zig executable mismatch.'}
    }
    if(!$Edk2Path){
        $ref='fbe0805b2091393406952e84724188f8c1941837'
        Expand-PinnedArchive "headers-$ref" "https://codeload.github.com/tianocore/edk2/zip/$ref" '690013D7C1D7DFDCB57B1AF2BF2EB66197D22897F1D91F7D48182E8291E33E4F' "edk2-$ref/MdePkg/Include/"
        $Edk2Path=Join-Path $tools "headers-$ref/edk2-$ref"
    }
    if(!(Test-Path -LiteralPath "$Edk2Path/MdePkg/Include/Uefi.h" -PathType Leaf)){throw 'EDK II headers missing.'}
    $compiler=(Resolve-Path -LiteralPath $ZigPath).ProviderPath
    if([Security.Principal.WindowsPrincipal]::new([Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator) -and
       (Get-FileHash -LiteralPath $compiler).Hash -ne '2E44AF5BBF7A72EF8CBDAE370284687C95D65A19AFFA469D2AD0364D905B8E84'){
        throw 'Use a non-elevated session for custom toolchains.'
    }
    if((& $compiler version) -ne '0.13.0'){throw 'Expected Zig 0.13.0.'}
    return @{ZigPath=$compiler;Edk2Path=(Resolve-Path -LiteralPath $Edk2Path).ProviderPath}
}
