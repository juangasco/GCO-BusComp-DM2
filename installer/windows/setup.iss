; Instalador de Windows (Inno Setup). Se compila desde GitHub Actions.
; Variables: /DAppVersion=1.0.1  /DSrc=<carpeta con VST3, CLAP, AAX>
#ifndef AppVersion
  #define AppVersion "1.0.1"
#endif
#ifndef Src
  #define Src "..\..\pkg"
#endif

[Setup]
AppId={{8B6F2E54-4C0A-4E5B-9E0D-6A1C1D7B0C41}
AppName=GCO BusComp DM
AppVersion={#AppVersion}
AppPublisher=GCO Studios
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
Uninstallable=yes
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible
PrivilegesRequired=admin
OutputBaseFilename=GCO-BusComp-DM-Setup-Windows
OutputDir=..\..\out
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Types]
Name: "full"; Description: "Instalacion completa (VST3 + CLAP)"
Name: "custom"; Description: "Personalizada"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 (Reaper, Cubase, Ableton, FL Studio, Studio One...)"; Types: full custom
Name: "clap"; Description: "CLAP (Bitwig, Reaper, Studio One...)"; Types: full custom
Name: "aax";  Description: "AAX (Pro Tools). Sin firmar: solo funciona en Pro Tools Developer"; Types: custom

[Files]
Source: "{#Src}\VST3\*"; DestDir: "{commoncf64}\VST3"; Components: vst3; Flags: recursesubdirs ignoreversion
Source: "{#Src}\CLAP\*"; DestDir: "{commoncf64}\CLAP"; Components: clap; Flags: recursesubdirs ignoreversion
Source: "{#Src}\AAX\*";  DestDir: "{commoncf64}\Avid\Audio\Plug-Ins"; Components: aax; Flags: recursesubdirs ignoreversion
