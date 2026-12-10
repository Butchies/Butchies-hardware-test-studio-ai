# Baut die fertige Setup-Datei:
#   HtsStub.exe (kleiner Starter) + ZIP { ui\ = Installer-Oberfläche mit Qt, app\ = Programm } + Größe + Kennung
param(
    [string]$Stub   = "build\installer_app\HtsStub.exe",
    [string]$Ui     = "deployui",
    [string]$Deploy = "deploy",
    [string]$Out    = "dist\Butchies-Hardware-Test-Studio-AI-Setup.exe"
)
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force (Split-Path $Out) | Out-Null
$stage = Join-Path ([IO.Path]::GetTempPath()) "hts_stage"
Remove-Item $stage -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force "$stage\ui", "$stage\app" | Out-Null
Copy-Item "$Ui\*" "$stage\ui" -Recurse -Force
Copy-Item "$Deploy\*" "$stage\app" -Recurse -Force
$zip = Join-Path ([IO.Path]::GetTempPath()) "hts_payload_build.zip"
Remove-Item $zip -ErrorAction SilentlyContinue
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($stage, $zip, [IO.Compression.CompressionLevel]::Optimal, $false)
Copy-Item $Stub $Out -Force
$size = (Get-Item $zip).Length
$fs = [IO.File]::Open($Out, 'Append')
$bytes = [IO.File]::ReadAllBytes($zip); $fs.Write($bytes, 0, $bytes.Length)
$sz = [BitConverter]::GetBytes([uint64]$size); $fs.Write($sz, 0, 8)
$mg = [Text.Encoding]::ASCII.GetBytes("HTSPAYL1"); $fs.Write($mg, 0, 8)
$fs.Close()
Write-Host "Fertig: $Out ($([math]::Round((Get-Item $Out).Length/1MB,1)) MB)"
