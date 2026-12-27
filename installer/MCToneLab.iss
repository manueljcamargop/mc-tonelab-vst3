#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\build\MCToneLab_artefacts\Release\VST3"
#endif
#ifndef OutputDir
  #define OutputDir "..\dist"
#endif

[Setup]
AppId={{8E3C11A2-7B4F-4E2A-9D1C-44A2B1C30004}
AppName=Don-Key Guitar Amp
AppVersion={#AppVersion}
AppVerName=Don-Key Guitar Amp {#AppVersion}
AppPublisher=Don-Key Audio (Manuel Camargo)
DefaultDirName={commonpf64}\Don-Key\Don-Key Guitar Amp
DisableDirPage=yes
DirExistsWarning=no
UsePreviousAppDir=no
DisableProgramGroupPage=yes
DisableReadyPage=no
LicenseFile=..\LICENSE
OutputDir={#OutputDir}
OutputBaseFilename=Don-Key Guitar Amp {#AppVersion} (Windows x64) Instalador
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern
UninstallDisplayName=Don-Key Guitar Amp {#AppVersion} (VST3)
UninstallFilesDir={commonpf64}\Don-Key\Don-Key Guitar Amp
VersionInfoCompany=Don-Key Audio
VersionInfoDescription=Instalador de Don-Key Guitar Amp
VersionInfoProductName=Don-Key Guitar Amp
VersionInfoProductVersion={#AppVersion}

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "{#SourceDir}\Don key Guitar Amp.vst3\*"; DestDir: "{commoncf64}\VST3\Don key Guitar Amp.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[InstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Don key Guitar Amp.vst3"

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Don key Guitar Amp.vst3"
