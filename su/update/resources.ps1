param([Parameter(Mandatory=$true)][string]$OutputPath)
$ErrorActionPreference='Stop'
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$helper=Join-Path $OutputPath 'Check.exe'
& $csc /nologo /target:winexe /platform:x64 /optimize+ /codepage:65001 /nowarn:0649 "/out:$helper" /r:System.Web.Extensions.dll /r:System.IO.Compression.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll "$PSScriptRoot\Check.cs" "$PSScriptRoot\Release.cs" "$PSScriptRoot\Install.cs" "$PSScriptRoot\SupportData.cs" "$PSScriptRoot\Support.cs"
if($LASTEXITCODE){throw 'Update helper failed'}
Copy-Item -LiteralPath "$PSScriptRoot\su.rc" -Destination (Join-Path $OutputPath "su.rc") -Force
