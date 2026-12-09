; Inno Setup script for Alpha Bass8 (VST3 + CLAP + Standalone, Windows x64)
#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#ifndef ArtDir
  #define ArtDir "..\build\AlphaBass8_artefacts\Release"
#endif

[Setup]
AppId={{9B3E1D52-6A47-4C2E-8F0B-AB8B5A55B008}
AppName=Alpha Bass8
AppVersion={#AppVersion}
AppPublisher=Alpha
AppPublisherURL=https://github.com/djfabiobachata/Alpha-Bass8
DefaultDirName={autopf}\Alpha Bass8
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputBaseFilename=Alpha-Bass8-v{#AppVersion}-Windows-Setup
Compression=lzma2
SolidCompression=yes
PrivilegesRequired=admin
UninstallDisplayName=Alpha Bass8
WizardStyle=modern

[Components]
Name: "vst3"; Description: "VST3 plugin (FL Studio, Ableton, Cubase, Studio One, Reaper...)"; Types: full compact custom; Flags: fixed
Name: "clap"; Description: "CLAP plugin (Bitwig, Reaper, FL Studio 2024+)"; Types: full custom
Name: "app";  Description: "Standalone application"; Types: full custom

[Files]
Source: "{#ArtDir}\VST3\Alpha Bass8.vst3\*"; DestDir: "{commoncf64}\VST3\Alpha Bass8.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#ArtDir}\CLAP\Alpha Bass8.clap"; DestDir: "{commoncf64}\CLAP"; Components: clap; Flags: ignoreversion
Source: "{#ArtDir}\Standalone\Alpha Bass8.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\Alpha Bass8"; Filename: "{app}\Alpha Bass8.exe"; Components: app

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Alpha Bass8.vst3"
Type: files; Name: "{commoncf64}\CLAP\Alpha Bass8.clap"
