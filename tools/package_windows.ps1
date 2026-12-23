# Zip spirula.exe with its licences and the Visual C++ / OpenMP DLLs it imports.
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
$redist = Get-ChildItem (Join-Path (Get-Newest "$vs\VC\Redist\MSVC") 'x64') -Directory |
    Where-Object Name -Match '\.(CRT|OpenMP)$'

# Imports that Windows provides; vulkan-1.dll comes with the GPU driver.
$system = 'advapi32', 'dbghelp', 'gdi32', 'imm32', 'kernel32', 'ole32', 'opengl32', 'pdh',
          'shell32', 'user32', 'vulkan-1', 'ws2_32' | ForEach-Object { "$_.dll" }
$ship = @{}
$queue = [System.Collections.Generic.Queue[string]]::new()
$queue.Enqueue($exe)
while ($queue.Count) {
    $file = $queue.Dequeue()
    $listing = & $dumpbin /nologo /dependents $file
    if ($LASTEXITCODE -ne 0) { throw "dumpbin failed on $file" }
    foreach ($line in $listing) {
        if ($line -notmatch '^\s+(\S+\.dll)\s*$') { continue }
        $name = $Matches[1].ToLowerInvariant()
        if ($ship.ContainsKey($name)) { continue }
        $dll = $redist | ForEach-Object { Join-Path $_.FullName $name } |
            Where-Object { Test-Path $_ } | Select-Object -First 1
        if ($dll) {
            $ship[$name] = $dll
            $queue.Enqueue($dll)
        } elseif ($name -notlike 'api-ms-win-*' -and $system -notcontains $name) {
            throw "$file imports $name, which is neither redistributable nor part of Windows"
        }
    }
}

$files = @($exe, (Join-Path $root 'LICENSE'), (Join-Path $root 'THIRD_PARTY_NOTICES.txt'))
$files += $ship.Values
# A regional build (SS_FONT_CJK) keeps its faces beside the executable.
$fonts = Join-Path $BuildDir 'fonts'
if (Test-Path $fonts) { $files += $fonts }

New-Item -ItemType Directory -Force $Out | Out-Null
$zip = Join-Path (Resolve-Path $Out).Path "spirula-$label-windows-vulkan-x86_64.zip"
Compress-Archive -Path $files -DestinationPath $zip -Force
$zip
