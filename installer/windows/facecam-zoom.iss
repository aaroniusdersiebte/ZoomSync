#define MyAppName "Facecam Zoom"
#define MyAppVersion "0.1.0"
#define MyAppPublisher "Aaronius"

[Setup]
AppId={{B6C1D9F2-6E1A-4C7E-9E3B-2B7B7C9A1D4E}}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={code:GetObsDir}
DisableProgramGroupPage=yes
OutputDir=output
OutputBaseFilename=facecam-zoom-{#MyAppVersion}-windows-x64-setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=commandline
WizardStyle=modern
UninstallDisplayIcon={app}\obs-plugins\64bit\facecam-zoom.dll
DirExistsWarning=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "..\..\build_x64\RelWithDebInfo\facecam-zoom.dll"; DestDir: "{app}\obs-plugins\64bit"; Flags: ignoreversion
Source: "..\..\build_x64\RelWithDebInfo\opencv_core4.dll"; DestDir: "{app}\obs-plugins\64bit"; Flags: ignoreversion
Source: "..\..\build_x64\RelWithDebInfo\opencv_imgproc4.dll"; DestDir: "{app}\obs-plugins\64bit"; Flags: ignoreversion
Source: "..\..\build_x64\RelWithDebInfo\opencv_dnn4.dll"; DestDir: "{app}\obs-plugins\64bit"; Flags: ignoreversion
Source: "..\..\build_x64\RelWithDebInfo\opencv_objdetect4.dll"; DestDir: "{app}\obs-plugins\64bit"; Flags: ignoreversion
Source: "..\..\build_x64\RelWithDebInfo\opencv_calib3d4.dll"; DestDir: "{app}\obs-plugins\64bit"; Flags: ignoreversion
Source: "..\..\build_x64\RelWithDebInfo\opencv_features2d4.dll"; DestDir: "{app}\obs-plugins\64bit"; Flags: ignoreversion
Source: "..\..\build_x64\RelWithDebInfo\opencv_flann4.dll"; DestDir: "{app}\obs-plugins\64bit"; Flags: ignoreversion
Source: "..\..\build_x64\RelWithDebInfo\libprotobuf.dll"; DestDir: "{app}\obs-plugins\64bit"; Flags: ignoreversion
Source: "..\..\build_x64\RelWithDebInfo\abseil_dll.dll"; DestDir: "{app}\obs-plugins\64bit"; Flags: ignoreversion
Source: "..\..\build_x64\RelWithDebInfo\z.dll"; DestDir: "{app}\obs-plugins\64bit"; Flags: ignoreversion
Source: "..\..\build_x64\rundir\RelWithDebInfo\facecam-zoom\*"; DestDir: "{app}\data\obs-plugins\facecam-zoom"; Flags: ignoreversion recursesubdirs createallsubdirs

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

[UninstallDelete]
Type: files; Name: "{app}\obs-plugins\64bit\facecam-zoom.dll"
Type: files; Name: "{app}\obs-plugins\64bit\opencv_core4.dll"
Type: files; Name: "{app}\obs-plugins\64bit\opencv_imgproc4.dll"
Type: files; Name: "{app}\obs-plugins\64bit\opencv_dnn4.dll"
Type: files; Name: "{app}\obs-plugins\64bit\opencv_objdetect4.dll"
Type: files; Name: "{app}\obs-plugins\64bit\opencv_calib3d4.dll"
Type: files; Name: "{app}\obs-plugins\64bit\opencv_features2d4.dll"
Type: files; Name: "{app}\obs-plugins\64bit\opencv_flann4.dll"
Type: files; Name: "{app}\obs-plugins\64bit\libprotobuf.dll"
Type: files; Name: "{app}\obs-plugins\64bit\abseil_dll.dll"
Type: files; Name: "{app}\obs-plugins\64bit\z.dll"
Type: filesandordirs; Name: "{app}\data\obs-plugins\facecam-zoom"
