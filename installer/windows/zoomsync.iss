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
DefaultDirName={commonappdata}\obs-studio\plugins\zoomsync
UsePreviousAppDir=no
DisableProgramGroupPage=yes
OutputDir=output
OutputBaseFilename=zoomsync-{#MyAppVersion}-windows-x64-setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
; admin: %ProgramData%\obs-studio\plugins ist fuer normale Nutzer meist nicht beschreibbar
PrivilegesRequired=admin
WizardStyle=modern
LicenseFile=..\..\LICENSE
UninstallDisplayIcon={code:BinDir}\zoomsync.dll
DirExistsWarning=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
; Plugin module plus every runtime DLL that vcpkg's applocal step placed next to it
; (opencv_*4.dll, libprotobuf.dll, abseil_dll.dll, z.dll, ...). Wildcard keeps this
; working when OpenCV's version or its transitive DLL set changes.
Source: "..\..\build_x64\RelWithDebInfo\*.dll"; DestDir: "{code:BinDir}"; Flags: ignoreversion
Source: "..\..\build_x64\rundir\RelWithDebInfo\zoomsync\*"; DestDir: "{code:DataDir}"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\..\LICENSE"; DestDir: "{code:DataDir}\licenses"; DestName: "LICENSE-GPLv2.txt"; Flags: ignoreversion
Source: "..\..\THIRD_PARTY_LICENSES.md"; DestDir: "{code:DataDir}\licenses"; Flags: ignoreversion
Source: "..\..\licenses\*"; DestDir: "{code:DataDir}\licenses"; Flags: ignoreversion recursesubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{code:DataDir}"

[InstallDelete]
; Alte Kopie im OBS-Programmordner (OBS 34 laedt dort keine Fremd-Plugins mehr)
Type: files; Name: "{code:OldObsDir}\obs-plugins\64bit\zoomsync.dll"; Check: CleanOld
Type: files; Name: "{code:OldObsDir}\obs-plugins\64bit\zoomsync.pdb"; Check: CleanOld
Type: files; Name: "{code:OldObsDir}\obs-plugins\64bit\opencv_*.dll"; Check: CleanOld
Type: files; Name: "{code:OldObsDir}\obs-plugins\64bit\libprotobuf.dll"; Check: CleanOld
Type: files; Name: "{code:OldObsDir}\obs-plugins\64bit\abseil_dll.dll"; Check: CleanOld
Type: filesandordirs; Name: "{code:OldObsDir}\data\obs-plugins\zoomsync"; Check: CleanOld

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
    Result := ExpandConstant('{app}\data\obs-plugins\zoomsync')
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
  if (FileExists(ExpandConstant('{commonappdata}\obs-studio\plugins\zoomsync-free\bin\64bit\zoomsync-free.dll')) or FileExists(OldObsDir('') + '\obs-plugins\64bit\zoomsync-free.dll')) then
    MsgBox('ZoomSync Free is already installed. It will keep working, but running both '
      + 'variants at once is not supported — please uninstall "ZoomSync Free" from '
      + 'Windows "Apps & features" after this installer finishes. Your filter settings '
      + 'are preserved.', mbInformation, MB_OK);
end;
