# Butchies Hardware Test Studio AI

Komplettes Hardware-Test-Programm für Windows 10/11 in C++20 und Qt 6 (Qt Quick), Oberfläche komplett auf Deutsch.

## Was es kann

- **CPU-Benchmark:** Einzelkern, alle Threads, Kompression (7-Zip), Temperaturen unter Volllast
- **Grafikkarten:** jede Karte einzeln komplett (zwei 3D-Szenen und 60 Sekunden Dauerlast), danach alle Karten gleichzeitig. Der 3D-Test ist ein eigener Shader-Test (Ersatz für 3DMark, das nicht frei weitergegeben werden darf). Er läuft pro Karte in einem eigenen Prozess mit der passenden Adapter-Nummer.
- **Speicher und Laufwerke:** Durchsatz, Fehlertest mit Mustern (Nullen, Einsen, 0x55/0xAA, Adressmuster), Laufwerkstest mit DiskSpd
- **Stabilitätstest:** 5 Minuten bis 24 Stunden, CPU + RAM + Laufwerk + alle GPUs gleichzeitig, mit Ergebnisprüfung (Rechenfehler, Speicherfehler, GPU-Ausfall), anschließend werden neue Windows-Fehler ausgewertet
- **Windows-Protokolle:** liest System und Anwendung (Kritisch, Fehler, Warnung), erklärt jeden Eintrag auf Deutsch (Wissensbasis mit rund 30 bekannten Ereignissen), optional zusätzlich durch eine lokale KI
- **Datenbank (SQLite):** alle Läufe, Messwerte, Windows-Meldungen und Temperaturverläufe; Vergleich mit früheren Messungen, CSV-Export
- **Animiertes Menü:** weiches Ein-/Ausklappen, gefedertes Auswahlfeld, gestaffeltes Einblenden, Seitenübergänge

Datenbank: `%LOCALAPPDATA%\ButchiesHardwareTestStudio\ergebnisse.db`.

## Mitgelieferte Werkzeuge (im Installer enthalten)

| Werkzeug | Zweck | Lizenz |
|---|---|---|
| LibreHardwareMonitor | Temperaturen, Takt, Leistung | MPL-2.0 |
| 7-Zip | Kompressions-Benchmark | LGPL |
| DiskSpd | Laufwerkstest | MIT |
| FurMark 2 | Grafikbenchmark (Vulkan, je Grafikkarte) | kostenlos nur für Privatnutzung, nicht mitgeliefert: ZIP selbst von geeks3d.com laden und in `third_party/` legen |

## Lokale KI (optional)

Unter *Einstellungen* eine Adresse eintragen, z. B. `http://192.168.x.x:11434` (Ollama) oder den llama.cpp-Server. Es wird die OpenAI-Schnittstelle `/v1/chat/completions` verwendet. Ohne KI-Server arbeitet die eingebaute Analyse.

## Bauen

Automatisch: Repository auf GitHub legen, `main` pushen. Die Aktion `.github/workflows/build.yml` baut den Installer (`dist/HardwareTestStudioAI-Setup-*.exe`).

Von Hand (Visual Studio 2022 Build Tools, Qt 6.7 MSVC, Inno Setup 6):

```
powershell -File scripts\fetch_tools.ps1
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
mkdir deploy & copy build\HardwareTestStudio.exe deploy\
windeployqt --release --compiler-runtime --qmldir qml deploy\HardwareTestStudio.exe
xcopy /E /I third_party\tools deploy\tools
ISCC installer\setup.iss
```

Der Shader `shaders/scene.frag` ist bereits als `scene.frag.qsb` übersetzt. Nach Änderungen neu erzeugen:
`qsb --glsl "100 es,120,150" --hlsl 50 --msl 12 -o shaders/scene.frag.qsb shaders/scene.frag`

## Hinweise

- Das Programm startet mit Administratorrechten (nötig für Sensoren und Ereignisprotokolle).
- Die Wertungen („Punkte“) sind eine eigene Skala und nur mit Messungen dieses Programms vergleichbar.
- Die Reihenfolge der Grafikkarten in den Sensoren (LibreHardwareMonitor) kann von der Adapter-Reihenfolge des 3D-Tests abweichen; bei den Testergebnissen zählt die Adapter-Reihenfolge von Windows (DXGI).
- Ein eigener Grafikspeicher-Fehlertest (VRAM) ist noch nicht enthalten.


## Overlay und Treiber

- **Overlay:** kleines Fenster, immer im Vordergrund, zeigt CPU-Temperatur, die Temperaturen beider Grafikkarten und die Arbeitsspeicher-Auslastung. Ein- und ausschalten sowie Durchklick-Modus unter Einstellungen. Temperaturen brauchen LibreHardwareMonitor und Administratorrechte.
- **Treiber:** vor jedem Test wird über Windows Update (Microsoft.Update.Session) geprüft und, wenn in den Einstellungen aktiv, automatisch installiert.  Es wird kein Backup angelegt. Hersteller-Treiber außerhalb von Windows Update (neueste NVIDIA/AMD-Versionen) werden nicht erkannt.

## Installer (animiert)

Eigener kleiner Qt-Installer in `installer_app/`: animierte Oberfläche (Willkommen, Optionen, Fortschritt, Fertig), Verknüpfungen, Eintrag unter „Apps und Features“ und `Deinstallieren.exe` (derselbe Installer mit `--deinstallieren`). Die Programmdaten hängen als ZIP hinten an der Setup-Datei, daher eine einzige Datei. `scripts/pack_installer.ps1` baut sie, die GitHub-Action macht das automatisch. Der alte Inno-Setup-Entwurf (`installer/setup.iss`) bleibt als Ersatz.
