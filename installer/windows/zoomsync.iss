; ZoomSync — premium build installer (includes face tracking / OpenCV)
#ifndef MyAppVersion
  #define MyAppVersion "1.0.0"
#endif
#define MyAppName "ZoomSync"
#define MyAppPublisher "Aaronius"
#define MyAppURL "https://aaronius.com"

[Setup]
AppId={{B6C1D9F2-6E1A-4C7E-9E3B-2B7B7C9A1D4E}}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
DefaultDirName={code:GetObsDir}
DisableProgramGroupPage=yes
OutputDir=output
OutputBaseFilename=zoomsync-{#MyAppVersion}-windows-x64-setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=commandline
WizardStyle=modern
LicenseFile=..\..\LICENSE
UninstallDisplayIcon={app}\obs-plugins\64bit\zoomsync.dll
DirExistsWarning=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
; Plugin module plus every runtime DLL that vcpkg's applocal step placed next to it
; (opencv_*4.dll, libprotobuf.dll, abseil_dll.dll, z.dll, ...). Wildcard keeps this
; working when OpenCV's version or its transitive DLL set changes.
Source: "..\..\build_x64\RelWithDebInfo\*.dll"; DestDir: "{app}\obs-plugins\64bit"; Flags: ignoreversion
Source: "..\..\build_x64\rundir\RelWithDebInfo\zoomsync\*"; DestDir: "{app}\data\obs-plugins\zoomsync"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\..\LICENSE"; DestDir: "{app}\data\obs-plugins\zoomsync\licenses"; DestName: "LICENSE-GPLv2.txt"; Flags: ignoreversion
Source: "..\..\THIRD_PARTY_LICENSES.md"; DestDir: "{app}\data\obs-plugins\zoomsync\licenses"; Flags: ignoreversion
Source: "..\..\licenses\*"; DestDir: "{app}\data\obs-plugins\zoomsync\licenses"; Flags: ignoreversion recursesubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{app}\data\obs-plugins\zoomsync"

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
  if FileExists(ExpandConstant('{code:GetObsDir}\obs-plugins\64bit\zoomsync-free.dll')) then
    MsgBox('ZoomSync Free is already installed. It will keep working, but running both '
      + 'variants at once is not supported — please uninstall "ZoomSync Free" from '
      + 'Windows "Apps & features" after this installer finishes. Your filter settings '
      + 'are preserved.', mbInformation, MB_OK);
end;
