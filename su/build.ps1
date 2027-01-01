param([string]$OutputRoot=(Join-Path $PSScriptRoot ('out\build-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))),[switch]$Hardware,[switch]$NoProfile)
$ErrorActionPreference='Stop'
$OutputRoot=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputRoot)
if(Test-Path -LiteralPath $OutputRoot){
    if(Get-ChildItem -LiteralPath $OutputRoot -Force){throw 'Please choose an empty output directory.'}
}
$bin=Join-Path $OutputRoot bin
$tmp=Join-Path $OutputRoot temp
New-Item -Force -ItemType Directory -Path $bin,$tmp | Out-Null
$oldTmp=$env:TMP
$oldTemp=$env:TEMP
$env:TMP=$tmp
$env:TEMP=$tmp
Push-Location $PSScriptRoot
try {
    $flags=@('-std=c++17','-O3','-ffast-math','-static','-s','-Wall','-Wno-missing-field-initializers')
    $tests=[ordered]@{
        life='life_test'; nuzzle='qa_nuzzle'; cuddle='qa_cuddle'; motion='motion_test'
        turn='qa_turn16'; run_scale='run_scale_test'; layer='layer_test'
        pacing='pacing_test'; policy='policy_test'; stride='stride_test'
    }
    if($Hardware){ $tests['roll']='qa_roll' }
    foreach($name in $tests.Keys){
        $source=$tests[$name]
        $exe=Join-Path $tmp ($name+'_test.exe')
        $options=@()
        if($name -eq 'turn'){ $options=@("-I$PSScriptRoot") }
        # Keep finite checks and exact contact assertions in these tests.
        if($name -in 'nuzzle','cuddle','roll'){ $options=@('-fno-fast-math','-ffp-contract=off') }
        g++ @flags @options "$source.cpp" -o $exe
        if($LASTEXITCODE){throw "Failed to compile $source.cpp"}
        & $exe
        if($LASTEXITCODE){throw "$source failed with exit code $LASTEXITCODE"}
    }
    g++ @flags icon.cpp -o "$tmp\icon.exe"
    if($LASTEXITCODE){throw 'Icon build failed'}
    Push-Location $tmp
    try {
        & ./icon.exe su.ico
        if($LASTEXITCODE){throw 'Icon render failed'}
        & "$PSScriptRoot\update\resources.ps1" -OutputPath $tmp
        windres -i su.rc -o su.res.o
        if($LASTEXITCODE){throw 'Icon resource failed'}
    } finally { Pop-Location }
    $extra=@()
    if($Hardware){
        Push-Location gpu
        try {
            g++ @flags compile.cpp -ld3dcompiler -o "$tmp\shaders.exe"
            if($LASTEXITCODE){throw 'Shader tool failed'}
            & "$tmp\shaders.exe" | Set-Content "$tmp\shaders.hpp" -Encoding ascii
            if($LASTEXITCODE){throw 'Shader compile failed'}
        } finally { Pop-Location }
        $flags+=@('-fno-fast-math','-ffp-contract=off','-fno-math-errno','-mtune=alderlake')
        $extra=@('-DFOX_GPU',"-I$tmp",'-ld3d11','-ldxgi','-ldcomp','-luuid')
    }
    if(!$Hardware){
        # Baseline ISA is x86-64. Tuning affects instruction scheduling only.
        $render=@('-std=c++17','-O3','-ffp-contract=off','-fno-math-errno','-mtune=alderlake',"-I$PSScriptRoot",'-Wall')
        Push-Location $tmp
        try {
            if(!$NoProfile){
                g++ @render -fprofile-generate -c "$PSScriptRoot\draw.cpp" -o draw.o
                if($LASTEXITCODE){throw 'Instrumentation failed'}
                g++ @flags "-I$PSScriptRoot" -c "$PSScriptRoot\train.cpp" -o train.o
                if($LASTEXITCODE){throw 'Training driver failed'}
                g++ -static -fprofile-generate train.o draw.o -o train.exe
                if($LASTEXITCODE){throw 'Training link failed'}
                & .\train.exe
                if($LASTEXITCODE -or !(Test-Path -LiteralPath draw.gcda)){throw 'Training data missing'}
                $render+=@('-fprofile-use','-Werror=missing-profile','-fprofile-correction')
            }
            g++ @render -c "$PSScriptRoot\draw.cpp" -o draw.o
            if($LASTEXITCODE){throw 'Renderer compile failed'}
            $extra+=@("$tmp\draw.o")
        } finally { Pop-Location }
    }
    g++ @flags host.cpp "$tmp\su.res.o" -o "$bin\su-cursor.exe" -municode -mwindows -DUNICODE -D_UNICODE -lmsimg32 -lgdi32 -lwtsapi32 -lshcore -ldwmapi -lshell32 -luser32 -lole32 -luuid -lcomdlg32 -lgdiplus -lwinmm -ladvapi32 -limm32 -lbcrypt @extra
    if($LASTEXITCODE){throw 'Host compile failed'}
    $dir=Join-Path $OutputRoot su-cursor-Windows-x64
    New-Item -Force -ItemType Directory -Path $dir | Out-Null
    Copy-Item -LiteralPath "$bin\su-cursor.exe" -Destination $dir
    Copy-Item -LiteralPath portable-universal.txt -Destination "$dir\Readme.txt"
    Set-Content -LiteralPath "$dir\su-cursor.ini" -Value "[su]","language=5","winter=1","matchOutfit=1","showWelcome=1","cuddles=0","nuzzleAfterPlay=0" -Encoding ascii
    Copy-Item -LiteralPath "$PSScriptRoot\..\examples\SuPacks" -Destination "$dir\Examples" -Recurse
    foreach($sample in 'obj-to-supack.py','Star.obj','Sea.sucolor','Star.supack'){
        Copy-Item -LiteralPath "$PSScriptRoot\..\examples\$sample" -Destination "$dir\Examples"
    }
    New-Item -ItemType Directory -Path "$dir\Docs" | Out-Null
    Copy-Item -LiteralPath "$PSScriptRoot\..\docs\Start.html" -Destination "$dir\Docs"
    # Resolve links against the portable directory instead of the source tree.
    $manual=[IO.File]::ReadAllText("$PSScriptRoot\..\docs\ModelPacks.md")
    $manual=$manual.Replace('../examples/SuPacks/','../Examples/').Replace('.\examples\','.\Examples\')
    $manual=$manual -replace '\.\./(android|mac)/README\.md','https://github.com/sslbs09/su-cursor/blob/main/$1/README.md'
    $manual=$manual -replace '(?m)^!\[.*?\]\(images/[^)]+\)\r?\n',''
    [IO.File]::WriteAllText("$dir\Docs\ModelPacks.md",$manual,[Text.UTF8Encoding]::new($false))
    Compress-Archive -LiteralPath "$dir\su-cursor.exe","$dir\Readme.txt","$dir\su-cursor.ini","$dir\Examples","$dir\Docs" -DestinationPath "$dir.zip" -Force
    & "$PSScriptRoot\update\manifest.ps1" -BuildRoot $OutputRoot
    Get-FileHash "$dir.zip"
    Get-FileHash "$bin\su-cursor.exe"
} finally { Pop-Location
    $env:TMP=$oldTmp
    $env:TEMP=$oldTemp
}
