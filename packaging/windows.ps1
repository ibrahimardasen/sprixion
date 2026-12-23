# Run in a VS 2022 x64 developer shell with windeployqt, vcpkg and Inno Setup.
param([string]$Build = 'build', [string]$VcpkgRoot = $env:VCPKG_INSTALLATION_ROOT)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
Set-Location "$PSScriptRoot/.."
$version = [regex]::Match((Get-Content CMakeLists.txt -Raw),'project\(Sprixion VERSION ([0-9.]+)').Groups[1].Value
if (-not $version) { throw 'Missing project version' }
$dist = (New-Item -ItemType Directory -Force dist).FullName
$work = Join-Path $env:TEMP "sprixion-$([guid]::NewGuid())"
$stage = (New-Item -ItemType Directory -Path "$work/Sprixion").FullName
$qtBin = Split-Path (Get-Command windeployqt.exe).Source
$deps = Join-Path $VcpkgRoot 'installed/x64-windows'

Copy-Item "$Build/Sprixion.exe" $stage
& windeployqt.exe --release --no-compiler-runtime --no-translations --dir $stage "$stage/Sprixion.exe"
if ($LASTEXITCODE) { throw 'Qt deployment failed' }
# Make the smoke test independent of a display and the local Qt SDK.
Copy-Item "$qtBin/../plugins/platforms/qoffscreen.dll" "$stage/platforms/"
# Use vcpkg's package manifests so changes to DLL names are picked up.
New-Item -ItemType Directory "$stage/licenses" | Out-Null
Copy-Item LICENSE "$stage/licenses/Sprixion.txt"
foreach ($pkg in 'libarchive','zlib') {
    $manifest = @(Get-ChildItem "$VcpkgRoot/installed/vcpkg/info/${pkg}_*_x64-windows.list")
    if ($manifest.Count -ne 1) { throw "Expected one vcpkg manifest for $pkg" }
    $dlls = @(Get-Content $manifest[0].FullName | Where-Object { $_ -match '^x64-windows/bin/[^/]+\.dll$' })
    if (!$dlls.Count) { throw "Missing runtime DLLs for $pkg" }
    foreach ($dll in $dlls) {
        Write-Host "Bundling $dll"
        Copy-Item "$VcpkgRoot/installed/$dll" $stage
    }
    Copy-Item "$deps/share/$pkg/copyright" "$stage/licenses/$pkg.txt"
}
$qtLicenses = "$qtBin/../LICENSES"
if (Test-Path $qtLicenses) { Copy-Item -Recurse $qtLicenses "$stage/licenses/Qt" }
# Ship the app-local release CRT so the portable edition needs no installer.
$crt = Get-ChildItem "$env:VCToolsRedistDir/x64" -Directory -Filter 'Microsoft.VC*.CRT' | Select-Object -First 1
Copy-Item "$($crt.FullName)/*.dll" $stage
$archive = "$dist/Sprixion-$version-win64-portable.zip"
Compress-Archive -Path $stage -DestinationPath $archive -Force
$compiler = "${env:ProgramFiles(x86)}/Inno Setup 6/ISCC.exe"
if (-not (Test-Path $compiler)) { $compiler = 'ISCC.exe' }
& $compiler "/DStage=$stage" "/DVersion=$version" "/O$dist" packaging/sprixion.iss
if ($LASTEXITCODE) { throw 'Inno Setup failed' }

function Test-SprixionLaunch([string]$Folder) {
    $process = Start-Process "$Folder/Sprixion.exe" -WorkingDirectory $Folder -ArgumentList '--demo','--smoke-test' -PassThru
    if (-not $process.WaitForExit(20000)) {
        $process.Kill()
        throw "Launch timeout in $Folder"
    }
    if ($process.ExitCode -ne 0) { throw "Launch failed in $Folder, exit $($process.ExitCode)" }
}
Expand-Archive $archive "$work/portable"
$env:QT_QPA_PLATFORM = 'offscreen'
$env:QT_PLUGIN_PATH = $null
$env:QT_QPA_PLATFORM_PLUGIN_PATH = $null
$originalPath = $env:PATH
try {
    $env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
    Test-SprixionLaunch "$work/portable/Sprixion"
    # Install only on ephemeral CI machines. Avoid changing local user settings.
    if ($env:GITHUB_ACTIONS -eq 'true') {
        $installer = "$dist/Sprixion-$version-win64-setup.exe"
        $flags = "/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /DIR=`"$work\installed`""
        $process = Start-Process $installer -ArgumentList $flags -Wait -PassThru
        if ($process.ExitCode -ne 0) { throw 'Installer test failed' }
        Test-SprixionLaunch "$work/installed"
    }
} finally {
    $env:PATH = $originalPath
}
