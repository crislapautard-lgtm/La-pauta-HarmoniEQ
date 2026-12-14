#define MyAppName "La Pauta HarmoniEQ"
#define MyAppVersion "1.0.0"
#define MyAppPublisher "La Pauta"
#define MyPluginFolder "..\\package\\La Pauta HarmoniEQ.vst3"

[Setup]
AppId={{A71D39C4-4DA8-4B2A-9E57-1F4A9B63A1C2}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\\La Pauta\\HarmoniEQ
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
OutputDir=output
OutputBaseFilename=LaPautaHarmoniEQ-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=La Pauta HarmoniEQ VST3

[Dirs]
Name: "{commoncf}\\VST3"; Permissions: users-modify

[Files]
Source: "{#MyPluginFolder}\\*"; DestDir: "{commoncf}\\VST3\\La Pauta HarmoniEQ.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf}\\VST3\\La Pauta HarmoniEQ.vst3"

[Code]
function InitializeSetup(): Boolean;
begin
  Result := IsWin64;
  if not Result then
    MsgBox('La Pauta HarmoniEQ requiere Windows de 64 bits.', mbCriticalError, MB_OK);
end;
