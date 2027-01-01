param([Parameter(Mandatory=$true)][string]$BuildRoot,[switch]$Live)
$ErrorActionPreference='Stop'
$root=(Resolve-Path $BuildRoot).Path
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$tests=Join-Path $root 'temp\UpdateTests.exe'
& $csc /nologo /target:exe /platform:x64 /codepage:65001 /nowarn:0649 "/out:$tests" /r:System.Web.Extensions.dll /r:System.IO.Compression.dll "$PSScriptRoot\Tests.cs" "$PSScriptRoot\Release.cs" "$PSScriptRoot\Install.cs" "$PSScriptRoot\SupportData.cs"
if($LASTEXITCODE){throw 'Test compilation failed'}
$flags=@()
if($Live){$flags+='--live'}
& $tests "$root\su-cursor-Windows-x64.zip" "$root\bin\su-cursor.exe" "$root\temp\test-$([guid]::NewGuid())" @flags
if($LASTEXITCODE){throw 'Update checks failed'}
