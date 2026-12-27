[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$ASource,
    [Parameter(Mandatory=$true)][string]$BSource,
    [Parameter(Mandatory=$true)][string]$BakerSheet,
    [Parameter(Mandatory=$true)][string]$Output
)
$ErrorActionPreference = 'Stop'
$CSource = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$ASource = (Resolve-Path $ASource).Path
$BSource = (Resolve-Path $BSource).Path
$BakerSheet = (Resolve-Path $BakerSheet).Path
$Output = [IO.Path]::GetFullPath($Output)
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path $vswhere)) { throw 'Visual Studio with Desktop development with C++ is required.' }
$vs = & $vswhere -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'Could not locate the Visual Studio x64 C++ toolchain.' }
$dev = Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll'
$hostArch = if ($env:PROCESSOR_ARCHITECTURE -eq 'ARM64') { 'arm64' } else { 'x64' }
Import-Module $dev
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments "-arch=x64 -host_arch=$hostArch"
if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) { throw 'Could not load the Visual Studio environment.' }
$build = Join-Path ([IO.Path]::GetTempPath()) ('restaurant-win-' + [guid]::NewGuid())
New-Item -ItemType Directory -Force -Path $build, $Output, (Join-Path $Output 'characters') | Out-Null
Push-Location $build
try {
    # The B branch stores some sources in GBK. Use UTF-8 copies for compilation.
    $utf8 = New-Object System.Text.UTF8Encoding($false, $true)
    $gbk = [Text.Encoding]::GetEncoding(936)
    $bBuild = New-Item -ItemType Directory -Path (Join-Path $build 'B')
    foreach ($source in Get-ChildItem -LiteralPath $BSource -File) {
        if ($source.Extension -notin '.cpp', '.h') { continue }
        $bytes = [IO.File]::ReadAllBytes($source.FullName)
        try { $code = $utf8.GetString($bytes) }
        catch { $code = $gbk.GetString($bytes) }
        [IO.File]::WriteAllText((Join-Path $bBuild.FullName $source.Name), $code, $utf8)
    }
    $inputs = @(
        (Join-Path $PSScriptRoot 'WindowsPreview.cpp')
        foreach ($name in 'GameSession','OrderManager','RestaurantBoard','KitchenPlay') { Join-Path $CSource "$name.cpp" }
        foreach ($name in 'CollisionManager','CookingSlot','ItemManager','KitchenSession','Player') { Join-Path $ASource "$name.cpp" }
        foreach ($name in 'Ingredient','Plate','Recipe','Workstation','ChoppingStation','CookingStation','PlatingStation') { Join-Path $bBuild.FullName "$name.cpp" }
    )
    & cl.exe /nologo /utf-8 /EHsc /std:c++14 /O2 /MT "/I$ASource" "/I$($bBuild.FullName)" @inputs "/Fe:$(Join-Path $Output 'RestaurantPreview.exe')" /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib gdiplus.lib
    if ($LASTEXITCODE -ne 0) { throw "cl.exe failed with exit code $LASTEXITCODE" }
    Copy-Item -LiteralPath $BakerSheet -Destination (Join-Path $Output 'characters\baker.png') -Force
} finally {
    Pop-Location
    Remove-Item -LiteralPath $build -Recurse -Force
}
