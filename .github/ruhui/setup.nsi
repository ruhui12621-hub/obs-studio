Unicode true
!include "LogicLib.nsh"
!include "x64.nsh"
Name "OBS Studio (ruhui12621-hub ${REV})"
OutFile "OBS-Studio-Windows-x64-Setup.exe"
RequestExecutionLevel admin
InstallDir "$PROGRAMFILES64\obs-studio"
SetCompressor zlib
SetCompress auto
ShowInstDetails show
VIProductVersion 33.0.3.0
VIAddVersionKey "ProductName" "OBS Studio - ruhui12621-hub"
VIAddVersionKey "FileDescription" "OBS Studio ${REV} Setup"
VIAddVersionKey "FileVersion" "33.0.3-ruhui-${REV}"
VIAddVersionKey "LegalCopyright" "OBS Studio contributors, GPL"
!define ARP "Software\Microsoft\Windows\CurrentVersion\Uninstall\OBS Studio"
!define LAYERS "SOFTWARE\Khronos\Vulkan\ImplicitLayers"
Page license
LicenseData "stage\data\obs-studio\license\gplv2.txt"
Page instfiles
Section
 SetShellVarContext all
 StrCpy $INSTDIR "$PROGRAMFILES64\obs-studio"
 IfFileExists "$INSTDIR\bin\64bit\obs64.exe" 0 fresh
 MessageBox MB_OKCANCEL|MB_ICONEXCLAMATION "Close OBS before continuing. Setup will uninstall the existing OBS Studio application and install the unsigned ruhui build. Back up your profiles and scenes first." /SD IDOK IDOK +2
 Abort
 IfFileExists "$INSTDIR\uninstall.exe" 0 failed
 ExecWait '"$INSTDIR\uninstall.exe" /S _?=$INSTDIR' $0
 IfErrors failed
 IntCmp $0 0 +1 failed failed
 IfFileExists "$INSTDIR\bin\64bit\obs64.exe" failed fresh
 failed:
 SetErrorLevel 20
 Abort
 fresh:
 SetOutPath "$INSTDIR"
 File /r "stage\*.*"
 WriteUninstaller "$INSTDIR\uninstall.exe"
 WriteRegStr HKLM "Software\OBS Studio" "" "$INSTDIR"
 WriteRegStr HKLM "${ARP}" "DisplayName" "OBS Studio (ruhui12621-hub)"
 WriteRegStr HKLM "${ARP}" "DisplayVersion" "33.0.3-ruhui-${REV}"
 WriteRegStr HKLM "${ARP}" "InstallLocation" "$INSTDIR"
 WriteRegStr HKLM "${ARP}" "DisplayIcon" "$INSTDIR\bin\64bit\obs64.exe"
 WriteRegStr HKLM "${ARP}" "UninstallString" '"$INSTDIR\uninstall.exe"'
 WriteRegStr HKLM "${ARP}" "QuietUninstallString" '"$INSTDIR\uninstall.exe" /S'
 WriteRegDWORD HKLM "${ARP}" "NoModify" 1
 WriteRegDWORD HKLM "${ARP}" "NoRepair" 1
 WriteRegStr HKLM "${ARP}" "URLInfoAbout" "https://github.com/ruhui12621-hub/obs-studio"
 SetRegView 64
 WriteRegStr HKLM "Software\OBS Studio" "" "$INSTDIR"
 SetOutPath "$INSTDIR\bin\64bit"
 CreateShortCut "$DESKTOP\OBS Studio.lnk" "$INSTDIR\bin\64bit\obs64.exe"
 CreateShortCut "$SMPROGRAMS\OBS Studio.lnk" "$INSTDIR\bin\64bit\obs64.exe"
 CreateDirectory "$APPDATA\obs-studio-hook"
 SetRegView 32
 CopyFiles /SILENT "$INSTDIR\core\win-capture\data\graphics-hook32.dll" "$APPDATA\obs-studio-hook"
 CopyFiles /SILENT "$INSTDIR\core\win-capture\data\obs-vulkan32.json" "$APPDATA\obs-studio-hook"
 WriteRegDWORD HKLM "${LAYERS}" "$APPDATA\obs-studio-hook\obs-vulkan32.json" 0
 ExecWait '"$SYSDIR\regsvr32.exe" /s /i "$INSTDIR\core\win-dshow\data\obs-virtualcam-module32.dll"'
 SetRegView 64
 CopyFiles /SILENT "$INSTDIR\core\win-capture\data\graphics-hook64.dll" "$APPDATA\obs-studio-hook"
 CopyFiles /SILENT "$INSTDIR\core\win-capture\data\obs-vulkan64.json" "$APPDATA\obs-studio-hook"
 WriteRegDWORD HKLM "${LAYERS}" "$APPDATA\obs-studio-hook\obs-vulkan64.json" 0
 ExecWait '"$WINDIR\Sysnative\regsvr32.exe" /s /i "$INSTDIR\core\win-dshow\data\obs-virtualcam-module64.dll"'
SectionEnd
UninstPage uninstConfirm
UninstPage instfiles
Section "Uninstall"
 SetShellVarContext all
 StrCmp $INSTDIR "$PROGRAMFILES64\obs-studio" +2
 Abort
 ExecWait '"$SYSDIR\regsvr32.exe" /s /u "$INSTDIR\core\win-dshow\data\obs-virtualcam-module32.dll"'
 ExecWait '"$WINDIR\Sysnative\regsvr32.exe" /s /u "$INSTDIR\core\win-dshow\data\obs-virtualcam-module64.dll"'
 Delete "$DESKTOP\OBS Studio.lnk"
 Delete "$SMPROGRAMS\OBS Studio.lnk"
 SetRegView 32
 DeleteRegKey HKLM "${ARP}"
 DeleteRegValue HKLM "Software\OBS Studio" ""
 DeleteRegValue HKLM "${LAYERS}" "$APPDATA\obs-studio-hook\obs-vulkan32.json"
 SetRegView 64
 DeleteRegValue HKLM "Software\OBS Studio" ""
 DeleteRegValue HKLM "${LAYERS}" "$APPDATA\obs-studio-hook\obs-vulkan64.json"
 Delete "$APPDATA\obs-studio-hook\graphics-hook32.dll"
 Delete "$APPDATA\obs-studio-hook\graphics-hook64.dll"
 Delete "$APPDATA\obs-studio-hook\obs-vulkan32.json"
 Delete "$APPDATA\obs-studio-hook\obs-vulkan64.json"
 RMDir "$APPDATA\obs-studio-hook"
 !include "remove-files.nsh"
 Delete "$INSTDIR\uninstall.exe"
 RMDir "$INSTDIR"
SectionEnd
