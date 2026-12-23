[Setup]
AppId=Sprixion
AppName=Sprixion
AppVersion={#Version}
DefaultDirName={localappdata}\Programs\Sprixion
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
UninstallDisplayIcon={app}\Sprixion.exe
OutputBaseFilename=Sprixion-{#Version}-win64-setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "turkish"; MessagesFile: "compiler:Languages\Turkish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "{#Stage}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{userprograms}\Sprixion"; Filename: "{app}\Sprixion.exe"
