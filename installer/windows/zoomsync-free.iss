; ZoomSync — free build installer (no face tracking, no OpenCV, single DLL)
#ifndef MyAppVersion
  #define MyAppVersion "1.0.0"
#endif
#define MyAppName "ZoomSync Free"
#define MyAppPublisher "Aaronius"
#define MyAppURL "https://aaronius.com"

[Setup]
AppId={{7A2E4C1B-9D3F-4A8E-B6C2-1E5F9A3D7C40}}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
DefaultDirName={commonappdata}\obs-studio\plugins\zoomsync-free
UsePreviousAppDir=no
DisableProgramGroupPage=yes
OutputDir=output
OutputBaseFilename=zoomsync-free-{#MyAppVersion}-windows-x64-setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
; admin: %ProgramData%\obs-studio\plugins ist fuer normale Nutzer meist nicht beschreibbar
PrivilegesRequired=admin
WizardStyle=modern
LicenseFile=..\..\LICENSE
UninstallDisplayIcon={code:BinDir}\zoomsync-free.dll
DirExistsWarning=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "..\..\build_x64_free\RelWithDebInfo\zoomsync-free.dll"; DestDir: "{code:BinDir}"; Flags: ignoreversion
Source: "..\..\build_x64_free\rundir\RelWithDebInfo\zoomsync-free\*"; DestDir: "{code:DataDir}"; Excludes: "*.onnx"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\..\LICENSE"; DestDir: "{code:DataDir}\licenses"; DestName: "LICENSE-GPLv2.txt"; Flags: ignoreversion
Source: "..\..\THIRD_PARTY_LICENSES.md"; DestDir: "{code:DataDir}\licenses"; Flags: ignoreversion

[UninstallDelete]
Type: filesandordirs; Name: "{code:DataDir}"

[InstallDelete]
; Alte Kopie im OBS-Programmordner (OBS 34 laedt dort keine Fremd-Plugins mehr)
Type: files; Name: "{code:OldObsDir}\obs-plugins\64bit\zoomsync-free.dll"; Check: CleanOld
Type: files; Name: "{code:OldObsDir}\obs-plugins\64bit\zoomsync-free.pdb"; Check: CleanOld
Type: filesandordirs; Name: "{code:OldObsDir}\data\obs-plugins\zoomsync-free"; Check: CleanOld

[Code]
function IsPortableDir(Dir: String): Boolean;
begin
  Result := FileExists(Dir + '\bin\64bit\obs64.exe');
end;

function BinDir(Param: String): String;
begin
  if IsPortableDir(ExpandConstant('{app}')) then
    Result := ExpandConstant('{app}\obs-plugins\64bit')
  else
    Result := ExpandConstant('{app}\bin\64bit');
end;

function DataDir(Param: String): String;
begin
  if IsPortableDir(ExpandConstant('{app}')) then
    Result := ExpandConstant('{app}\data\obs-plugins\zoomsync-free')
  else
    Result := ExpandConstant('{app}\data');
end;

function OldObsDir(Param: String): String;
var
  RegPath: String;
begin
  Result := ExpandConstant('{autopf}\obs-studio');
  if RegQueryStringValue(HKLM, 'Software\OBS Studio', '', RegPath) then
    if RegPath <> '' then
      Result := RegPath;
end;

function CleanOld: Boolean;
begin
  Result := not IsPortableDir(ExpandConstant('{app}'));
end;

function InitializeSetup(): Boolean;
begin
  Result := True;
  if (FileExists(ExpandConstant('{commonappdata}\obs-studio\plugins\zoomsync\bin\64bit\zoomsync.dll')) or FileExists(OldObsDir('') + '\obs-plugins\64bit\zoomsync.dll')) then
    MsgBox('The premium version of ZoomSync is already installed — you do not need '
      + 'ZoomSync Free. If you continue, please uninstall "ZoomSync" first from '
      + 'Windows "Apps & features".', mbInformation, MB_OK);
end;
