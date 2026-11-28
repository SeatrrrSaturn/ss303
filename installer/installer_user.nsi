; ss303 - Windows installer (NSIS / Modern UI 2)
; Build: installer\build_setup.cmd

Unicode true
SetCompressor /SOLID lzma
SetCompressorDictSize 32

!include "MUI2.nsh"
!include "x64.nsh"

!define APPNAME     "ss303"
!define APPVERSION  "1.0.0"
!define PUBLISHER   "Seater Saturn"
!define BUNDLE      "ss303.vst3"
!define STAGEDIR    "D:\work\ss303\build\ss303_artefacts\Release\VST3"
!define EXEDIR      "D:\work\ss303\build\ss303_artefacts\Release\Standalone"
!define REGKEY      "Software\Microsoft\Windows\CurrentVersion\Uninstall\ss303"

Name "${APPNAME} ${APPVERSION}"
Caption "${APPNAME} ${APPVERSION} Setup"
BrandingText "${PUBLISHER}"
OutFile "D:\work\ss303\dist\ss303-Setup-${APPVERSION}-user.exe"
InstallDir "$LOCALAPPDATA\Programs\ss303"
InstallDirRegKey HKCU "Software\${PUBLISHER}\ss303" "InstallDir"
RequestExecutionLevel user
ShowInstDetails show
ShowUninstDetails show
XPStyle on

VIProductVersion "1.0.0.0"
VIAddVersionKey /LANG=1033 "ProductName"     "${APPNAME}"
VIAddVersionKey /LANG=1033 "CompanyName"     "${PUBLISHER}"
VIAddVersionKey /LANG=1033 "FileDescription" "${APPNAME} ${APPVERSION} Setup"
VIAddVersionKey /LANG=1033 "FileVersion"     "1.0.0.0"
VIAddVersionKey /LANG=1033 "LegalCopyright"  "MIT - ${PUBLISHER}"
VIAddVersionKey /LANG=1033 "Comments"        "303 style bass synthesizer - VST3 + standalone"

!define MUI_ABORTWARNING
!define MUI_ICON   "${NSISDIR}\Contrib\Graphics\Icons\modern-install.ico"
!define MUI_UNICON "${NSISDIR}\Contrib\Graphics\Icons\modern-uninstall.ico"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_FINISHPAGE_RUN "$INSTDIR\${APPNAME}.exe"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "SimpChinese"

; ---- components ---------------------------------------------------------
Section "ss303 VST3 (64-bit)" SEC_VST3
  SectionIn RO
  SetOutPath "$LOCALAPPDATA\Programs\Common\VST3\${BUNDLE}\Contents\x86_64-win"
  File "${STAGEDIR}\${BUNDLE}\Contents\x86_64-win\${BUNDLE}"
SectionEnd

Section "ss303 Standalone" SEC_STANDALONE
  SetOutPath "$INSTDIR"
  File "${EXEDIR}\${APPNAME}.exe"

  CreateDirectory "$SMPROGRAMS\${APPNAME}"
  CreateShortCut "$SMPROGRAMS\${APPNAME}\${APPNAME}.lnk" "$INSTDIR\${APPNAME}.exe"
  CreateShortCut "$DESKTOP\${APPNAME}.lnk" "$INSTDIR\${APPNAME}.exe"
SectionEnd

Section "Uninstall"
  RMDir /r "$LOCALAPPDATA\Programs\Common\VST3\${BUNDLE}"
  Delete "$INSTDIR\${APPNAME}.exe"
  RMDir "$INSTDIR"

  Delete "$SMPROGRAMS\${APPNAME}\${APPNAME}.lnk"
  RMDir "$SMPROGRAMS\${APPNAME}"
  Delete "$DESKTOP\${APPNAME}.lnk"

  DeleteRegKey HKCU "${REGKEY}"
  DeleteRegKey HKCU "Software\${PUBLISHER}\ss303"
SectionEnd

; ---- registry -----------------------------------------------------------
Section "-Registry"
  WriteRegStr HKCU "Software\${PUBLISHER}\ss303" "InstallDir" "$INSTDIR"
  WriteRegStr HKCU "Software\${PUBLISHER}\ss303" "Version" "${APPVERSION}"

  WriteRegStr   HKCU "${REGKEY}" "DisplayName"     "${APPNAME} (VST3 + Standalone)"
  WriteRegStr   HKCU "${REGKEY}" "Publisher"       "${PUBLISHER}"
  WriteRegStr   HKCU "${REGKEY}" "DisplayVersion"  "${APPVERSION}"
  WriteRegStr   HKCU "${REGKEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr   HKCU "${REGKEY}" "DisplayIcon"     "$INSTDIR\${APPNAME}.exe"
  WriteRegStr   HKCU "${REGKEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegStr   HKCU "${REGKEY}" "QuietUninstallString" '"$INSTDIR\uninstall.exe" /S'
  WriteRegDWORD HKCU "${REGKEY}" "NoModify" 1
  WriteRegDWORD HKCU "${REGKEY}" "NoRepair" 1

  WriteUninstaller "$INSTDIR\uninstall.exe"
SectionEnd

