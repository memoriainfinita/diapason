; SPDX-License-Identifier: AGPL-3.0-or-later
; Windows installer for diapason, built with Inno Setup 6:
;   iscc /DVersion=0.1.0 /DArtefacts=<build>\diapason_plugin_artefacts\Release installer\diapason.iss
; The person picks the formats; each goes to the standard folder its hosts scan.

#ifndef Version
  #define Version "0.0.0"
#endif
#ifndef Artefacts
  #define Artefacts "..\build\diapason_plugin_artefacts\Release"
#endif

[Setup]
AppId={{630CE84F-8F76-4CBC-8CF8-72AEC4E833DC}
AppName=diapason
AppVersion={#Version}
AppPublisher=memoriainfinita
AppPublisherURL=https://github.com/memoriainfinita/diapason
AppSupportURL=https://github.com/memoriainfinita/diapason/issues
DefaultDirName={autopf}\diapason
DefaultGroupName=diapason
DisableProgramGroupPage=yes
LicenseFile=..\LICENSE
OutputDir=..\out
OutputBaseFilename=diapason-{#Version}-windows-x64-setup
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.14393
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=diapason

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"

[Types]
Name: "full"; Description: "{cm:TypeFull}"
Name: "custom"; Description: "{cm:TypeCustom}"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3"; Types: full custom
Name: "clap"; Description: "CLAP"; Types: full custom
Name: "lv2"; Description: "LV2"; Types: full custom
Name: "standalone"; Description: "{cm:Standalone}"; Types: full custom

[Files]
Source: "{#Artefacts}\VST3\diapason.vst3\*"; DestDir: "{commoncf64}\VST3\diapason.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Artefacts}\CLAP\diapason.clap"; DestDir: "{commoncf64}\CLAP"; Components: clap; Flags: ignoreversion
Source: "{#Artefacts}\LV2\diapason.lv2\*"; DestDir: "{commoncf64}\LV2\diapason.lv2"; Components: lv2; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Artefacts}\Standalone\diapason.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\THIRD-PARTY-NOTICES.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\licenses\*"; DestDir: "{app}\licenses"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\diapason"; Filename: "{app}\diapason.exe"; Components: standalone

[Run]
Filename: "{app}\diapason.exe"; Description: "{cm:LaunchProgram,diapason}"; Components: standalone; Flags: nowait postinstall skipifsilent

[CustomMessages]
en.TypeFull=All formats
en.TypeCustom=Choose formats
en.Standalone=Standalone application
es.TypeFull=Todos los formatos
es.TypeCustom=Elegir formatos
es.Standalone=Aplicación independiente
