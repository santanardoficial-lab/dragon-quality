[Setup]
AppName=DRAGON THREE
AppVersion=1.0.0
AppPublisher=BY DRAGON
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=..\build\instalador
OutputBaseFilename=DRAGON_THREE_Instalador
Compression=lzma2
SolidCompression=yes

[Files]
Source: "..\build\DragonThree_artefacts\Release\VST3\DRAGON THREE.vst3\*"; DestDir: "{commoncf64}\VST3\DRAGON THREE.vst3"; Flags: recursesubdirs ignoreversion
