# Zip spirula.exe with its notices and optional regional fonts, without DLLs.
#   tools/package_windows.ps1 [-BuildDir DIR] [-Out DIR] [-Tag vX.Y.Z]
# Prints the zip's path. A tag (default: GITHUB_REF's) must match --version.
param([string]$BuildDir, [string]$Out, [string]$Tag)
$ErrorActionPreference = 'Stop'

$root = Split-Path $PSScriptRoot
if (-not $BuildDir) { $BuildDir = Join-Path $root 'build_vulkan' }
if (-not $Out) { $Out = $BuildDir }
$exe = (Resolve-Path (Join-Path $BuildDir 'spirula.exe')).Path
if (-not $Tag -and $env:GITHUB_REF -like 'refs/tags/v*') { $Tag = $env:GITHUB_REF.Substring(10) }

$reported = & $exe --version
if ($LASTEXITCODE -ne 0 -or -not $reported) { throw "$exe --version failed" }
$number = "$reported".Split(' ')[0]
if ($Tag) {
    if ($Tag -cne "v$number") { throw "tag $Tag does not match --version $number" }
    $label = $number
} else {
    $label = git -C $root rev-parse --short=7 HEAD
    if ($LASTEXITCODE -ne 0) { $label = $number }
}

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'no Visual C++ tools found' }
function Get-Newest($dir) {
    Get-ChildItem $dir -Directory | Where-Object Name -Match '^\d+(\.\d+)+$' |
        Sort-Object { [version]$_.Name } | Select-Object -Last 1 -ExpandProperty FullName
}
$dumpbin = Join-Path (Get-Newest "$vs\VC\Tools\MSVC") 'bin\Hostx64\x64\dumpbin.exe'

# External prerequisites: Windows, the GPU driver's Vulkan loader, and the
# installed Microsoft Visual C++ x64 Redistributable (including OpenMP).
$allowed = 'advapi32', 'dbghelp', 'gdi32', 'imm32', 'kernel32', 'ole32', 'opengl32', 'pdh',
           'shell32', 'user32', 'vulkan-1', 'ws2_32', 'msvcp140', 'msvcp140_2', 'vcomp140',
           'vcruntime140', 'vcruntime140_1' | ForEach-Object { "$_.dll" }
$listing = & $dumpbin /nologo /dependents $exe
if ($LASTEXITCODE -ne 0) { throw "dumpbin failed on $exe" }
$imports = $listing | Select-String '^\s+(.+?\.dll)\s*$'
if (-not $imports) { throw "dumpbin reported no DLL imports for $exe" }
foreach ($import in $imports) {
    $name = $import.Matches[0].Groups[1].Value
    if ($name -notlike 'api-ms-win-*' -and $allowed -notcontains $name) {
        throw "$exe imports $name, which is not a known Windows, Vulkan, or Visual C++ runtime dependency"
    }
}

$notices = 'LICENSE', 'NOTICE', 'THIRD_PARTY_NOTICES.txt'
$files = @($exe) + @(foreach ($notice in $notices) { Join-Path $root $notice })
New-Item -ItemType Directory -Force $Out | Out-Null
$zip = Join-Path (Resolve-Path $Out).Path "spirula-$label-windows-vulkan-x86_64.zip"
Compress-Archive -LiteralPath $files -DestinationPath $zip -Force

# Only the regional OTF faces go under fonts/, not the whole build directory.
$fonts = Join-Path $BuildDir 'fonts'
if (Test-Path -LiteralPath $fonts -PathType Container) {
    $faces = Get-ChildItem -LiteralPath $fonts -File -Filter '*.otf'
    if ($faces) {
        Add-Type -AssemblyName System.IO.Compression.FileSystem
        $archive = [IO.Compression.ZipFile]::Open($zip, [IO.Compression.ZipArchiveMode]::Update)
        try {
            foreach ($face in $faces) {
                [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $face.FullName, "fonts/$($face.Name)")
            }
        } finally {
            $archive.Dispose()
        }
    }
}
$zip
