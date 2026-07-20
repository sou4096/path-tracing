param(
    [switch]$Force
)

$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$installedHeader = Join-Path $projectRoot 'vcpkg_installed\x64-windows\include\GL\glew.h'
if ((Test-Path -LiteralPath $installedHeader) -and -not $Force) {
    Write-Host 'GLEW and FreeGLUT are already installed.'
    exit 0
}

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) {
    throw 'vswhere.exe was not found. Install Visual Studio 2022 with Desktop development with C++.'
}
$visualStudio = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $visualStudio) {
    throw 'Visual Studio C++ tools were not found.'
}
$vcpkg = Join-Path $visualStudio 'VC\vcpkg\vcpkg.exe'
if (-not (Test-Path -LiteralPath $vcpkg)) {
    throw "Bundled vcpkg was not found: $vcpkg"
}

# vcpkg's registry extraction can fail under a Japanese path. Build dependencies
# in an ASCII temporary path, then copy only the installed tree into the project.
$temporaryInstall = Join-Path $env:LOCALAPPDATA 'Temp\luminous-loop-vcpkg'
& $vcpkg install --triplet x64-windows --x-manifest-root=$projectRoot --x-install-root=$temporaryInstall
if ($LASTEXITCODE -ne 0) {
    throw "vcpkg failed with exit code $LASTEXITCODE"
}

$destination = Join-Path $projectRoot 'vcpkg_installed'
New-Item -ItemType Directory -Path $destination -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $temporaryInstall 'x64-windows') -Destination $destination -Recurse -Force
$statusDestination = Join-Path $destination 'vcpkg'
New-Item -ItemType Directory -Path $statusDestination -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $temporaryInstall 'vcpkg\status') -Destination (Join-Path $statusDestination 'status') -Force
Write-Host "Dependencies installed under $destination"
