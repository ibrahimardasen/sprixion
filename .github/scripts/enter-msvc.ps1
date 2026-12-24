$ErrorActionPreference = 'Stop'

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$installPath = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if ($LASTEXITCODE -ne 0) { throw "vswhere.exe failed with exit code $LASTEXITCODE." }
$installPath = $installPath | Select-Object -First 1
if ([string]::IsNullOrWhiteSpace($installPath)) { throw 'Visual Studio with VC tools was not found.' }

$devShell = Join-Path $installPath.Trim() 'Common7\Tools\Launch-VsDevShell.ps1'
& $devShell -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
if ($LASTEXITCODE -ne 0) { throw "Launch-VsDevShell.ps1 failed with exit code $LASTEXITCODE." }

Get-Command cl.exe -CommandType Application | Out-Null
if ([string]::IsNullOrWhiteSpace($env:VCToolsRedistDir) -or -not (Test-Path -LiteralPath $env:VCToolsRedistDir -PathType Container)) {
  throw 'VCToolsRedistDir is missing or does not exist.'
}
