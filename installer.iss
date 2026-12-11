#define MyAppName "THE VERDICT"
#define MyAppVersion "1.0"
#define MyAppPublisher "THE VERDICT Team"
#define MyAppExeName "TheVerdict.exe"

[Setup]
AppId={{A7B8C9D0-E1F2-4321-9876-123456789ABC}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\THE VERDICT
DefaultGroupName=THE VERDICT
UninstallDisplayIcon={app}\TheVerdict.exe
SetupIconFile=assets\icon.ico
OutputDir=.
OutputBaseFilename=TheVerdictSetup
Compression=lzma
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional icons:"; Flags: unchecked

[Files]
Source: "TheVerdict.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "assets\*"; DestDir: "{app}\assets"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\THE VERDICT"; Filename: "{app}\TheVerdict.exe"; IconFilename: "{app}\assets\icon.ico"
Name: "{autodesktop}\THE VERDICT"; Filename: "{app}\TheVerdict.exe"; IconFilename: "{app}\assets\icon.ico"; Tasks: desktopicon

[Run]
Filename: "{app}\TheVerdict.exe"; Description: "Launch THE VERDICT"; Flags: postinstall nowait skipifsilent