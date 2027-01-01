param([Parameter(Mandatory=$true)][string]$BuildRoot)
$ErrorActionPreference='Stop'
$base=(Resolve-Path -LiteralPath $BuildRoot).Path
$shaderDir=Join-Path $base temp
if(!(Test-Path "$shaderDir\shaders.hpp")){throw 'Run build.ps1 -Hardware first.'}
$check=Join-Path $base ('pack-check-'+[guid]::NewGuid())
New-Item -ItemType Directory -Path $check|Out-Null
$oldTmp=$env:TMP
$oldTemp=$env:TEMP
$env:TEMP=$env:TMP=$shaderDir
try {
    $flags=@('-std=c++17','-O1','-ffp-contract=off','-fno-math-errno','-static','-s','-Wall','-Wno-missing-field-initializers',"-I$PSScriptRoot",'-DFOX_GPU',"-I$shaderDir")
    $libs=@('-municode','-DUNICODE','-D_UNICODE','-lmsimg32','-lgdi32','-lwtsapi32','-lshcore','-ldwmapi','-lshell32','-luser32','-lole32','-luuid','-lcomdlg32','-lgdiplus','-lwinmm','-ladvapi32','-limm32','-lbcrypt','-ld3d11','-ldxgi','-ldcomp')
    g++ @flags "$PSScriptRoot\qa_packs.cpp" -o "$shaderDir\qa_packs.exe" @libs
    if($LASTEXITCODE){throw 'Model test build failed'}
    & "$shaderDir\qa_packs.exe" $check "$PSScriptRoot\..\examples\SuPacks\Luna.supack" "$PSScriptRoot\..\examples\SuPacks\Lily.supack"
    if($LASTEXITCODE){throw 'Model tests failed'}
    Write-Output $check
} finally {
    $env:TMP=$oldTmp
    $env:TEMP=$oldTemp
}
