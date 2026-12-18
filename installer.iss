#define AppName "DJ Igniter Pro"
#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif
#define AppPublisher "DJ Igniter"

[Setup]
AppId={{A39D52B1-DA5C-4C90-9F9E-2B84D5E4C0A1}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={autopf}\DJ Igniter Pro
DefaultGroupName=DJ Igniter Pro
OutputDir=installer-output
OutputBaseFilename=DJ-Igniter-Pro-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesInstallIn64BitMode=x64
UninstallDisplayIcon={app}\DJ Igniter Pro.exe

[Files]
Source: "dist\DJ Igniter Pro.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\DJ Igniter Pro"; Filename: "{app}\DJ Igniter Pro.exe"
Name: "{autodesktop}\DJ Igniter Pro"; Filename: "{app}\DJ Igniter Pro.exe"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional icons:"
