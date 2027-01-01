param([Parameter(Mandatory=$true)][string]$BuildRoot)
$ErrorActionPreference='Stop'
$base=(Resolve-Path -LiteralPath $BuildRoot).Path
$shaderDir=Join-Path $base temp
if(!(Test-Path -LiteralPath "$shaderDir\shaders.hpp")){throw 'Build with -Hardware first.'}
$check=Join-Path $base panel-check
if(Test-Path -LiteralPath $check){throw 'Use a fresh output directory.'}
New-Item -ItemType Directory -Path $check | Out-Null
$oldTmp=$env:TMP
$oldTemp=$env:TEMP
$env:TEMP=$env:TMP=$check
try {
    $flags=@('-std=c++17','-O1','-ffp-contract=off','-fno-math-errno','-static','-s','-Wall','-Wno-missing-field-initializers',"-I$PSScriptRoot",'-DFOX_GPU',"-I$shaderDir")
    $libs=@('-municode','-DUNICODE','-D_UNICODE','-lmsimg32','-lgdi32','-lwtsapi32','-lshcore','-ldwmapi','-lshell32','-luser32','-lole32','-luuid','-lcomdlg32','-lgdiplus','-lwinmm','-ladvapi32','-limm32','-lbcrypt','-ld3d11','-ldxgi','-ldcomp')
    foreach($test in 'qa_redesign','qa_runway','qa_panel','qa_cuddle_panel','qa_nuzzle_panel'){
        g++ @flags "$PSScriptRoot\$test.cpp" -o "$check\$test.exe" @libs
        if($LASTEXITCODE){throw "Cannot build $test"}
        & "$check\$test.exe" $check
        if($LASTEXITCODE){throw "$test failed"}
    }
} finally {
    $env:TMP=$oldTmp
    $env:TEMP=$oldTemp
}
