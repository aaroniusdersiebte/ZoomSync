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
DefaultDirName={code:GetObsDir}
DisableProgramGroupPage=yes
OutputDir=output
OutputBaseFilename=zoomsync-free-{#MyAppVersion}-windows-x64-setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=commandline
WizardStyle=modern
LicenseFile=..\..\LICENSE
UninstallDisplayIcon={app}\obs-plugins\64bit\zoomsync-free.dll
DirExistsWarning=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "..\..\build_x64_free\RelWithDebInfo\zoomsync-free.dll"; DestDir: "{app}\obs-plugins\64bit"; Flags: ignoreversion
Source: "..\..\build_x64_free\rundir\RelWithDebInfo\zoomsync-free\*"; DestDir: "{app}\data\obs-plugins\zoomsync-free"; Excludes: "*.onnx"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\..\LICENSE"; DestDir: "{app}\data\obs-plugins\zoomsync-free\licenses"; DestName: "LICENSE-GPLv2.txt"; Flags: ignoreversion
Source: "..\..\THIRD_PARTY_LICENSES.md"; DestDir: "{app}\data\obs-plugins\zoomsync-free\licenses"; Flags: ignoreversion

[UninstallDelete]
Type: filesandordirs; Name: "{app}\data\obs-plugins\zoomsync-free"

[Code]
function GetObsDir(Param: String): String;
var
  RegPath: String;
begin
  Result := ExpandConstant('{autopf}\obs-studio');
  if RegQueryStringValue(HKLM, 'Software\OBS Studio', '', RegPath) then
  begin
    if RegPath <> '' then
      Result := RegPath;
  end;
end;

function InitializeSetup(): Boolean;
begin
  Result := True;
  if FileExists(ExpandConstant('{code:GetObsDir}\obs-plugins\64bit\zoomsync.dll')) then
    MsgBox('The premium version of ZoomSync is already installed — you do not need '
      + 'ZoomSync Free. If you continue, please uninstall "ZoomSync" first from '
      + 'Windows "Apps & features".', mbInformation, MB_OK);
end;
