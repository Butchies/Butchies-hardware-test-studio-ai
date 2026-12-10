; Inno-Setup-Skript für den Hardware Test Studio AI Installer (Windows, alles offline enthalten)
; Aufruf: ISCC /DAppVersion=1.0.0 installer\setup.iss   (Ordner "deploy" muss vorher gefüllt sein)

#ifndef AppVersion
#define AppVersion "1.0.0"
#endif

[Setup]
AppId={{B7C3D1E2-5A41-4C7E-9F0A-6B2D8E4A1C93}
AppName=Butchies Hardware Test Studio AI
AppVersion={#AppVersion}
AppPublisher=Butchies
DefaultDirName={autopf}\Butchies Hardware Test Studio AI
DefaultGroupName=Butchies Hardware Test Studio AI
OutputDir=..\dist
OutputBaseFilename=HardwareTestStudioAI-Setup-{#AppVersion}
Compression=lzma2/max
SolidCompression=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern
UninstallDisplayName=Butchies Hardware Test Studio AI
DisableProgramGroupPage=yes

[Languages]
Name: "german"; MessagesFile: "compiler:Languages\German.isl"

[Tasks]
Name: "desktopicon"; Description: "Verknüpfung auf dem Desktop erstellen"; GroupDescription: "Zusätzliche Symbole:"

[Files]
Source: "..\deploy\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion createallsubdirs

[Icons]
Name: "{autoprograms}\Butchies Hardware Test Studio AI"; Filename: "{app}\HardwareTestStudio.exe"
Name: "{autodesktop}\Butchies Hardware Test Studio AI"; Filename: "{app}\HardwareTestStudio.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\HardwareTestStudio.exe"; Description: "Programm jetzt starten"; Flags: nowait postinstall skipifsilent

[UninstallRun]
Filename: "{sys}\taskkill.exe"; Parameters: "/F /IM LibreHardwareMonitor.exe"; Flags: runhidden; RunOnceId: "KillLhm"

[Messages]
german.WelcomeLabel2=Dieses Programm testet CPU, Grafikkarten, Arbeitsspeicher und Laufwerke, prüft die Stabilität und wertet die Windows-Fehlerprotokolle mit KI aus.%n%nAlle benötigten Werkzeuge sind im Installer enthalten. Es ist keine Internetverbindung nötig.
