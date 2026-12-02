; SPDX-License-Identifier: AGPL-3.0-or-later
; Windows installer for diapason, built with Inno Setup 6:
;   iscc /DVersion=0.1.0 /DArtefacts=<build>\diapason_plugin_artefacts\Release installer\diapason.iss
; The person picks the formats, and for the plugins either the standard folders their hosts scan or
; folders of their own. The choice is remembered for the next update.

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
; The AGPL does not have to be accepted to run the program (section 9): shown, not agreed to
InfoBeforeFile=..\LICENSE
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
; drawn by tools/icon.py; installed beside the program so the uninstall entry has it without the app
SetupIconFile=diapason.ico
UninstallDisplayIcon={app}\diapason.ico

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
Source: "{#Artefacts}\VST3\diapason.vst3\*"; DestDir: "{code:PluginDir|vst3}\diapason.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Artefacts}\CLAP\diapason.clap"; DestDir: "{code:PluginDir|clap}"; Components: clap; Flags: ignoreversion
Source: "{#Artefacts}\LV2\diapason.lv2\*"; DestDir: "{code:PluginDir|lv2}\diapason.lv2"; Components: lv2; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Artefacts}\Standalone\diapason.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion
Source: "diapason.ico"; DestDir: "{app}"; Flags: ignoreversion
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
en.FoldersTitle=Plugin folders
en.FoldersDesc=Where should the plugins go?
en.FoldersLabel=The standard folders are the ones audio programs scan on their own, so diapason shows up without any setup.
en.FoldersStandard=Standard folders (recommended)
en.FoldersCustom=Choose the folders
en.PickTitle=Choose the plugin folders
en.PickDesc=One folder for each format.
en.PickLabel=If a folder is not one your audio program scans, add it in the program's plugin settings.
en.PickEmpty=Choose a folder for each format.
es.FoldersTitle=Carpetas de los plugins
es.FoldersDesc=¿Dónde van los plugins?
es.FoldersLabel=Las carpetas estándar son las que los programas de audio revisan solos, así diapason aparece sin configurar nada.
es.FoldersStandard=Carpetas estándar (recomendado)
es.FoldersCustom=Elegir las carpetas
es.PickTitle=Elegir las carpetas de los plugins
es.PickDesc=Una carpeta para cada formato.
es.PickLabel=Si una carpeta no es de las que revisa tu programa de audio, añádela en sus ajustes de plugins.
es.PickEmpty=Elige una carpeta para cada formato.

[Messages]
en.WizardInfoBefore=License
en.InfoBeforeLabel=diapason is free software under the AGPLv3.
en.InfoBeforeClickLabel=The AGPLv3 is the GNU Affero General Public License, version 3, below. You do not need to accept it to use diapason: it sets the terms for sharing and modifying it.
es.WizardInfoBefore=Licencia
es.InfoBeforeLabel=diapason es software libre bajo la licencia AGPLv3.
es.InfoBeforeClickLabel=La AGPLv3 es la GNU Affero General Public License, versión 3, que sigue. No hace falta aceptarla para usar diapason: fija las condiciones para compartirlo y modificarlo.

[Code]
const
  Formats = 3;

var
  FolderModePage: TInputOptionWizardPage;
  FolderPage: TInputDirWizardPage;

function FormatName(I: Integer): String;
begin
  case I of
    0: Result := 'vst3';
    1: Result := 'clap';
  else
    Result := 'lv2';
  end;
end;

function StandardDir(I: Integer): String;
begin
  case I of
    0: Result := ExpandConstant('{commoncf64}\VST3');
    1: Result := ExpandConstant('{commoncf64}\CLAP');
  else
    Result := ExpandConstant('{commoncf64}\LV2');
  end;
end;

function AnyPluginSelected: Boolean;
var
  I: Integer;
begin
  Result := False;
  for I := 0 to Formats - 1 do
    if WizardIsComponentSelected(FormatName(I)) then
      Result := True;
end;

function CustomFolders: Boolean;
begin
  Result := FolderModePage.SelectedValueIndex = 1;
end;

procedure InitializeWizard;
var
  I: Integer;
begin
  FolderModePage := CreateInputOptionPage(wpSelectComponents, CustomMessage('FoldersTitle'),
    CustomMessage('FoldersDesc'), CustomMessage('FoldersLabel'), True, False);
  FolderModePage.Add(CustomMessage('FoldersStandard'));
  FolderModePage.Add(CustomMessage('FoldersCustom'));
  if GetPreviousData('FolderMode', 'standard') = 'custom' then
    FolderModePage.SelectedValueIndex := 1
  else
    FolderModePage.SelectedValueIndex := 0;

  FolderPage := CreateInputDirPage(FolderModePage.ID, CustomMessage('PickTitle'),
    CustomMessage('PickDesc'), CustomMessage('PickLabel'), False, '');
  FolderPage.Add('VST3');
  FolderPage.Add('CLAP');
  FolderPage.Add('LV2');
  for I := 0 to Formats - 1 do
    FolderPage.Values[I] := GetPreviousData(FormatName(I) + 'Dir', StandardDir(I));
end;

function ShouldSkipPage(PageID: Integer): Boolean;
begin
  Result := False;
  if PageID = FolderModePage.ID then
    Result := not AnyPluginSelected
  else if PageID = FolderPage.ID then
    Result := (not AnyPluginSelected) or (not CustomFolders);
end;

procedure CurPageChanged(CurPageID: Integer);
var
  I: Integer;
  Shown: Boolean;
begin
  if CurPageID = FolderPage.ID then
    for I := 0 to Formats - 1 do
    begin
      Shown := WizardIsComponentSelected(FormatName(I));
      FolderPage.PromptLabels[I].Visible := Shown;
      FolderPage.Edits[I].Visible := Shown;
      FolderPage.Buttons[I].Visible := Shown;
    end;
end;

function NextButtonClick(CurPageID: Integer): Boolean;
var
  I: Integer;
begin
  Result := True;
  if CurPageID = FolderPage.ID then
    for I := 0 to Formats - 1 do
      if WizardIsComponentSelected(FormatName(I)) and (Trim(FolderPage.Values[I]) = '') then
      begin
        MsgBox(CustomMessage('PickEmpty'), mbError, MB_OK);
        Result := False;
        Exit;
      end;
end;

{ The folder each plugin format is installed into: the standard one, or the person's }
function PluginDir(Param: String): String;
var
  I: Integer;
begin
  for I := 0 to Formats - 1 do
    if FormatName(I) = Param then
    begin
      if CustomFolders then
        Result := Trim(FolderPage.Values[I])
      else
        Result := StandardDir(I);
      Exit;
    end;
end;

procedure RegisterPreviousData(PreviousDataKey: Integer);
var
  I: Integer;
begin
  if CustomFolders then
    SetPreviousData(PreviousDataKey, 'FolderMode', 'custom')
  else
    SetPreviousData(PreviousDataKey, 'FolderMode', 'standard');
  for I := 0 to Formats - 1 do
    SetPreviousData(PreviousDataKey, FormatName(I) + 'Dir', PluginDir(FormatName(I)));
end;
