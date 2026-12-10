# Baut die fertige Setup-Datei: HtsSetup.exe + ZIP des deploy-Ordners + Größe + Kennung
param(
    [string]$Setup  = "build\installer_app\HtsSetup.exe",
    [string]$Deploy = "deploy",
    [string]$Out    = "dist\Butchies-Hardware-Test-Studio-AI-Setup.exe"
)
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force (Split-Path $Out) | Out-Null
$zip = Join-Path ([IO.Path]::GetTempPath()) "hts_payload_build.zip"
Remove-Item $zip -ErrorAction SilentlyContinue
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory((Resolve-Path $Deploy), $zip, [IO.Compression.CompressionLevel]::Optimal, $false)
Copy-Item $Setup $Out -Force
$size = (Get-Item $zip).Length
$fs = [IO.File]::Open($Out, 'Append')
$bytes = [IO.File]::ReadAllBytes($zip); $fs.Write($bytes, 0, $bytes.Length)
$sz = [BitConverter]::GetBytes([uint64]$size); $fs.Write($sz, 0, 8)
$mg = [Text.Encoding]::ASCII.GetBytes("HTSPAYL1"); $fs.Write($mg, 0, 8)
$fs.Close()
Write-Host "Fertig: $Out ($([math]::Round((Get-Item $Out).Length/1MB,1)) MB)"
