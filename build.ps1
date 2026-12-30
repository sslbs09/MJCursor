param(
    [Parameter(Mandatory=$true)][string]$Runtime,
    [ValidateSet('app','tools','all')][string]$Target='app'
)
$ErrorActionPreference='Stop'
$donor=(Resolve-Path -LiteralPath $Runtime).Path
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force temp,temp/packed,dist,art | Out-Null
$env:TEMP=$env:TMP=(Resolve-Path ./temp).Path
$flags=@('-std=c++17','-O3','-Wall','-static','-s','-municode','-DUNICODE','-D_UNICODE','-I./src')
$libs=@('-ld3d11','-ld3dcompiler','-lwindowscodecs','-lole32','-luuid','-lshcore','-lgdi32','-lshell32','-luser32','-lgdiplus','-ldwmapi','-lcabinet','-lcomdlg32')
function Build-PetBinary([string]$Source,[string]$Output,[string[]]$Extra){
    if([IO.Path]::GetFullPath((Join-Path $PSScriptRoot $Output)) -eq $donor){throw 'Keep the original Release EXE outside the output directory.'}
    g++ @flags $Source @Extra -o $Output @libs
    if($LASTEXITCODE){throw "Compilation failed for $Source"}
    python -B tools/link_resources.py $donor $Output
    if($LASTEXITCODE){throw "Failed to link resources for $Output"}
}
g++ @flags -O0 src/shaders.cpp -o temp/shaders.exe @libs
if($LASTEXITCODE){throw 'Shader tool build failed'}
& ./temp/shaders.exe
if($LASTEXITCODE){throw 'Shader compilation failed'}
g++ @flags -c src/glb.cpp -o temp/glb.o
if($LASTEXITCODE){throw 'GLB reader build failed'}
if($Target -ne 'tools'){
    Build-PetBinary 'src/host.cpp' 'dist/MJCursor.exe' @('temp/glb.o','-mwindows')
    $proc=Start-Process -FilePath (Resolve-Path dist/MJCursor.exe) -ArgumentList '--self-test' -PassThru -Wait -WindowStyle Hidden
    if($proc.ExitCode){throw "Self-test failed $($proc.ExitCode)"}
    Copy-Item -LiteralPath 'docs/guide.html' -Destination dist/guide.html
    Copy-Item -LiteralPath 'src/vendor/LICENSE.MIT' -Destination dist/LICENSE-json.txt
    Get-FileHash -LiteralPath dist/MJCursor.exe
}
if($Target -ne 'app'){
    Build-PetBinary 'src/cast.cpp' 'temp/cast.exe' @()
    Build-PetBinary 'src/replay.cpp' 'temp/replay.exe' @()
    Build-PetBinary 'src/rig_check.cpp' 'temp/rig_check.exe' @('temp/glb.o')
}
