; Inno Setup 6 安装脚本，由 build.ps1 调用
#ifndef AppVersion
  #error 请用 build.ps1 构建
#endif
[Setup]
AppId={{7B0C2B6E-5B0E-4C53-9E5B-6F0D7A3C28E1}
AppName=视频播放器
AppVersion={#AppVersion}
DefaultDirName={autopf}\GbPlayer
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\..\dist
OutputBaseFilename=gbplayer-{#AppVersion}-win64
SetupIconFile=icon.ico
UninstallDisplayIcon={app}\gbplayer.exe
Compression=lzma2
SolidCompression=yes
CloseApplications=yes

[Tasks]
Name: desktopicon; Description: "创建桌面快捷方式"
Name: startup; Description: "开机后自动启动"; Flags: unchecked

[Files]
Source: "{#Stage}\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion

[Icons]
Name: "{autoprograms}\视频播放器"; Filename: "{app}\gbplayer.exe"
Name: "{autodesktop}\视频播放器"; Filename: "{app}\gbplayer.exe"; Tasks: desktopicon
Name: "{commonstartup}\视频播放器"; Filename: "{app}\gbplayer.exe"; Tasks: startup

[Run]
Filename: "{app}\gbplayer.exe"; Description: "启动视频播放器"; Flags: nowait postinstall skipifsilent
