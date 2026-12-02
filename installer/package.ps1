# SPDX-License-Identifier: AGPL-3.0-or-later
# Packs a Windows Release build into out/: the zip and the installer (Inno Setup 6).
#   pwsh installer/package.ps1 [-Version 0.1.0] [-Iscc <path to ISCC.exe>]
# Without -Version it takes the one in CMakeLists.txt. Run from the repo root after building.
param(
    [string]$Version = "",
    [string]$Iscc = "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
)
$ErrorActionPreference = "Stop"
if (-not $Version) {
    $Version = (Select-String -Path CMakeLists.txt -Pattern 'project\(diapason VERSION ([0-9.]+)').Matches[0].Groups[1].Value
}
$a = "build/diapason_plugin_artefacts/Release"
$z = "out/zip/diapason"
if (Test-Path out/zip) { Remove-Item -Recurse -Force out/zip }
New-Item -ItemType Directory -Force $z | Out-Null
Copy-Item -Recurse "$a/VST3/diapason.vst3", "$a/CLAP/diapason.clap", "$a/LV2/diapason.lv2", "$a/Standalone/diapason.exe" $z
Copy-Item -Recurse LICENSE, THIRD-PARTY-NOTICES.md, licenses $z
Compress-Archive -Force -Path $z -DestinationPath "out/diapason-$Version-windows-x64.zip"
& $Iscc "/DVersion=$Version" "/DArtefacts=$((Resolve-Path $a).Path)" installer\diapason.iss
if ($LASTEXITCODE -ne 0) { throw "ISCC failed" }
Get-ChildItem out -File | ForEach-Object { "$($_.Name)  $($_.Length) bytes" }
