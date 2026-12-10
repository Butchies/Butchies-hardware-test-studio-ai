# Lädt die mitgelieferten Werkzeuge herunter und legt sie unter third_party\tools ab.
# Wird einmal beim Bauen des Installers ausgeführt; der fertige Installer enthält alles (offline).
param([string]$Out = (Join-Path $PSScriptRoot "..\third_party\tools"))
$ErrorActionPreference = 'Stop'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path $Out).Path
$tmp = Join-Path $env:TEMP "hts_tools"
New-Item -ItemType Directory -Force $tmp | Out-Null

function Get-Asset($repo, $pattern) {
    $r = Invoke-RestMethod "https://api.github.com/repos/$repo/releases/latest" -Headers @{ 'User-Agent' = 'hts-build' }
    $a = $r.assets | Where-Object { $_.name -match $pattern } | Select-Object -First 1
    if (-not $a) { throw "Kein Download passend zu '$pattern' in $repo gefunden" }
    $file = Join-Path $tmp $a.name
    Invoke-WebRequest $a.browser_download_url -OutFile $file -Headers @{ 'User-Agent' = 'hts-build' }
    Write-Host "Geladen: $($a.name) ($($r.tag_name))"
    return $file
}

# 1) LibreHardwareMonitor – Sensoren (MPL-2.0)
$lhmZip = Get-Asset 'LibreHardwareMonitor/LibreHardwareMonitor' '^LibreHardwareMonitor(-net472)?\.zip$'
$lhmDir = Join-Path $Out "LibreHardwareMonitor"
if (Test-Path $lhmDir) { Remove-Item -Recurse -Force $lhmDir }
Expand-Archive $lhmZip -DestinationPath $lhmDir -Force
# Web-Server (Port 8085) und Start im Hintergrund vorab einstellen
@'
<?xml version="1.0" encoding="utf-8"?>
<configuration>
  <appSettings>
    <add key="startMinMenuItem" value="true" />
    <add key="minTrayMenuItem" value="true" />
    <add key="minCloseMenuItem" value="true" />
    <add key="runWebServerMenuItem" value="true" />
    <add key="listenerPort" value="8085" />
  </appSettings>
</configuration>
'@ | Set-Content -Encoding UTF8 (Join-Path $lhmDir "LibreHardwareMonitor.config")

# 2) 7-Zip – Kompressions-Benchmark (LGPL)
$sevenExe = Get-Asset 'ip7z/7zip' '^7z\d+-x64\.exe$'
$sevenDir = Join-Path $Out "7zip"
if (Test-Path $sevenDir) { Remove-Item -Recurse -Force $sevenDir }
Start-Process -FilePath $sevenExe -ArgumentList '/S', "/D=$sevenDir" -Wait
if (-not (Test-Path (Join-Path $sevenDir "7z.exe"))) { throw "7-Zip konnte nicht entpackt werden" }

# 3) DiskSpd – Laufwerkstest von Microsoft (MIT)
$diskZip = Get-Asset 'microsoft/diskspd' '^DiskSpd\.zip$'
$diskTmp = Join-Path $tmp "diskspd"
if (Test-Path $diskTmp) { Remove-Item -Recurse -Force $diskTmp }
Expand-Archive $diskZip -DestinationPath $diskTmp -Force
$diskDir = Join-Path $Out "diskspd"
New-Item -ItemType Directory -Force $diskDir | Out-Null
Copy-Item (Join-Path $diskTmp "amd64\diskspd.exe") $diskDir -Force

@'
Mitgelieferte Fremdwerkzeuge
- LibreHardwareMonitor (MPL-2.0): https://github.com/LibreHardwareMonitor/LibreHardwareMonitor
- 7-Zip (GNU LGPL): https://www.7-zip.org
- DiskSpd (MIT): https://github.com/microsoft/diskspd
Die Lizenztexte liegen in den jeweiligen Unterordnern.
'@ | Set-Content -Encoding UTF8 (Join-Path $Out "HINWEISE.txt")
Write-Host "Fertig: $Out"

# 4) FurMark 2 – kostenloser Grafikbenchmark (nur Privatnutzung, Lizenz von Geeks3D)
# Weiterverteilung ist nicht erlaubt: bitte selbst von https://geeks3d.com/furmark/ laden
# und die ZIP-Datei (FurMark_*_win64.zip) in third_party\ ablegen, dann dieses Skript erneut starten.
$fmZip = Get-ChildItem (Join-Path $PSScriptRoot "..\third_party") -Filter "FurMark*win64*.zip" -ErrorAction SilentlyContinue | Select-Object -First 1
if ($fmZip) {
    $fmTmp = Join-Path $tmp "furmark"
    Expand-Archive $fmZip.FullName $fmTmp -Force
    $fmExe = Get-ChildItem $fmTmp -Recurse -Filter "furmark.exe" | Select-Object -First 1
    $fmDir = Join-Path $Out "furmark"
    New-Item -ItemType Directory -Force $fmDir | Out-Null
    Copy-Item (Join-Path $fmExe.DirectoryName "*") $fmDir -Recurse -Force
    Write-Host "FurMark 2 eingerichtet."
} else {
    Write-Warning "FurMark-ZIP nicht gefunden - der FurMark-Test wird als 'nicht möglich' angezeigt."
}
