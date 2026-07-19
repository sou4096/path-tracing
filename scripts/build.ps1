param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Debug',
    [switch]$Rebuild
)

$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$dependencyHeader = Join-Path $projectRoot 'vcpkg_installed\x64-windows\include\GL\glew.h'
if (-not (Test-Path -LiteralPath $dependencyHeader)) {
    & (Join-Path $PSScriptRoot 'setup-dependencies.ps1')
}

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$visualStudio = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -property installationPath
$msbuild = Join-Path $visualStudio 'MSBuild\Current\Bin\MSBuild.exe'
if (-not (Test-Path -LiteralPath $msbuild)) {
    throw 'MSBuild was not found.'
}

# Some automation hosts provide both Path and PATH. MSBuild's managed task
# launcher rejects that duplicate, so normalize it only in this process.
$buildPath = $env:Path
Remove-Item Env:PATH -ErrorAction SilentlyContinue
Remove-Item Env:Path -ErrorAction SilentlyContinue
$env:Path = $buildPath

$target = if ($Rebuild) { 'Rebuild' } else { 'Build' }
$solution = Get-ChildItem -LiteralPath $projectRoot -Filter '*.sln' | Select-Object -First 1 -ExpandProperty FullName
if (-not $solution) {
    throw 'No Visual Studio solution was found in the project root.'
}
& $msbuild $solution /m /t:$target /p:Configuration=$Configuration /p:Platform=x64 /v:minimal /nologo
exit $LASTEXITCODE
