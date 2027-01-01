param([Parameter(Mandatory=$true)][string]$BuildRoot)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $BuildRoot).Path
$info=[Diagnostics.FileVersionInfo]::GetVersionInfo((Join-Path $root 'bin\su-cursor.exe'))
if($info.ProductName -ne 'su-cursor' -or $info.OriginalFilename -ne 'su-cursor.exe'){throw 'Product resource missing'}
$tag="v$($info.FileMajorPart).$($info.FileMinorPart)"
if($info.FileBuildPart -gt 0){$tag+=".$($info.FileBuildPart)"}
$name='su-cursor-Windows-x64.zip'
$zip=Get-Item -LiteralPath (Join-Path $root $name)
$hash=(Get-FileHash -Algorithm SHA256 -LiteralPath $zip.FullName).Hash.ToLowerInvariant()
$asset=[ordered]@{name=$name;size=$zip.Length;digest="sha256:$hash";state='uploaded';browser_download_url="https://github.com/sslbs09/su-cursor/releases/download/$tag/$name"}
$record=[ordered]@{tag_name=$tag;draft=$false;prerelease=$false;assets=@($asset)}
$json=$record|ConvertTo-Json -Depth 5 -Compress
[IO.File]::WriteAllText((Join-Path $root 'su-cursor-Windows-x64.json'),$json,[Text.UTF8Encoding]::new($false))
